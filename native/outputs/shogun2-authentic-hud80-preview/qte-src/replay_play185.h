#pragma once
// The two roles are looked up in the *current* original encounter. Neither
// the body addresses nor the old animation plans come from the replay.
namespace replayfight185 {
struct Pair {
    Binding b{};
    unsigned session{};
    SelectionInput input{};
    NativePlan plans[2]{};
    NativeVerdict verdict{};
};
static Pair paired;
static volatile LONG busy,held;
static __declspec(thread) SelectorReplay* selector;
static __declspec(thread) const Pair* running;
static bool selected(unsigned caller,unsigned context,unsigned begin,unsigned end,unsigned flags,unsigned extra,NativeVerdict& verdict){
    return selector&&running&&selector->take(running->b.witness,caller,context,begin,end,flags,extra,verdict);
}
static bool matches(const Binding& b,const Event& e){
    return !(e.facing&rec::at_sea)&&b.player.serial==e.actor&&b.player.unit_serial==e.unit&&b.enemy.serial==e.target&&
        b.enemy.unit_serial==e.source&&b.player.unit!=b.enemy.unit&&b.player.side!=b.enemy.side&&
        e.proof==fingerprint(b.player,b.enemy);
}
static bool members(const Pair& pair){
    const auto& b=pair.b;
    auto r=reader();unsigned env{};
    if(!r.get(b.witness+4,env)||env!=b.env)return false;
    for(unsigned i=0;i<2;++i){
        const auto& member=i?b.enemy:b.player;
        NativeActor found{};uint32_t parent{},assignment{};
        if(!combat_identity(r,member.address,engine,found)||!same_actor(member,found)||
           !r.get(member.address+0x28,parent)||parent!=env||
           !r.get(member.address+0x21c,assignment)||assignment)return false;
    }
    return true;
}
static bool find_pair(Pair& result,unsigned env,unsigned address,uint64_t generation,unsigned session,const Event& e){
    auto r=reader();
    SelectionInput input{};
    if(!selection_input(r,address,engine,input)||env!=input.environment)return false;
    Binding b{env,address,generation};
    for(unsigned i=0;i<input.count;++i){
        uint32_t actor{},serial{},parent{};
        if(!r.get(input.begin+i*4,actor)||!actor||!r.get(actor+0x1c8,serial)||
           (serial!=e.actor&&serial!=e.target))continue;
        NativeActor body{};
        if(!actor_identity(r,actor,address,engine,body,true)||!r.get(actor+0x28,parent)||parent!=env)continue;
        if(body.serial==e.actor&&body.unit_serial==e.unit){if(b.player.address)return false;b.player=body;}
        if(body.serial==e.target&&body.unit_serial==e.source){if(b.enemy.address)return false;b.enemy=body;}
    }
    if(!b.player.address||!b.enemy.address||b.player.address==b.enemy.address||!matches(b,e))return false;
    b.flags=e.facing&rec::attacking;
    result={};result.b=b;result.session=session;result.input=input;
    return members(result);
}
static bool choose(Pair& p,const Event& e){
    const auto& b=p.b;
    auto r=reader();
    auto& input=p.input;
    auto retain=[&](){
        const bool first=e.facing&rec::takes_first;
        return input.count>2&&retain_selected_pair(nullptr,b.witness,first?b.player:b.enemy,first?b.enemy:b.player)&&
            selection_input(r,b.witness,engine,input)&&input.count==2&&input.environment==b.env;
    };
    if((e.facing&rec::retained_first)&&!retain())return false;
    // Consume exactly the one sort/role vote the live encounter performed.
    NativeVerdict native{};
    if(!select_once(r,selection_ports.calls(),input,native))return false;
    const bool attacks=b.flags&rec::attacking;
    if(native.attacker_address!=(attacks?b.player.address:b.enemy.address)||
       native.defender_address!=(attacks?b.enemy.address:b.player.address))return false;
    if(e.facing&rec::retained_last){
        const auto flags=input.flags;
        if(!retain())return false;
        input.flags=flags;
    }
    if(input.count!=2||!members(p))return false;
    native.outcome=0;p.verdict=native;
    for(unsigned i=0;i<2;++i){
        const auto& a=i?b.enemy:b.player;
        auto& plan=p.plans[i];plan.actor=a.address;plan.kind=a.kind;
        if(!r.get(a.address+0x1d0,plan.state)||!r.get(a.address+0x1d4,plan.clip))return false;
    }
    return true;
}
static bool perform(Pair& p,const Event& e,unsigned& answer){
    if(!matches(p.b,e)||!members(p))return false;
    const auto w=p.b.witness;
    if(e.kind==Kind::duel_target185){
        // A fresh encounter which the live possession declined, e.g. during
        // cooldown. Only replay a role draw if the game already took one.
        if(e.facing&rec::selected){
            if(!choose(p,e))return false;
        }else if(e.facing&rec::retained_first){
            const bool first=e.facing&rec::takes_first;
            if(p.input.count<=2||!retain_selected_pair(nullptr,w,first?p.b.player:p.b.enemy,
                                                       first?p.b.enemy:p.b.player))return false;
        }
        answer=1;return true;
    }
    const bool initial=e.kind==Kind::duel185;
    if(!initial&&((e.facing&rec::resolve)&&(p.b.flags&rec::waiting)))return false;
    if((e.facing&rec::waiting)&&!(e.facing&rec::resolve)&&!(p.b.flags&rec::waiting))return false;
    if(initial&&!choose(p,e))return false;
    const bool resolving=(e.facing&rec::resolve)!=0;
    SelectorReplay cache;
    if(resolving){
        if(e.facing&rec::routed){
            const bool player=(e.facing&rec::attacking)!=0;
            p.verdict.attacker_address=player?p.b.player.address:p.b.enemy.address;
            p.verdict.defender_address=player?p.b.enemy.address:p.b.player.address;
        }
        p.verdict.outcome=(e.facing&rec::hit)?5u:0u;
    }
    if((initial||resolving)&&!cache.arm(p.input,p.verdict))return false;
    if(!initial&&!resolving&&(e.facing&rec::prepare)&&!waiting_for_alignment(w))return false;
    auto* prior=selector;const auto* pair=running;
    running=&p;selector=initial||resolving?&cache:nullptr;
    answer=0;
    __try{
        if(resolving){
            unsigned stage{};
            answer=retarget::rebuild(w,p.verdict,p.plans,retarget_ports,stage,(e.facing&rec::routed)!=0);
        }else if(e.facing&rec::prepare)answer=native_prepare(reinterpret_cast<void*>(w));
        if(!(answer&255)&&(e.facing&rec::update))answer=native_update(reinterpret_cast<void*>(w));
    }__finally{running=pair;selector=prior;}
    if((initial||resolving)&&!cache.finish()&&!(answer&255))return false;
    if(e.facing&rec::rejected)answer=1;
    return bool(answer&255)==bool(e.facing&rec::rejected);
}
static bool playback(unsigned env,unsigned session,unsigned address,uint64_t gen,bool updating,unsigned& answer){
    Pair p{};Event e{};
    AcquireSRWLockShared(&lock);
    if(paired.session==session&&paired.b.matches(env,address,gen))p=paired;
    ReleaseSRWLockShared(&lock);
    const bool initial=!p.b.witness;
    auto inspect=[&](Kind kind){
        e={};e.kind=kind;
        // Never consume a boarding event from an older recording, even when
        // every numeric actor and unit identifier coincides with a land pair.
        return call(rec::Op::inspect,env,&e)&&rec::valid_call(e)&&!(e.facing&rec::at_sea)&&
               bool(e.facing&rec::updating)==updating&&
               (initial?find_pair(p,env,address,gen,session,e):matches(p.b,e));
    };
    if(initial){
        if(!inspect(Kind::duel185)&&!inspect(Kind::duel_target185))return false;
    }else if(!inspect(Kind::duel_phase185))return false;
    if(InterlockedCompareExchange(&busy,1,0)){answer=0;return true;}
    bool handled=false;
    __try{
        if(!call(rec::Op::consume,env,&e))return false;
        handled=true;
        const bool ok=perform(p,e,answer);
        AcquireSRWLockExclusive(&lock);
        if(e.kind!=Kind::duel_target185){
            if(!ok||(answer&255)||(((e.facing&rec::resolve)||(p.b.flags&rec::waiting))&&!(e.facing&rec::waiting)))
                paired={};
            else{
                if(e.facing&rec::waiting)p.b.flags|=rec::waiting;
                paired=p;
            }
            InterlockedExchange(&held,LONG(paired.b.witness));
        }
        ReleaseSRWLockExclusive(&lock);
        if(!ok){call(rec::Op::stop,env);answer=1;}
    }__finally{InterlockedExchange(&busy,0);}
    return handled;
}
static void remove(unsigned address,uint64_t gen){
    AcquireSRWLockExclusive(&lock);
    if(active.witness==address&&active.lifetime==gen)active={};
    if(paired.b.witness==address&&paired.b.lifetime==gen){paired={};InterlockedExchange(&held,0);}
    ReleaseSRWLockExclusive(&lock);
}
// Keep the reservation through delayed native alignment. The manager may
// issue a prepare *or* an update before the first frame of the resolved clip.
static bool follows(const Observed& s,unsigned answer){
    if((answer&255)||!s.pair.player.address||!((s.flags&rec::resolve)||(s.pair.flags&rec::waiting)))return false;
    const auto w=s.pair.witness;
    uint8_t active_byte{},playing{};
    auto r=reader();
    return waiting_for_alignment(w)||(r.get(w+0xc,active_byte)&&active_byte==1&&r.get(w+0xd1,playing)&&!playing);
}
// Admission can reject a fresh encounter before any original prepare call.
// Verify both actors against the unprepared witness. A foreign encounter
// forwarded to the engine, or a vote involving only other soldiers, is stock.
static void declined(Observed& s,unsigned answer){
    if(!(answer&255)||!s.considered||s.pair.player.address||(s.flags&(rec::prepare|rec::update|rec::resolve)))return;
    const auto w=s.pair.witness;
    const auto env=s.pair.env;
    const auto own=fps_actor();
    if(!own)return;
    SelectionInput input{};
    auto r=reader();
    if(!selection_input(r,w,engine,input)||input.environment!=env)return;
    const auto& vote=s.vote;
    const bool selected=vote.attacker_address!=0;
    if(selected&&vote.attacker_address!=own&&vote.defender_address!=own)return;
    const auto opponent=vote.attacker_address==own?vote.defender_address:vote.attacker_address;
    NativeActor player{},other{};
    if(!actor_identity(r,own,w,engine,player,true))return;
    bool found=false;
    for(unsigned i=0;i<input.count;++i){
        uint32_t actor{},parent{};
        if(!r.get(input.begin+i*4,actor)||!actor||!r.get(actor+0x28,parent)||parent!=env)return;
        if(actor==own){found=true;continue;}
        if((opponent&&actor!=opponent)||other.address)continue;
        NativeActor body{};
        if(actor_identity(r,actor,w,engine,body,true)&&player.side!=body.side&&player.unit!=body.unit)
            other=body;
    }
    if(!found||!other.address)return;
    s.declined=true;s.pair.player=player;s.pair.enemy=other;
    if(selected)s.flags|=rec::selected;
    if(vote.attacker_address==own)s.flags|=rec::attacking;
    if(s.first==own)s.flags|=rec::takes_first;
}
static bool conflict(unsigned candidate,unsigned actor=0){
    if(!held&&!running)return false;
    Pair p{};
    if(running)p=*running;
    else{
        AcquireSRWLockShared(&lock);p=paired;ReleaseSRWLockShared(&lock);
    }
    const auto& b=p.b;
    if(!b.witness||candidate==b.witness||!candidate||candidate>UINT32_MAX-0x100)return false;
    auto r=reader();
    const bool overlap=actor?reservation::preserve_release(r,engine,b.witness,candidate,actor,b.player,b.enemy):
                             reservation::overlaps(r,engine,b.witness,candidate,b.player,b.enemy);
    if(!overlap)return false;
    uint32_t env{};
    return r.get(candidate+4,env)&&env==b.env&&call(rec::Op::state,env)==((p.session<<2)|rec::watch)&&
           lifetimes.matches140(b.witness,b.lifetime)&&members(p);
}
static bool protects(unsigned one,unsigned two){
    const auto* p=running;
    if(!p||!((one==p->b.player.address&&two==p->b.enemy.address)||
             (two==p->b.player.address&&one==p->b.enemy.address)))return false;
    uint32_t a{},b{};uint8_t playing{};
    auto r=reader();
    return r.get(one+0x688,a)&&r.get(two+0x688,b)&&a==p->b.witness&&a==b&&
           r.get(a+0xd1,playing)&&!playing&&members(*p);
}
}
