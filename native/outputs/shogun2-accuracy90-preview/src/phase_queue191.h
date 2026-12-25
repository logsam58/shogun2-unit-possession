#pragma once
// A two-PC *offline* adapter at the BCQ boundary. No socket, process, timer,
// Steam API, hook or game pointer. Do not include this in the game DLL.
// All calls including input drain and handoff are on the simulation owner.
// Transport supplies its own trusted connection-to-seat mapping. The payload
// never confers authority. The consumer must preflight the ENTIRE ordered set
// using its current registry, native permissions, order and route state.
#include "phase_gate191.h"
#include "../../../common/coop_protocol181.h"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <cstring>
#include <deque>
#include <limits>
#include <stdexcept>
#include <vector>

namespace phase191 {
using Byte = unsigned char;
using Bytes = std::vector<Byte>;
inline void put(Bytes& out,U32 n) {
    for (unsigned i=0;i<4;++i) out.push_back(Byte(n>>(8*i)));
}
inline void put(Bytes& out,const Digest& n) { out.insert(out.end(),n.begin(),n.end()); }
inline U32 get(const Byte* a) {
    return U32(a[0]) | U32(a[1])<<8 | U32(a[2])<<16 | U32(a[3])<<24;
}
inline Digest sha(const Bytes& input) {
    struct Algorithm {
        BCRYPT_ALG_HANDLE h{};
        ~Algorithm(){ if(h) BCryptCloseAlgorithmProvider(h,0); }
    } algorithm;
    Digest result{};
    if (input.size()>std::numeric_limits<ULONG>::max() ||
        BCryptOpenAlgorithmProvider(&algorithm.h,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0 ||
        BCryptHash(algorithm.h,nullptr,0,const_cast<Byte*>(input.data()),
                   ULONG(input.size()),result.data(),ULONG(result.size()))<0)
        throw std::runtime_error("phase digest unavailable");
    return result;
}
inline Digest profile(const Offer& offer) {
    Bytes bytes{'S','2','P','F'};
    put(bytes,offer.protocol);
    put(bytes,offer.support);
    put(bytes,offer.roster);
    put(bytes,offer.session);
    put(bytes,offer.rate);
    for (const auto& id:offer.id) put(bytes,id);
    return sha(bytes);
}

constexpr U32 keep=64, max_items=32, max_pending=64, reserved=512;
constexpr U32 capacity=coop181::wire_bytes, max_buffer=capacity*8;
constexpr U32 header=92, max_envelope=header+max_items*8+capacity;
constexpr U32 last_phase=40000000; // stop before any 32-bit elapsed-ms wrap
constexpr U64 timeout=2000000;
static_assert(coop181::max_age==32 && coop181::lease_ticks==48 && coop181::handshake_ticks==120,
              "Age, lease and cohort durations are full native ticks");
struct Item {
    U32 serial{};
    Bytes records; // atomic BCQ transaction, possibly several frames (e.g. move + guard)
};
struct Batch {
    U32 phase{}, seat{};
    Digest before{};
    std::vector<Item> orders;
};
struct Pair {
    Batch by_seat[2];
    U32 phase() const { return by_seat[0].phase; }
    bool full() const { return (phase()&1)==0; }
    U32 native_ticks() const { return phase()/2; }
};
struct Receipt {
    U32 world{}, results{}, mode_ms{}, marker_ms{};
    Digest state{};
};
enum class State { Original, Active, Paused, Closed, Stopped };
enum class Reason { None, Thread, Time, Expired, Sequence, Session, Payload, Conflict, History,
                    StateHash, Manifest, Authority, Clock, Transition, Connection, Execution };
enum class Result { Wait, Ok, Busy, Stopped };
struct Metrics {
    U32 admitted{}, peak{}, peak_bytes{}, blocked{}, carry{}, attempts{}, retries{}, duplicates{},
        empty{}, late{}, releases{}, reorders{}, stalls{};
};
struct Budget {
    U32 bytes{};
    // Stock frames stay opaque (including selection, orientation, flags and priority).
    // The engine remains their only decoder. Reject fragments or a foreign mod seat.
    bool add(const Bytes& records,U32 seat) {
        if (records.size()<7 || records.size()>capacity-bytes) return false;
        const auto size=U32(records.size());
        U32 n=0;
        while (n<size) {
            if (size-n<7) return false;
            const auto p=records.data()+n;
            const U32 count=coop181::length(p);
            if (count<7 || count>size-n) return false;
            if (coop181::key(p)==coop181::descriptor) {
                coop181::Action item{};
                if (!coop181::parse(p,count,item) || item.slot!=seat ||
                    bytes+n+count>capacity-reserved) return false;
            }
            n+=count;
        }
        bytes+=size;
        return true;
    }
};

// S2C2 little endian, one proposal per seat, including a zero-count proposal.
// Never reconstruct an order from a preview or send a summary without its BCQ.
// Each serial is a transport transaction, separate from any S2PB serial.
inline Bytes pack(const Offer& offer,const Digest& config,const Batch& batch) {
    Bytes data{'S','2','C','2'};
    put(data,version); put(data,U32(offer.epoch)); put(data,U32(offer.epoch>>32));
    put(data,batch.phase); put(data,batch.seat); put(data,config); put(data,batch.before);
    put(data,U32(batch.orders.size()));
    for (const auto& order:batch.orders) {
        put(data,order.serial); put(data,U32(order.records.size()));
        data.insert(data.end(),order.records.begin(),order.records.end());
    }
    return data;
}
inline bool unpack(const Bytes& data,const Offer& offer,const Digest& config,U32 seat,Batch& out) {
    if (data.size()<header || data.size()>max_envelope || std::memcmp(data.data(),"S2C2",4)) return false;
    const auto p=data.data();
    const auto count=get(p+88);
    if (get(p+4)!=version || get(p+8)!=U32(offer.epoch) || get(p+12)!=U32(offer.epoch>>32) ||
        get(p+20)!=seat || std::memcmp(p+24,config.data(),32) || count>max_items) return false;
    Batch next{};
    next.phase=get(p+16); next.seat=seat;
    std::memcpy(next.before.data(),p+56,32);
    if (!next.phase || next.phase>last_phase || next.before==Digest{}) return false;
    U32 pos=header;
    Budget budget{};
    for (U32 i=0;i<count;++i) {
        if (data.size()-pos<8) return false;
        const auto serial=get(p+pos), length=get(p+pos+4);
        pos+=8;
        if (!serial || length>data.size()-pos) return false;
        Item order{serial,Bytes(p+pos,p+pos+length)};
        if (!budget.add(order.records,seat)) return false;
        next.orders.push_back(std::move(order));
        pos+=length;
    }
    if (pos!=data.size()) return false;
    out=std::move(next);
    return true;
}

class Session {
    struct Slot {
        U32 phase{};
        Bytes wire[2];
    };
    struct Waiting { U64 entered{}; Item item; };
    const DWORD owner_=GetCurrentThreadId();
    const Offer me_;
    const Digest config_;
    // Two future indices may be held while retaining 64 completed pairs.
    std::array<Slot,keep+2> history_{};
    std::deque<Waiting> pending_;
    U32 bytes_{}, next_serial_{}, last_[2]{}, phase_{}, close_count_{};
    U64 due_{}, clock_{}, started_{}, last_full_{};
    Digest previous_{}, ballot_{};
    Bytes frozen_;
    bool prepared_{}, submitted_{}, busy_{};
    Pair set_{};
    // Both opportunities share one native-sized BCQ per issuing seat.
    // Keep room for stock commands even across the half boundary.
    Budget occupied_[2]{},next_usage_[2]{};
    State state_=State::Original;
    Reason reason_=Reason::None;
    Metrics metrics_{};

    bool owner() const { return GetCurrentThreadId()==owner_; }
    Result stop(Reason why) {
        if (state_!=State::Stopped) { state_=State::Stopped; reason_=why; }
        return Result::Stopped;
    }
    bool enter() {
        if (!owner()) return false; // a foreign producer must not mutate owner state
        if (state_!=State::Active) return false;
        if (busy_) { stop(Reason::Transition); return false; }
        return true;
    }
    bool time(U64 now) {
        if (now<clock_ || now>std::numeric_limits<U64>::max()-timeout-period_us) {
            stop(Reason::Time); return false;
        }
        if (now>due_ && now-due_>timeout) { stop(Reason::Expired); return false; }
        clock_=now; return true;
    }
    Slot& allocate(U32 p) {
        auto& h=history_[p%history_.size()];
        if (h.phase!=p) { h=Slot{}; h.phase=p; }
        return h;
    }
    bool outstanding() const {
        if (!pending_.empty() || !frozen_.empty() || prepared_ || submitted_) return true;
        for (const auto& h:history_) if (h.phase>phase_) return true;
        return false;
    }
public:
    explicit Session(const Offer& me):me_(me),config_(profile(me)){}
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    Gate open(const Offer& peer,U64 origin) {
        if (!owner() || state_!=State::Original || origin>std::numeric_limits<U64>::max()-timeout-period_us)
            return Gate::Unsupported;
        const Gate gate=offline_gate(me_,peer);
        if (gate!=Gate::Offline) return gate;
        state_=State::Active; previous_=me_.id[Start]; clock_=last_full_=origin;
        due_=origin+period_us;
        return gate;
    }
    State state() const { return state_; }
    Reason reason() const { return reason_; }
    const Metrics& metrics() const { return metrics_; }
    U64 due() const { return due_; }
    U32 phase() const { return phase_; }
    U32 depth() const { return U32(pending_.size()); }
    const Digest& prior() const { return previous_; }
    const Digest& configuration() const { return config_; }

    Result queue(U64 now,const Item& event) {
        if (!enter() || !time(now)) return Result::Stopped;
        if (!event.serial || event.serial!=next_serial_+1) return stop(Reason::Sequence);
        Budget one{};
        if (!one.add(event.records,me_.seat)) return stop(Reason::Payload);
        if (pending_.size()==max_pending || one.bytes>max_buffer-bytes_) {
            ++metrics_.blocked;
            return Result::Busy; // ownership stays with caller, including this serial
        }
        pending_.push_back({now,event});
        bytes_+=one.bytes; next_serial_=event.serial;
        ++metrics_.admitted;
        metrics_.peak=std::max(metrics_.peak,depth());
        metrics_.peak_bytes=std::max(metrics_.peak_bytes,bytes_);
        return Result::Ok;
    }
    // The caller drains an already sampled bounded input ledger into queue()
    // before sealing. No polling inside the writer and no mutation on retries.
    Result propose(U64 now,Bytes& output) {
        if (!enter() || !time(now)) return Result::Stopped;
        if (submitted_ || now<due_) return Result::Wait;
        if (phase_>=last_phase) return stop(Reason::Sequence);
        if (frozen_.empty()) {
            Batch b{phase_+1,me_.seat,previous_,{}};
            Budget budget=occupied_[me_.seat];
            for (const auto& entry:pending_) {
                if (entry.entered>now || b.orders.size()>=max_items ||
                    !budget.add(entry.item.records,me_.seat)) break;
                b.orders.push_back(entry.item);
            }
            close_count_=U32(b.orders.size());
            metrics_.carry+=depth()-close_count_;
            if (!close_count_) ++metrics_.empty;
            if (now-due_>=period_us) ++metrics_.late;
            frozen_=pack(me_,config_,b);
        } else ++metrics_.retries;
        output=frozen_;
        ++metrics_.attempts;
        started_=now;
        return Result::Ok;
    }
    Result sent(bool success) {
        if (!enter()) return Result::Stopped;
        if (frozen_.empty() || submitted_) return stop(Reason::Sequence);
        if (!success) return Result::Wait;
        auto& slot=allocate(phase_+1);
        slot.wire[me_.seat]=std::move(frozen_);
        frozen_.clear();
        for (U32 i=0;i<close_count_;++i) {
            bytes_-=U32(pending_.front().item.records.size());
            pending_.pop_front();
        }
        submitted_=true;
        return Result::Ok;
    }
    Result receive(U32 connection,const Bytes& bytes) {
        if (!enter()) return Result::Stopped;
        if (connection!=1-me_.seat) return stop(Reason::Session);
        Batch b{};
        if (!unpack(bytes,me_,config_,connection,b)) return stop(Reason::Payload);
        if (b.phase>phase_+2) return stop(Reason::Sequence);
        if (b.phase<=phase_ && phase_-b.phase>=keep) return stop(Reason::History);
        auto& h=allocate(b.phase);
        if (!h.wire[connection].empty()) {
            if (h.wire[connection]!=bytes) return stop(Reason::Conflict);
            ++metrics_.duplicates; return Result::Wait;
        }
        if (b.phase<=phase_) return stop(Reason::History);
        if (b.phase==phase_+2) ++metrics_.reorders;
        h.wire[connection]=bytes;
        return Result::Ok;
    }
    Result retry(U32 p,Bytes& data) {
        if (!enter()) return Result::Stopped;
        const auto& h=history_[p%history_.size()];
        if (!p || h.phase!=p || h.wire[me_.seat].empty() || (p<=phase_ && phase_-p>=keep))
            return stop(Reason::History);
        data=h.wire[me_.seat]; ++metrics_.retries;
        return Result::Ok;
    }

    // Preflight is side-effect free. Both seats must report the same ordered
    // manifest before either starts writing. A missing seat is never an idle one.
    template<class Validate>
    Result prepare(U64 now,Validate check,Digest& ballot) {
        if (!enter() || !time(now)) return Result::Stopped;
        if (prepared_) { ballot=ballot_; return Result::Ok; }
        if (!submitted_) return Result::Wait;
        const Slot& h=history_[(phase_+1)%history_.size()];
        if (h.phase!=phase_+1 || h.wire[0].empty() || h.wire[1].empty()) {
            ++metrics_.stalls; return Result::Wait;
        }
        Bytes manifest{'S','2','M','2'};
        for (U32 who=0;who<2;++who) {
            const auto& data=h.wire[who];
            Batch& b=set_.by_seat[who];
            if (!unpack(data,me_,config_,who,b) || b.phase!=h.phase) return stop(Reason::Payload);
            if (b.before!=previous_) return stop(Reason::StateHash);
            U32 serial=last_[who];
            auto& used=next_usage_[who];
            used=occupied_[who];
            for (const auto& order:b.orders) {
                if (!order.serial || order.serial!=++serial) return stop(Reason::Sequence);
                if (!used.add(order.records,who)) return stop(Reason::Payload);
            }
            put(manifest,U32(data.size()));
            manifest.insert(manifest.end(),data.begin(),data.end());
        }
        busy_=true;
        try {
            if (!check(static_cast<const Pair&>(set_))) return stop(Reason::Authority);
            ballot_=sha(manifest);
        } catch (...) { return stop(Reason::Execution); }
        busy_=false;
        if (state_!=State::Active) return Result::Stopped;
        ballot=ballot_; prepared_=true;
        return Result::Ok;
    }
    template<class Writer>
    Result commit(U64 now,U32 connection,const Digest& remote,Writer write) {
        if (!enter() || !time(now)) return Result::Stopped;
        if (!prepared_) return Result::Wait;
        if (connection!=1-me_.seat || remote!=ballot_) return stop(Reason::Manifest);
        // Never squeeze another full step behind a delayed one.
        if (set_.full() && now-last_full_<period_us) return Result::Wait;
        busy_=true;
        Receipt r{};
        const U32 full=set_.full()?1u:0u;
        try {
            // A writer must revalidate at this boundary before *any* writes.
            if (!write(static_cast<const Pair&>(set_),r)) return stop(Reason::Execution);
            if (r.world!=full || r.results!=full || r.mode_ms!=full*world_ms ||
                r.marker_ms!=full*world_ms) return stop(Reason::Clock);
            if (r.state==Digest{} || state_!=State::Active) return stop(Reason::StateHash);
            Bytes next{'S','2','H','2'};
            put(next,ballot_); put(next,r.state);
            previous_=sha(next);
        } catch (...) { return stop(Reason::Execution); }
        for (const auto& b:set_.by_seat)
            if (!b.orders.empty()) last_[b.seat]=b.orders.back().serial;
        ++phase_; ++metrics_.releases;
        if (full) last_full_=now;
        for (U32 who=0;who<2;++who) occupied_[who]=full?Budget{}:next_usage_[who];
        // Stay on the absolute grid while there is time left. If the vote
        // consumes a whole period, the next proposal can leave at that
        // boundary. Do not idle another 50 ms, or send overdue proposals
        // in a burst after a late producer. A result still needs both votes.
        const U64 next_grid=due_+period_us;
        due_=now<next_grid ? next_grid : std::max(now,started_+period_us);
        prepared_=submitted_=busy_=false;
        set_=Pair{};
        return Result::Ok;
    }
    // These are peer-confirmed boundary operations. A transport failure
    // terminates this epoch. No path back into the original stream mid-run.
    Result pause(U32 connection,U32 ordinal,const Digest& remote) {
        if (!enter()) return Result::Stopped;
        if (connection!=1-me_.seat || ordinal!=phase_ || remote!=previous_ ||
            (phase_&1) || outstanding()) return stop(Reason::Transition);
        state_=State::Paused; return Result::Ok;
    }
    Result resume(const Offer& peer,U32 ordinal,const Digest& remote,U64 now) {
        if (!owner()) return Result::Stopped;
        if (state_!=State::Paused || offline_gate(me_,peer)!=Gate::Offline ||
            ordinal!=phase_ || remote!=previous_ || now<clock_ ||
            now>std::numeric_limits<U64>::max()-timeout-period_us) return stop(Reason::Transition);
        clock_=last_full_=now; due_=now+period_us;
        state_=State::Active; return Result::Ok;
    }
    Result finish(U32 connection,U32 ordinal,const Digest& remote) {
        if (!enter()) return Result::Stopped;
        if (connection!=1-me_.seat || !phase_ || ordinal!=phase_ || (phase_&1) || outstanding())
            return stop(Reason::Transition);
        if (remote!=previous_) return stop(Reason::StateHash);
        state_=State::Closed;
        return Result::Ok;
    }
    Result disconnect() {
        if (!owner()) return Result::Stopped;
        return stop(Reason::Connection);
    }
};
} // namespace phase191
