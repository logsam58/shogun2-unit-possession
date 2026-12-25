#pragma once
#include "phase_gate191.h"
#include <cmath>
#include <limits>

// Pure phase arithmetic. There are no native setters here. An ordinary RTS
// or possessed soldier is replaceable even on a quiet, clear battlefield.
// Any uncertainty at the cutoff means no half-move, including a route which
// is ready on only one client. Only a sealed offline control can subdivide.
namespace phase191 {
struct Identity {
    U64 epoch{};
    U32 actor{},unit{},generation{},owner{},grant{},target{},target_generation{},serial{};
    bool valid() const {
        return epoch && unit && generation && owner<2 && grant && serial &&
               (target_generation || !target); // registry ID zero can name a live target
    }
    bool operator==(const Identity& b) const {
        return epoch==b.epoch && actor==b.actor && unit==b.unit && generation==b.generation &&
               owner==b.owner && grant==b.grant && target==b.target &&
               target_generation==b.target_generation && serial==b.serial;
    }
};
struct Route {
    Identity id{};
    U32 route{},version{},usable{},success{};
    Digest result{};
    bool operator==(const Route& b) const {
        return id==b.id && route==b.route && version==b.version && usable==b.usable &&
               success==b.success && result==b.result;
    }
    bool valid() const {
        return id.valid() && route && version && usable && success<=1 && result!=Digest{};
    }
};
enum class Path { Pending, Ready, Denied, Stale, Disagree };
inline Path readiness(U32 phase,const Identity& live,const Route* a,const Route* b) {
    if (!live.valid()) return Path::Stale;
    if (!a || !b) return Path::Pending;
    if (!a->valid() || !b->valid() || !(*a==*b)) return Path::Disagree;
    if (!(a->id==live)) return Path::Stale;
    if (phase<a->usable) return Path::Pending;
    return a->success ? Path::Ready : Path::Denied;
}
struct Plan {
    Route route{};
    U32 cell{},surface{};
    Digest saved{},grid{},collision{},contact{},events{};
    // All certificates are preconditions. No inference from the next command.
    bool sealed{},clear{},no_interactions{};
    bool isolated() const {
        return sealed && clear && no_interactions && saved!=Digest{} && grid!=Digest{} &&
            collision!=Digest{} && contact!=Digest{} && events!=Digest{};
    }
    bool operator==(const Plan& b) const {
        return route==b.route && cell==b.cell && surface==b.surface && saved==b.saved &&
               grid==b.grid && collision==b.collision && contact==b.contact &&
               events==b.events && sealed==b.sealed && clear==b.clear &&
               no_interactions==b.no_interactions;
    }
};
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,"Requires binary32");
inline float round32(float x) { volatile float result=x; return result; }
struct XZ {
    float x{},z{};
    bool finite() const { return std::isfinite(x) && std::isfinite(z); }
    bool operator==(const XZ& b) const { return x==b.x && z==b.z; }
    XZ operator+(XZ b) const { return {round32(x+b.x),round32(z+b.z)}; }
    XZ operator-(XZ b) const { return {round32(x-b.x),round32(z-b.z)}; }
    XZ operator*(float scale) const { return {round32(x*scale),round32(z*scale)}; }
};
enum class Motion { Hold, Discard, FullStepOnly, Midpoint, Residual, Complete, Abort };
class Displacement {
    Plan plan_{};
    XZ nominal_{},mid_{},end_{},velocity_{},residual_{};
    U32 phase_{};
    Motion mode_=Motion::FullStepOnly;
    Motion fault(){ return mode_=Motion::Abort; }
public:
    Motion begin(U32 phase,const Identity& live,const Plan& plan,const Route* other,
                 XZ initial,XZ nominal,XZ velocity,XZ& half) {
        half={};
        if (mode_!=Motion::FullStepOnly || !phase || !(phase&1u) || phase==~0u) return fault();
        // An unavailable route must never turn into permission to follow
        // an older heading. Discard a dead or replaced request. Only a
        // shared, ready plan can be offered to a movement policy.
        switch(readiness(phase,live,&plan.route,other)) {
            case Path::Disagree: return fault();
            case Path::Pending: return Motion::Hold;
            case Path::Stale: case Path::Denied: return mode_=Motion::Discard;
            case Path::Ready: break;
        }
        if (!plan.isolated()) return mode_;
        if (!initial.finite() || !nominal.finite() || !velocity.finite()) return fault();
        // A sealed control has no grid transition, obstacle or contact.
        // Otherwise let the full native solver handle even an unchanged order.
        if (double(nominal.x)*nominal.x+double(nominal.z)*nominal.z>=4.) return mode_;
        const XZ h=nominal*.5f;
        mid_=initial+h;
        end_=initial+nominal;
        residual_=end_-mid_;
        if (!mid_.finite() || !end_.finite() || !residual_.finite() || !(mid_+residual_==end_))
            return mode_;
        plan_=plan; nominal_=nominal; velocity_=velocity; phase_=phase;
        half=h;
        return mode_=Motion::Midpoint;
    }
    Motion settle(U32 phase,const Identity& live,const Plan& plan,const Route* other,
                  XZ position,XZ velocity,XZ nominal,XZ& balance) {
        balance={};
        if (mode_!=Motion::Midpoint || phase!=phase_+1 || !(plan_==plan) ||
            readiness(phase,live,&plan.route,other)!=Path::Ready ||
            !(position==mid_) || !(velocity==velocity_) || !(nominal==nominal_)) return fault();
        balance=residual_;
        return mode_=Motion::Residual;
    }
    Motion verify(const Plan& actual,XZ position,XZ velocity) {
        if (mode_!=Motion::Residual || !(actual==plan_) || !(position==end_) ||
            !(velocity==velocity_)) return fault();
        return mode_=Motion::Complete;
    }
};
// Presentation-only interpolation. Neither position nor fraction is accepted
// by the BCQ writer, movement solver, admission or agreement logic.
struct Curve {
    XZ from{},to{};
    XZ sample(float t) const {
        if (!(t>0)) return from;
        if (t>=1) return to;
        return from+(to-from)*t;
    }
    void publish(float t,XZ next) { from=sample(t); to=next; }
};
} // namespace phase191
