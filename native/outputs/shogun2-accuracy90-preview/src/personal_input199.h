#pragma once
#include "protocol.h"
// Local input intent only; these bits are never added to the shared movement ABI.
constexpr unsigned ChargePrimary199=1u<<16;
inline bool charge_forward_sprint199(unsigned movement){
    return (movement&(FORWARD|RUN|BACKWARD|LEFT|RIGHT))==(FORWARD|RUN);
}
inline unsigned charge_intent199(unsigned movement,bool primary,bool aiming,bool owned){
    return owned?(movement|((primary&&!aiming)?ChargePrimary199:0u)):0u;
}
struct ChargeHold199 {
    static constexpr uint64_t hold_ms=150;
    unsigned lease{};
    uint64_t started{};
    unsigned sample(unsigned input,unsigned current_lease,uint64_t now){
        if(!current_lease||!charge_forward_sprint199(input)||!(input&ChargePrimary199)){
            lease=0;
            return input&~ChargePrimary199;
        }
        if(lease!=current_lease){
            lease=current_lease;
            started=now;
        }
        return now-started>=hold_ms?input:input&~ChargePrimary199;
    }
};
struct ClimbRequest199 {
    SRWLOCK lock=SRWLOCK_INIT;unsigned generation{};uint64_t tick{};
    void set(unsigned lease,uint64_t now){AcquireSRWLockExclusive(&lock);generation=lease;tick=now;ReleaseSRWLockExclusive(&lock);}
    void clear(){set(0,0);}
    bool take(unsigned lease,uint64_t now){AcquireSRWLockExclusive(&lock);bool result=generation&&generation==lease&&now>=tick&&now-tick<=250;generation=0;tick=0;ReleaseSRWLockExclusive(&lock);return result;}
};

// One camera sample belongs to one possession. The first six values are
// shared only between the adapter and QTE DLL in this same game process.
// A soldier serial may be zero. The physical actor address may not.
struct Opponent174 {
    unsigned words[6]{}; // body, serial, formation, formation serial, side, kind
    uintptr_t rider{},environment{};
    unsigned rider_serial{};
};
struct AttackPress174 {
    static constexpr uint64_t window_ms=350,sight_ms=150;
    struct Sample {
        Opponent174 target{};
        unsigned lease{},actor{},unit{};
        uint64_t at{};
        bool current(unsigned l,unsigned a,unsigned u,uint64_t now,uint64_t lifetime)const{
            return l&&lease==l&&actor==a&&unit==u&&target.words[0]&&now>=at&&now-at<=lifetime;
        }
    };
    SRWLOCK lock=SRWLOCK_INIT;
    Sample sight{},tap{};
    unsigned sequence{},token{};
    bool awaiting_release{};
    void publish(unsigned lease,unsigned actor,unsigned unit,uint64_t now,const Opponent174& target){
        AcquireSRWLockExclusive(&lock);
        sight={target,lease,actor,unit,now};
        ReleaseSRWLockExclusive(&lock);
    }
    void press(unsigned lease,unsigned actor,unsigned unit,uint64_t now,bool sprint=false){
        AcquireSRWLockExclusive(&lock);
        token=0;
        awaiting_release=sprint;
        if(sight.current(lease,actor,unit,now,sight_ms)){
            tap=sight;tap.at=now;
            if(!++sequence)++sequence;
            token=sequence;
        }
        ReleaseSRWLockExclusive(&lock);
    }
    // Capture the opponent at button-down, but expose a sprint tap only on
    // early release. A hold must never start an ordinary attack before charge.
    void resolve_sprint(bool held,uint64_t now){
        AcquireSRWLockExclusive(&lock);
        if(awaiting_release&&token){
            if(now<tap.at||now-tap.at>=ChargeHold199::hold_ms)token=0;
            else if(!held)awaiting_release=false;
        }
        ReleaseSRWLockExclusive(&lock);
    }
    void clear(unsigned expected=0){
        AcquireSRWLockExclusive(&lock);
        if(!expected||token==expected)token=0;
        ReleaseSRWLockExclusive(&lock);
    }
    // Peek and commit are separate. A wrong encounter, delayed consumer,
    // or superseded press cannot spend the player's next click.
    unsigned peek(unsigned lease,unsigned actor,unsigned unit,uint64_t now,Opponent174& target){
        AcquireSRWLockShared(&lock);
        unsigned result=token&&!awaiting_release&&tap.current(lease,actor,unit,now,window_ms)?token:0;
        if(result)target=tap.target;
        ReleaseSRWLockShared(&lock);
        return result;
    }
    bool consume(unsigned expected){
        AcquireSRWLockExclusive(&lock);
        const bool match=expected&&token==expected;
        if(match)token=0;
        ReleaseSRWLockExclusive(&lock);
        return match;
    }
};

// Owned by the input poller. A held button cannot start a new gesture after
// leaving aim, a menu, a charge or a defensive prompt.
struct CheerHold172 {
    static constexpr uint64_t hold_ms=500;
    unsigned lease{};
    uint64_t started{};
    bool sample(bool pressed,bool held,bool eligible,unsigned current,uint64_t now){
        if(!current||!eligible||!held){lease=0;return false;}
        if(pressed){lease=current;started=now;}
        if(lease!=current||now<started){lease=0;return false;}
        if(now-started<hold_ms)return false;
        lease=0;
        return true;
    }
};
