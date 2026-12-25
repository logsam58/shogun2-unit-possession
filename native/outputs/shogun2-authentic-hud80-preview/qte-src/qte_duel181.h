#pragma once
#include "../../../common/coop_bridge181.h"
#include "qte_core.h"

// Two clients independently run the same single-player timing code. A player
// contributes a button and the phase of their presented frame, never a verdict.
// The grace interval covers transit only. It cannot extend the visible meter.
namespace qte::duel181 {
constexpr double transit=0.8,maximum_transit=2.;
constexpr unsigned batch_ticks=3;
inline unsigned token(unsigned cohort,unsigned start,unsigned first,unsigned second,
                      unsigned lease,unsigned ordinal){
    auto h=coop181::mix(cohort,start);
    h=coop181::mix(coop181::mix(h,first),second);
    h=coop181::mix(coop181::mix(h,lease),ordinal);
    return h?h:1;
}
inline float location(unsigned seed){
    // One placement per contact, independent of the game's combat RNG.
    unsigned x=seed;
    x^=x<<13;x^=x>>17;x^=x<<5;
    return float((double(x)+.5)/4294967296.);
}
struct Side {
    Pair pair{};
    UnitState self{},other{};
    Event initial{};
    Snapshot score{};
    unsigned seat{coop181::missing},token{},last_input{};
    double delivery=transit;
    bool start(Pair id,Action role,UnitState own,UnitState rival,unsigned slot,unsigned key){
        if(!key || slot>=coop181::seats)return false;
        pair=id;self=own;other=rival;seat=slot;token=key;last_input=0;delivery=transit;
        if(!initial.begin(pair,role,self,other,location(key)))return false;
        score=initial.snapshot();score.serial=key;
        return true;
    }
    bool required()const{return seat!=coop181::missing;}
    bool done()const{return !required()||score.result!=Result::Pending;}
    double limit()const{return response_deadline(initial.snapshot());}
    Snapshot view(double age,bool pause)const {
        auto shown=score;
        if(shown.result==Result::Pending)project_response(shown,age);
        shown.paused=pause;return shown;
    }
    void advance(double age,const coop181::Actor& actor,double step=0.) {
        if(done() || !std::isfinite(age) || age<0 || actor.lease.generation!=pair.lease)return;
        // Ordered traffic can arrive in three-tick batches. Retain this
        // encounter's largest observed delay plus one batch. Both peers see
        // the same command age, independent of their local camera and ping.
        if(actor.delivery_ticks && actor.delivery_ticks<=coop181::max_age && step>=.001 && step<=.2){
            const auto budget=double(actor.delivery_ticks+batch_ticks)*step;
            delivery=std::max(delivery,std::min(maximum_transit,budget));
        }
        const auto& v=actor.response;
        if(actor.response_serial && actor.response_serial!=last_input && v.token==token &&
           v.enemy==pair.opponent && v.formation==pair.opponent_unit && (v.button==1||v.button==2)){
            const double at=double(v.elapsed_us)/1000000.;
            // Reject impossible future/far-past frames. A frame directed to the
            // wrong witness cannot advance, consume or re-arm this decision.
            if(at<=age+.201 && at<limit() && age-at<=std::max(1.6,delivery)+1e-6 &&
               age<=limit()+delivery){
                auto event=initial;
                if(event.update(pair,self,other,at,false)){
                    event.press(event.snapshot().serial,Button(v.button),true);
                    score=event.snapshot();score.serial=token;
                    last_input=actor.response_serial;
                }
            }
        }
        if(!done() && age>=limit()+delivery)score=view(limit()+1.,false);
    }
};
struct Exchange {
    Side first{},second{};
    unsigned start_tick{},cohort{};
    double interval{};
    bool begin(const Pair& pair,Action role,const UnitState& own,const UnitState& enemy,
               unsigned player,unsigned rival,unsigned rival_lease,unsigned tick,double step,
               unsigned order) {
        if(!pair.valid() || !std::isfinite(step) || step<.001 || step>.2)return false;
        *this={};start_tick=tick;interval=step;cohort=unsigned(pair.battle);
        const unsigned seed=token(cohort,tick,pair.player,pair.opponent,unsigned(pair.lease),order);
        if(!first.start(pair,role,own,enemy,player,seed))return false;
        if(rival==coop181::missing)return true;
        if(player==rival || !rival_lease)return false;
        const Pair mirror{pair.battle,rival_lease,pair.opponent,pair.player,pair.opponent_unit,pair.player_unit};
        const unsigned other=token(cohort,tick,mirror.player,mirror.opponent,rival_lease,order);
        return second.start(mirror,attacking(role)?Action::Defend:Action::Attack,enemy,own,rival,other);
    }
    double age(unsigned now)const{return double(now-start_tick)*interval;}
    bool complete()const{return first.required() && first.done() && second.done();}
    bool hit()const{
        if(!complete())return false;
        const auto allows=[](const Side& s){
            return !s.required() || combat_intent(s.score.action,s.score.result)==CombatIntent::Hit;
        };
        // If both principals are possessed, a successful timed defense blocks
        // the attack. Against an AI soldier the ordinary single meter suffices.
        return allows(first) && allows(second);
    }
};
} // namespace qte::duel181
