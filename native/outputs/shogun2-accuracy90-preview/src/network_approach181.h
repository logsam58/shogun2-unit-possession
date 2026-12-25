#pragma once
namespace network_motion181 {
static bool live(const coop181::World&,const coop181::Actor&,unsigned);
static bool pace(const coop181::World&,const coop181::Actor&,bool,float&,float&,float&);
}

// An F/A edge carries no coordinates, target, actor pointer or wall policy.
// Every participant resolves the same bottom portal from the current ordered
// pose, then uses the native independent subgroup and the ordered wall attachment.
namespace network_approach181 {
using coop181::World;
using coop181::Actor;
enum class Phase : unsigned { Idle, Approach, Attached, Returning };
struct Route {
    Proximity147 member{};
    ClimbEntry153 path{};
    unsigned cohort{},serial{};
    Phase phase{};
    bool same(const World& world,const Actor& row)const{
        return cohort==world.cohort&&world.battle==member.environment&&row.person==member.actor&&
            row.formation==member.unit&&row.lease.actor==member.actor_id&&row.lease.unit==member.unit_id&&
            row.lease.generation==member.generation;
    }
};
static SRWLOCK lock=SRWLOCK_INIT;
static Route lanes[coop181::seats];
static volatile LONG busy;
static volatile LONG occupants[coop181::seats];
static __declspec(thread) bool in_unit;
static Route get(unsigned slot){
    AcquireSRWLockShared(&lock);
    const auto value=lanes[slot];
    ReleaseSRWLockShared(&lock);
    return value;
}
static void put(unsigned slot,const Route& route){
    AcquireSRWLockExclusive(&lock);
    lanes[slot]=route;
    InterlockedExchange(&occupants[slot],route.phase==Phase::Idle?0:LONG(route.member.actor));
    if(route.phase==Phase::Idle)InterlockedAnd(&busy,~LONG(1u<<slot));
    else InterlockedOr(&busy,LONG(1u<<slot));
    ReleaseSRWLockExclusive(&lock);
}
static bool nearest(uintptr_t actor,float yaw,Wall97& chosen){
    return wall_entry192::aimed(actor,yaw,chosen);
}
static bool owned(const World& w,const Actor& row,unsigned slot){
    const auto a=row.person,u=row.formation;
    unsigned holder{};
    return a&&row.locomotion==a&&!row.lease.mounted()&&row.lease.generation&&u&&
        (w.mask>>slot&1)&&w.tick-row.lease.refreshed<=coop181::lease_ticks&&
        native_battle_has_network(w.battle)&&field<uintptr_t>(w.battle,8)==w.common&&
        network_authority181::holder(w.battle,u,holder)&&holder==slot&&
        field<unsigned>(u,4)==row.lease.unit&&unit_member130(u,a)&&
        actor152::human(base,field<uintptr_t>(a,0))&&field<uintptr_t>(a,0x28)==w.battle&&
        field<unsigned>(a,0x1c8)==row.lease.actor&&field<uintptr_t>(a,0x214)==u&&
        field<unsigned char>(a,0xf0)==1&&!field<uintptr_t>(a,0x210);
}
static bool independent(const Route& route){
    const auto& p=route.member;
    return p.independent&&squad_registered130(p.independent,p.unit,p.environment)&&
        field<unsigned>(p.independent,8)==2&&field<uintptr_t>(p.actor,0x3b4)==p.independent&&
        squad_matches130(p.independent,p.actor)==1;
}
// Fast negative filter for the native idle/move hooks. A positive match
// must still pass all current roster, actor, lease and route checks.
static bool claimed(uintptr_t actor){
    if(!actor||!busy)return false;
    for(const auto& value:occupants)if(uintptr_t(value)==actor)return true;
    return false;
}
static bool controlling(uintptr_t actor,const void* goal,uintptr_t queued_pipe=0){
    if(!claimed(actor))return false;
    const auto mask=unsigned(busy);
    for(unsigned slot=0;slot<coop181::seats;++slot){
        if(!(mask>>slot&1))continue;
        const auto route=get(slot);
        if(route.member.actor!=actor||(route.phase!=Phase::Approach&&route.phase!=Phase::Attached))continue;
        World w{};
        if(!network181::world(&w))return false;
        const auto& row=w.players[slot];
        if(!route.same(w,row)||!owned(w,row,slot)||!independent(route))continue;
        if(!goal&&(wall_subject97(actor)||native_airborne_subject99(actor)))return true;
        const auto& path=route.path;
        Wall97 wall{};
        if(route.phase==Phase::Approach&&!goal&&(!queued_pipe||queued_pipe==path.pipe)&&
           !field<uintptr_t>(actor,0x18)&&
           read_wall97(actor,path.pipe,wall)&&wall.id==path.pipe_id&&wall.phase==path.phase&&
           wall_entry192::reachable(actor,wall)&&
           !std::memcmp(reinterpret_cast<void*>(actor+0x420),path.goal,sizeof path.goal))return true;
    }
    return false;
}
static bool personal(uintptr_t actor){
    __try{return controlling(actor,nullptr);}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

// The current unit callback owns all changes to squad membership. Do not
// replace a native regroup, a new destination or somebody else's subgroup.
static void finish(Route& route){
    auto& p=route.member;
    const auto actor=p.actor,u=p.unit;
    if(route.phase==Phase::Idle)return;
    const bool valid=proximity_identity147(p,u);
    const bool posted=valid&&independent(route);
    if(posted){
        if(field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x688)||wall_subject97(actor)||
           native_airborne_subject99(actor)||native_recovery103(actor)||network_mount_transition181(actor,u,p.environment)){
            route.phase=Phase::Returning;
            return;
        }

        route.path.started=false;
        auto target=squad_registered130(p.formation,u,p.environment)?p.formation:field<uintptr_t>(u,0xb9c);
        if(target==p.independent){
            // The last ordinary group may have retired during the climb.
            using Policy=unsigned(__thiscall*)(void*);
            using Factory=uintptr_t(__thiscall*)(void*,unsigned);
            const auto policy=reinterpret_cast<Policy>(base+0x1672b0)(reinterpret_cast<void*>(u));
            target=reinterpret_cast<Factory>(base+0x166d60)(reinterpret_cast<void*>(u),policy);
        }
        if(!squad_registered130(target,u,p.environment)||target==p.independent){
            route.phase=Phase::Returning;return;
        }
        // Zero preserves live slot and wall orders. Never issue a unit reform.
        original_member_transfer130(reinterpret_cast<void*>(target),actor,0);
        if(field<uintptr_t>(actor,0x3b4)!=target||squad_matches130(target,actor)!=1){
            route.phase=Phase::Returning;return;
        }
        if(field<uintptr_t>(u,0xb9c)==p.independent)
            reinterpret_cast<UnitTick130>(base+0x16b180)(reinterpret_cast<void*>(u));
    }
    if(squad_registered130(p.independent,u,p.environment)&&field<unsigned>(p.independent,8)==2&&
       field<uintptr_t>(u,0xb9c)!=p.independent&&
       !field<unsigned>(p.independent,0x18)){
        using Retire=bool(__thiscall*)(void*,uintptr_t);
        if(!reinterpret_cast<Retire>(base+0x169130)(reinterpret_cast<void*>(u+0xb64),p.independent)){
            route.phase=Phase::Returning;return;
        }
    }
    p.independent=0;route.phase=Phase::Idle;
}

static void check_route(Route& r,const World& w,const Actor& row,unsigned slot){
    const auto a=row.person;
    Wall97 wall{};
    if(!controlling(a,nullptr,r.path.pipe)||!read_wall97(a,r.path.pipe,wall)){finish(r);return;}
    const auto admission=wall_entry192::admission(a,wall);
    if(admission==wall_entry192::Admission::Wait){
        wall_entry192::stale(r.path,w.common);
        if(r.path.elapsed<8.f)return;
    }else if(admission==wall_entry192::Admission::Enter&&wall_entry192::enter(a,wall)){
        r.phase=Phase::Attached;
        put(slot,r);
        return;
    }
    finish(r);
}
static void start(Route& r,const World& w,const Actor& row,unsigned slot){
    const auto actor=row.person,u=row.formation;
    r={};r.cohort=w.cohort;r.serial=row.climb_serial;
    auto& p=r.member;
    p.environment=w.battle;p.actor=actor;p.unit=u;p.actor_id=row.lease.actor;
    p.unit_id=row.lease.unit;p.generation=row.lease.generation;
    if(!original_member_transfer130||!network_motion181::live(w,row,slot)||!owned(w,row,slot)||
       (row.flags&(coop181::Aim|coop181::HeldCharge))||field<unsigned>(actor,0x1f0)>=18||
       !root_motion_subject(actor,false)||native_recovery103(actor)||wall_subject97(actor)||
       field<uintptr_t>(actor,0x688)||charge_native_task146(actor)||native_routing(u)||
       !proximity_capable147(u,w.battle))return;
    Wall97 wall{};
    if(!nearest(actor,row.yaw,wall)||wall_entry192::admission(actor,wall)==wall_entry192::Admission::Reject)return;
    p.phase=wall.phase;p.config=field<uintptr_t>(actor,0x20c);
    p.formation=field<uintptr_t>(actor,0x3b4);
    if(!squad_registered130(p.formation,u,w.battle)||squad_matches130(p.formation,actor)!=1)return;
    const bool already_separate=field<unsigned>(p.formation,8)==2;
    if(already_separate){
        // The player can start an approach while away from the formation.
        // Take the exact one-member group with its original return slot.
        if(!network_members181::cede(w,row,slot,p))return;
    }else{
        if(field<unsigned>(p.formation,8)!=3)return;
        using Factory=uintptr_t(__thiscall*)(void*,unsigned,uintptr_t,unsigned,unsigned);
        p.independent=reinterpret_cast<Factory>(base+0x1668e0)(reinterpret_cast<void*>(u+0xb64),2,u,0,0);
        if(!squad_registered130(p.independent,u,w.battle))return;
    }
    r.phase=Phase::Returning;put(slot,r);
    if(!already_separate)original_member_transfer130(reinterpret_cast<void*>(p.independent),actor,0);
    if(!independent(r)){finish(r);return;}
    auto& path=r.path;
    path.actor=actor;path.pipe=wall.pipe;path.phase=wall.phase;path.pipe_id=wall.id;
    path.generation=p.generation;path.serial=p.actor_id;
    wall_entry192::start_clock(path,w.common,row.yaw);
    // Observe the existing goal solely to relinquish if an external
    // order replaces it. No personal path is installed or cancelled.
    std::memcpy(path.goal,reinterpret_cast<void*>(actor+0x420),sizeof path.goal);
    r.phase=Phase::Approach;put(slot,r);
    check_route(r,w,row,slot);
}
static bool step(const World& w,const Actor& row,unsigned slot){
    auto route=get(slot);
    const bool fresh=row.climb_serial&&w.tick-row.climb_tick<=12&&
        (!route.same(w,row)||route.serial!=row.climb_serial);
    if(route.phase==Phase::Idle){
        if(!fresh)return false;
        start(route,w,row,slot);
    }else{
        if(fresh)route.serial=row.climb_serial;
        const auto actor=row.person;
        if(route.phase==Phase::Returning||!route.same(w,row)||!owned(w,row,slot)||
           !independent(route)||field<uintptr_t>(actor,0x688))finish(route);
        else if(wall_subject97(actor)||native_airborne_subject99(actor)){
            route.phase=Phase::Attached;route.path.started=false;
        }else if(fresh||route.phase==Phase::Attached)finish(route);
        else check_route(route,w,row,slot);
    }
    put(slot,route);
    return route.phase!=Phase::Idle;
}
static bool retire(const World&,const Actor&,unsigned slot){
    auto route=get(slot);finish(route);put(slot,route);
    return true;
}
static void update(uintptr_t u){
    __try{
        World w{};
        const auto battle=field<uintptr_t>(u,0x14);
        if(!battle)return;
        const bool active=native_battle_has_network(battle)&&network181::world(&w)&&w.battle==battle;
        if(!active&&!busy)return;
        const auto common=field<uintptr_t>(battle,8);
        const auto phase=common?field<uintptr_t>(common,0xb4):0;
        if(!phase)return;
        for(unsigned slot=0;slot<coop181::seats;++slot){
            const auto& row=w.players[slot];
            if(!(unsigned(busy)>>slot&1)&&(!active||row.formation!=u||!row.climb_serial))continue;
            auto route=get(slot);
            if(route.phase!=Phase::Idle){
                const auto& p=route.member;
                if(p.environment!=battle||p.phase!=phase){put(slot,{});continue;}
                if(p.unit!=u)continue;
                if(field<unsigned>(u,4)!=p.unit_id){put(slot,{});continue;}
                if(!active||!route.same(w,row)){
                    network_motion181::run(w,row,slot,retire);continue;
                }
            }else if(!row.climb_serial||w.tick-row.climb_tick>12||
                     (route.same(w,row)&&row.climb_serial==route.serial))continue;
            if(active&&u==row.formation)network_motion181::run(w,row,slot,step);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){InterlockedIncrement(&climb_rejected97);}
}
static void before_unit(uintptr_t u){
    if(in_unit||(!busy&&!native_battle_has_network(field<uintptr_t>(u,0x14))))return;
    in_unit=true;
    __try{update(u);}
    __finally{in_unit=false;}
}
} // namespace network_approach181
