#pragma once
// Mirror the regular 4 m join and 8 m leave rules at the native unit boundary.
// Records can outlive a lease while a charge, wall or combat animation owns
// the actor. All gameplay queries still require a current command and holder.
namespace network_members181 {
using coop181::World;
using coop181::Actor;
static volatile LONG formations[coop181::seats],scene;
static volatile LONG pending[256];
static SRWLOCK records_lock=SRWLOCK_INIT;
static __declspec(thread) bool in_sync;
struct Record {
    Proximity147 member{};
    unsigned slot{},cohort{};
    uintptr_t person{};
    unsigned serial{};
    bool matches(const World& w,const Actor& a,unsigned i)const{
        return member.actor && member.actor==a.locomotion && slot==i && cohort==w.cohort &&
            person==a.person && serial==a.lease.actor && member.environment==w.battle &&
            member.unit==a.formation && member.unit_id==a.lease.unit &&
            member.generation==a.lease.generation &&
            member.actor_id==(a.lease.mounted()?a.lease.mount:a.lease.actor);
    }
};
static Record records[128];
static void announce(const World& w){
    bool any=false;
    for(unsigned i=0;i<coop181::seats;++i){
        const auto u=w.players[i].formation;
        InterlockedExchange(formations+i,LONG(u));
        any|=u!=0;
    }
    InterlockedExchange(&scene,any?LONG(w.battle):0);
    InterlockedExchange(&active,any?1:0);
}
static bool possible(uintptr_t subject_unit){
    if(!subject_unit||!active)return false;
    for(auto& value:formations)if(uintptr_t(value)==subject_unit)return true;
    return false;
}
static bool observes(uintptr_t battle){return battle && active && uintptr_t(scene)==battle;}
static bool exact(const Proximity147& p){
    return p.independent && !p.joined && proximity_identity147(p,p.unit) &&
        squad_registered130(p.independent,p.unit,p.environment) &&
        field<unsigned>(p.independent,8)==2 && field<unsigned>(p.independent,0x18)==1 &&
        field<uintptr_t>(p.actor,0x3b4)==p.independent && squad_matches130(p.independent,p.actor)==1;
}
static void clear(Record& r){
    if(r.member.unit)InterlockedDecrement(pending+detached_bucket130(r.member.unit));
    r={};
}
static uintptr_t lookup(uintptr_t subject_unit,uintptr_t& actor,uintptr_t& battle,uintptr_t* rider){
    if(!possible(subject_unit))return 0;
    __try{
        World w{};
        if(!network181::world(&w))return 0;
        for(unsigned i=0;i<coop181::seats;++i){
            const auto& a=w.players[i];
            if(a.formation!=subject_unit || !a.person || !a.locomotion)continue;
            const auto body=a.locomotion;
            if(network_approach181::claimed(body)){
                if(!network_approach181::personal(body))return 0;
                const auto route=network_approach181::get(i);
                if(!route.same(w,a) || !network_approach181::independent(route) ||
                   field<unsigned>(route.member.independent,0x18)!=1)return 0;
                actor=body;battle=w.battle;if(rider)*rider=a.person;
                return route.member.independent;
            }
            if(!pending[detached_bucket130(subject_unit)] || !network_pose181::current(w,a,i))return 0;
            Record copy{};
            if(!in_sync)AcquireSRWLockShared(&records_lock);
            for(const auto& r:records)if(r.matches(w,a,i)){copy=r;break;}
            if(!in_sync)ReleaseSRWLockShared(&records_lock);
            if(!copy.member.actor || copy.member.phase!=field<uintptr_t>(w.common,0xb4) ||
               !exact(copy.member))return 0;
            actor=body;battle=w.battle;if(rider)*rider=a.person;
            return copy.member.independent;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return 0;
}
static bool cede(const World& w,const Actor& a,unsigned i,Proximity147& p){
    if(in_sync || !possible(a.formation) || !network_pose181::current(w,a,i))return false;
    bool taken=false;
    AcquireSRWLockExclusive(&records_lock);
    __try{
        for(auto& r:records)if(r.matches(w,a,i) && r.member.phase==p.phase &&
            r.member.independent==p.formation && exact(r.member) &&
            squad_registered130(r.member.formation,a.formation,w.battle)){
            p=r.member;clear(r);taken=true;break;
        }
    }__finally{ReleaseSRWLockExclusive(&records_lock);}
    return taken;
}
static bool settled(const Proximity147& p){
    const auto a=p.actor;
    return !field<uintptr_t>(a,0x688) && !field<uintptr_t>(a,0x18) &&
        !charge_native_task146(a) && !native_mounted_jump140(a) && !native_recovery103(a) &&
        !native_airborne_subject99(a) && !wall_subject97(a) && !native_routing(p.unit);
}
static void release(Record& r){
    auto& p=r.member;
    if(!proximity_identity147(p,p.unit)){
        // Never transfer a new occupant through a recycled pointer.
        if(!p.independent || !squad_registered130(p.independent,p.unit,p.environment) ||
           field<unsigned>(p.independent,8)!=2 || field<unsigned>(p.independent,0x18) ||
           proximity_retire147(p))clear(r);
        return;
    }
    p.wall_assigned|=protected_formation159(p.unit,p.actor);
    if(!settled(p))return;
    if(unit_member130(p.unit,r.person) && field<unsigned>(r.person,0x1c8)==r.serial &&
       network_mount_transition181(r.person,p.unit,p.environment))return;
    if(p.independent && !exact(p)){
        if(!squad_registered130(p.independent,p.unit,p.environment) ||
           field<unsigned>(p.independent,8)!=2 || field<unsigned>(p.independent,0x18) ||
           proximity_retire147(p))clear(r);
        return;
    }
    if(!p.independent && field<uintptr_t>(p.actor,0x3b4)!=p.formation){
        // A new native assignment or another controller supersedes this one.
        clear(r);return;
    }
    if(return_proximity181(p,false))clear(r);
}
static __declspec(thread) uintptr_t unit_boundary;
static bool advance(const World& w,const Actor& a,unsigned slot){
    const auto current=unit_boundary,battle=field<uintptr_t>(current,0x14);
    const auto common=battle?field<uintptr_t>(battle,8):0;
    const auto phase=common?field<uintptr_t>(common,0xb4):0;
    const auto stage=phase?field<unsigned>(phase,0x14):0;
    const bool live=stage>=5 && stage<=8;
    const bool owns=live && a.formation==current && battle==w.battle && common==w.common &&
        native_battle_has_network(battle) && network_pose181::current(w,a,slot);
    Record* prior=nullptr;
    Record* empty=nullptr;
    for(auto& r:records){
        auto& p=r.member;
        if(p.actor){
            if(p.environment!=battle || p.phase!=phase || !live)clear(r);
            else if(p.unit==current){
                if(field<unsigned>(current,4)!=p.unit_id)clear(r);
                else if(owns && r.matches(w,a,slot))prior=&r;
                else release(r);
            }
        }
        if(!p.actor && !empty)empty=&r;
    }
    if(!owns || !original_member_transfer130 || !proximity_capable147(current,battle) ||
       !unit_member130(current,a.locomotion) || network_approach181::claimed(a.locomotion))return false;
    const auto actor=a.locomotion;
    if(!prior){
        const auto formation=field<uintptr_t>(actor,0x3b4);
        if(!empty || !squad_registered130(formation,current,battle) ||
           field<unsigned>(formation,8)!=3 || squad_matches130(formation,actor)!=1)return false;
        for(const auto& r:records)if(r.member.actor==actor)return false;
        auto& p=empty->member;
        p={battle,phase,current,actor,field<uintptr_t>(actor,0x20c),formation,0,
           a.lease.unit,field<unsigned>(actor,0x1c8),a.lease.generation,0,true};
        empty->slot=slot;empty->cohort=w.cohort;empty->person=a.person;empty->serial=a.lease.actor;
        InterlockedIncrement(pending+detached_bucket130(current));
        prior=empty;
        p.wall_assigned=protected_formation159(current,actor)||has_surface_members159(p);
    }
    auto& p=prior->member;
    if(!proximity_identity147(p,current))return false;
    const bool wall=protected_formation159(current,actor);
    p.wall_assigned|=wall;
    if(!settled(p) || native_airborne_subject99(a.person) || wall_subject97(a.person) ||
       network_charge181::pending(w,a,slot))return false;
    reconcile_proximity181(p);
    // Use Shogun's simulation tick for the ordinary 100 ms interval. Two
    // clients with different frame rates must transfer on the same tick.
    const double step=field<float>(base,0x15b2448);
    if(!std::isfinite(step)||step<.001||step>.2)return false;
    const uint64_t when=uint64_t(field<unsigned>(common,0x50))+1;
    if(p.checked && when>=p.checked && when-p.checked<uint64_t(std::ceil(.1/step)))return false;
    p.checked=when;
    const auto current_group=field<uintptr_t>(actor,0x3b4);
    if(current_group!=p.independent && (!squad_registered130(current_group,current,battle) ||
       field<unsigned>(current_group,8)!=3 || squad_matches130(current_group,actor)!=1))return false;
    if(p.independent && !exact(p))return false;
    update_proximity181(p,wall,false);
    return true;
}
static void sync(uintptr_t u){
    if(!u || in_sync || (!possible(u) && !pending[detached_bucket130(u)]))return;
    World w{};
    const bool online=network181::world(&w);
    unsigned slot=0;
    if(online)for(unsigned i=0;i<coop181::seats;++i)if(w.players[i].formation==u){slot=i;break;}
    in_sync=true;unit_boundary=u;
    AcquireSRWLockExclusive(&records_lock);
    __try{network_motion181::run(w,w.players[slot],slot,&advance);}
    __finally{ReleaseSRWLockExclusive(&records_lock);unit_boundary=0;in_sync=false;}
}
} // namespace network_members181
