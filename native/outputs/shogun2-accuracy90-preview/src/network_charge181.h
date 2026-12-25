#pragma once
// The only player-supplied intent is the held primary button + straight
// sprint. Use the physical actor's current heading and the original engine's
// perception, eligibility, charge task, approach and contact on both peers.
namespace network_charge181 {
using coop181::Actor;
using coop181::World;
struct Target {
    uintptr_t body{},formation{};
    unsigned serial{},formation_id{};
    float dx{},dz{},distance{};
};

// Evidence for a task issued here, never a local player's current camera.
// Preserve a confirmed engine queue entry for the same two simulation ticks
// as charge_observe147. An unrelated native order cannot claim this window.
struct Claim {
    uintptr_t battle{},body{};
    unsigned cohort{},lease{},unit{},person{},mount{},created{};
    Target target{};
    bool mounted{},queued{};
    unsigned queued_tick{};
};
static Claim issued[coop181::seats];
static SRWLOCK guard=SRWLOCK_INIT;
static Claim get(unsigned slot){
    AcquireSRWLockShared(&guard);
    const auto value=issued[slot];
    ReleaseSRWLockShared(&guard);
    return value;
}
static void set(unsigned slot,const Claim& value){
    AcquireSRWLockExclusive(&guard);
    issued[slot]=value;
    ReleaseSRWLockExclusive(&guard);
}
static bool matches(const Claim& c,const World& w,const Actor& row){
    return c.battle==w.battle&&c.body==row.locomotion&&c.cohort==w.cohort&&c.created<=w.tick&&
        c.unit==row.lease.unit&&c.person==row.lease.actor&&c.mount==row.lease.mount&&
        c.mounted==row.lease.mounted()&&c.lease==row.lease.generation;
}
static bool pending(const World& w,const Actor& row,unsigned slot){
    const auto c=get(slot);
    return c.queued&&matches(c,w,row)&&unsigned(field<unsigned>(w.common,0x50)-c.queued_tick)<=2;
}
static bool executing(const Claim& c,uintptr_t actor){
    return native_mounted_jump140(actor)||(charge_native_task146(actor)&&
        field<uintptr_t>(actor,0x26c)==c.target.body&&field<uintptr_t>(actor,0x270)==c.target.formation);
}

// An ordinary formation may schedule every soldier in succession. Preserve
// its order for all but the current, independently controlled physical actor.
static bool manual(uintptr_t actor){
    if(!network181::owns_motion(actor))return false;
    World w{};
    if(!network181::world(&w))return false;
    __try{
        for(unsigned slot=0;slot<coop181::seats;++slot){
            const auto& row=w.players[slot];
            if(row.locomotion==actor)return network_motion181::live(w,row,slot);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return false;
}

static bool admitted(const World& w,const Actor& row,unsigned slot,uintptr_t squad){
    const auto actor=row.locomotion,person=row.person;
    if(!(row.flags&coop181::HeldCharge)||(row.flags&(coop181::Aim|coop181::AimWalk|coop181::Crouch))||
       !charge_forward_sprint199(row.controls)||(row.controls&WALK_OVERRIDE)||
       !network_motion181::live(w,row,slot)||pending(w,row,slot)||
       coop_native_route::actor_from_id(w.common,row.lease.actor)!=person||
       !root_motion_subject(actor,false)||native_mounted_jump140(actor)||
       native_recovery103(actor)||native_recovery103(person)||native_airborne_subject99(person)||
       wall_subject97(person)||native_routing(row.formation)||
       field<uintptr_t>(actor,0x688)||field<uintptr_t>(person,0x688)||
       field<unsigned>(actor,0x1f0)>7||charge_native_task146(actor)||charge_native_task146(person)||
       field<uintptr_t>(actor,0x3b4)!=squad||!squad_registered130(squad,row.formation,w.battle)||
       squad_matches130(squad,actor)!=1)return false;
    const auto reload=field<float>(person,0x390);
    if(!std::isfinite(reload)||reload>0||
       (unit_projectile152(row.formation)&&!field<unsigned char>(row.formation,0xead)))return false;
    const float minimum=field<float>(base,0x1a4cfe0+0x5c);
    const float vx=field<float>(actor,0x8c),vz=field<float>(actor,0x94);
    return network_motion181::sane(minimum)&&std::isfinite(vx)&&std::isfinite(vz)&&
           std::isfinite(vx*vx+vz*vz)&&vx*vx+vz*vz>=minimum*minimum;
}

// The native query may return a horse, a rider, or both. Resolve the live
// physical target and prove the reciprocal rider, enemy side and unit roster.
// Neither the selected actor nor any remembered local camera pointer is read.
static bool identify(const World& w,const Actor& row,uintptr_t candidate,Target& out){
    if(!candidate||candidate==row.locomotion||candidate==row.person)return false;
    auto person=candidate;
    if(field<uintptr_t>(candidate,0)==base+0x15e8524){
        const auto riders=field<uintptr_t>(candidate,0x6d0);
        if(!riders||field<unsigned>(candidate,0x6cc)!=1)return false;
        person=field<uintptr_t>(riders,0);
        if(!person||field<uintptr_t>(person,0x210)!=candidate)return false;
    }
    if(!actor152::human(base,field<uintptr_t>(person,0))||
       field<uintptr_t>(person,0x28)!=w.battle||field<unsigned char>(person,0xf0)!=1)return false;
    const auto mount=field<uintptr_t>(person,0x210),formation=field<uintptr_t>(person,0x214);
    if(!formation||formation==row.formation||field<uintptr_t>(formation,0x14)!=w.battle)return false;
    if(mount){
        const auto riders=field<uintptr_t>(mount,0x6d0);
        if(field<uintptr_t>(mount,0)!=base+0x15e8524||field<unsigned>(mount,0x6cc)!=1||
           !riders||field<uintptr_t>(riders,0)!=person||field<uintptr_t>(mount,0x28)!=w.battle||
           field<uintptr_t>(mount,0x214)!=formation||field<unsigned char>(mount,0xf0)!=1)return false;
    }
    const auto body=mount?mount:person;
    const auto source=field<uintptr_t>(row.person,0x44),other=field<uintptr_t>(body,0x44);
    const auto serial=field<unsigned>(person,0x1c8),id=field<unsigned>(formation,4);
    if(!source||!other||field<unsigned>(source,0x10)>31||field<unsigned>(other,0x10)>31||
       field<unsigned>(source,0x10)==field<unsigned>(other,0x10)||!id||id==row.lease.unit||
       !field<uintptr_t>(body,0x20c)||coop_native_route::actor_from_id(w.common,serial)!=person)return false;
    const auto dx=field<float>(body,0x48)-field<float>(row.locomotion,0x48);
    const auto dz=field<float>(body,0x50)-field<float>(row.locomotion,0x50);
    const float d=std::hypot(dx,dz);
    if(!std::isfinite(d))return false;
    out={body,formation,serial,id,dx,dz,d};
    return true;
}
static bool rostered(const World& w,const Target& t,unsigned& budget){
    const unsigned offset=field<unsigned>(t.formation,0x384)?0x384:0x2bc;
    const auto n=field<unsigned>(t.formation,offset),list=field<uintptr_t>(t.formation,offset+4);
    const auto owner=coop_native_route::actor_from_id(w.common,t.serial);
    if(!owner||!list||!n||n>2000||n>(UINTPTR_MAX-list)/4)return false;
    for(unsigned i=0;i<n&&budget;++i){
        --budget;
        if(field<uintptr_t>(list,i*4)==owner)return true;
    }
    return false;
}
static bool publish_gait(const World&,const Actor& row,unsigned){
    const auto actor=row.locomotion;
    // Same native transition as charge_contact148. A mounted jump or active
    // authored animation never receives a forced pose.
    if(!row.lease.mounted()&&field<unsigned>(actor,0x244)==2&&
       field<unsigned>(actor,0x1f0)<=7&&!field<uintptr_t>(actor,0x18)&&
       !field<uintptr_t>(actor,0x688)&&!field<uintptr_t>(actor,0x474)&&
       !field<unsigned char>(actor,0x488)&&!field<unsigned char>(actor,0x489))
        reinterpret_cast<UnitTick130>(base+0x3dd9d0)(reinterpret_cast<void*>(actor));
    return field<unsigned>(actor,0x1d0)==16;
}
// Only the original stock contact writer can commit a queue entry. Incoming
// attacks always pass through. Restrict outgoing contacts only when the task
// still belongs to a charge issued on this exact seat and actor generation.
static bool contact(void* context,uintptr_t one,uintptr_t two){
    if(!network181::has_players)return false;
    World w{};
    if(!network181::world(&w))return false;
    const auto manager=uintptr_t(context);
    unsigned interested{},before{};
    __try{
        if(!manager||manager!=field<uintptr_t>(w.common,0xcc))return false;
        for(unsigned seat=0;seat<coop181::seats;++seat){
            const auto& row=w.players[seat];
            const auto actor=row.locomotion;
            if(!actor||(actor!=one&&actor!=two))continue;
            const auto c=get(seat);
            if(!matches(c,w,row)||!network_motion181::live(w,row,seat)||!executing(c,actor))continue;
            const bool jump=native_mounted_jump140(actor);
            if(one==actor){
                if(two!=c.target.body)return true;
                Target t{};
                unsigned budget=2000;
                if(!identify(w,row,two,t)||t.serial!=c.target.serial||t.formation_id!=c.target.formation_id||
                   t.formation!=c.target.formation||!rostered(w,t,budget))return true;
                if(!jump&&field<unsigned>(actor,0x1d0)!=16&&
                   !network_motion181::run(w,row,seat,&publish_gait))return true;
            }
            interested|=1u<<seat;
        }
        if(!interested)return false;
        before=field<unsigned>(manager,0x14);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    original_charge_contact148(context,one,two);
    __try{
        const auto n=field<unsigned>(manager,0x14),list=field<uintptr_t>(manager,0x18);
        if(!n||n!=before+1||n>65536||n>field<unsigned>(manager,0x10)||!list)return true;
        const auto entry=field<uintptr_t>(list,before*4);
        if(!entry||field<uintptr_t>(entry,0)!=one||field<uintptr_t>(entry,4)!=two)return true;
        const auto at=field<unsigned>(w.common,0x50);
        AcquireSRWLockExclusive(&guard);
        for(unsigned seat=0;seat<coop181::seats;++seat)if(interested&(1u<<seat)){
            auto& c=issued[seat];
            if(!matches(c,w,w.players[seat]))continue;
            c.queued=true;c.queued_tick=at;
        }
        ReleaseSRWLockExclusive(&guard);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return true;
}

static bool precedes(const Target& left,const Target& right){
    return left.distance<right.distance||(left.distance==right.distance&&left.serial<right.serial);
}
static bool eligible(uintptr_t manager,uintptr_t actor,const Target& t){
    return reinterpret_cast<ChargeEligible148>(base+0x3e53d0)(reinterpret_cast<void*>(manager),actor,t.body);
}

enum class Query { None,Found,Blocked };
static Query forward(const World& w,const Actor& row,uintptr_t manager,float minimum,Target& choice){
    const auto range=field<float>(base,0x1a4db40+0x5c);
    if(!network_motion181::sane(range)||minimum>=range)return Query::Blocked;
    ChargeList148 list{};
    __try{
        reinterpret_cast<ChargeQuery148>(base+0x3d1fa0)(
            reinterpret_cast<void*>(row.locomotion),&list,range,0x71c,1);
        if(!list.count)return Query::None;
        if(!list.data||list.count>list.capacity||list.count>4096||list.count>(UINTPTR_MAX-list.data)/4)
            return Query::Blocked;
        // The game's cone is ordered by bearing. Match the ordinary nearest
        // reduction and use a replicated actor ID for equal distances.
        Target nearest[32]{};
        unsigned size{};
        for(unsigned i=0;i<list.count;++i){
            Target t{};
            if(!identify(w,row,field<uintptr_t>(list.data,i*4),t)||t.distance>range)continue;
            unsigned at=0;
            while(at<size&&precedes(nearest[at],t))++at;
            if(at==32||(at<size&&nearest[at].serial==t.serial))continue;
            for(unsigned j=std::min(size,31u);j>at;--j)nearest[j]=nearest[j-1];
            nearest[at]=t;
            if(size<32)++size;
        }
        unsigned budget=2000;
        for(unsigned i=0;i<size;++i){
            const auto& t=nearest[i];
            if(!rostered(w,t,budget)){if(!budget)return Query::Blocked;continue;}
            // Never jump over an opponent already at ordinary melee distance.
            if(t.distance<=minimum)return Query::Blocked;
            if(eligible(manager,row.locomotion,t)){choice=t;return Query::Found;}
        }
        return Query::None;
    }__finally{
        if(list.data)reinterpret_cast<void(__cdecl*)(void*)>(base+0xf04d0)(reinterpret_cast<void*>(list.data));
    }
}

// As in charge_formation_target149, the only way to start beyond the personal
// perception range is a current engine assignment on another squad member.
// Borrow only the opposing formation. Never copy or edit a peer's task.
static uintptr_t assigned(const World& w,const Actor& row){
    const auto squad=field<uintptr_t>(row.formation,0xb9c);
    if(!squad_registered130(squad,row.formation,w.battle))return 0;
    const auto members=field<uintptr_t>(squad,0x1c),count=field<unsigned>(squad,0x18);
    if(!members||!count||count>1000||count>(UINTPTR_MAX-members)/4)return 0;
    for(unsigned i=0;i<count;++i){
        const auto peer=field<uintptr_t>(members,i*4);
        if(!peer||peer==row.locomotion||peer==row.person||field<uintptr_t>(peer,0x3b4)!=squad||
           field<uintptr_t>(peer,0x214)!=row.formation||field<uintptr_t>(peer,0x28)!=w.battle||
           field<unsigned char>(peer,0xf0)!=1)continue;
        const auto table=field<uintptr_t>(peer,0);
        if(!actor152::human(base,table)&&table!=base+0x15e8524)continue;
        const auto task=peer+0x2f8;
        if(field<unsigned char>(peer,0x384)==1&&field<uintptr_t>(task,0)==base+0x15dd5cc&&
           field<uintptr_t>(task,8)==peer+0x2f0&&field<uintptr_t>(peer,0x2f0)==peer&&
           field<uintptr_t>(task,0x18)==w.battle&&!field<unsigned char>(task,0x10)&&
           field<uintptr_t>(task,0x24))return field<uintptr_t>(task,0x24);
        if(charge_native_task146(peer)&&field<uintptr_t>(peer,0x270))return field<uintptr_t>(peer,0x270);
    }
    return 0;
}
static bool formation(const World& w,const Actor& row,uintptr_t manager,float minimum,Target& choice){
    const auto other=assigned(w,row),actor=row.locomotion;
    if(!other||other==row.formation||field<uintptr_t>(other,0x14)!=w.battle)return false;
    const unsigned off=field<unsigned>(other,0x384)?0x384:0x2bc;
    const auto count=field<unsigned>(other,off),list=field<uintptr_t>(other,off+4);
    if(!list||!count||count>2000||count>(UINTPTR_MAX-list)/4)return false;
    constexpr float turns=6.28318530718f/65536.f;
    const float angle=field<unsigned short>(actor,0x64)*turns;
    const float x=std::sin(angle),z=std::cos(angle),cutoff=std::cos(0x71c*turns);
    Target options[2000];
    unsigned size=0;
    for(unsigned i=0;i<count;++i){
        const auto rider=field<uintptr_t>(list,i*4);
        Target enemy{};
        if(!rider||!actor152::human(base,field<uintptr_t>(rider,0))||
           !identify(w,row,rider,enemy)||enemy.formation!=other||
           !(field<unsigned>(actor,0x34)&field<unsigned>(enemy.body,0x34)&2))continue;
        const float dy=field<float>(actor,0x4c)-field<float>(enemy.body,0x4c);
        if(!(std::abs(dy)<field<float>(dy>=0?enemy.body:actor,0x54))||
            enemy.dx*x+enemy.dz*z<enemy.distance*cutoff)continue;
        if(enemy.distance<=minimum)return false;
        options[size++]=enemy;
    }
    std::sort(options,options+size,precedes);
    for(unsigned i=0;i<size;++i)if(eligible(manager,actor,options[i])){choice=options[i];return true;}
    return false;
}

static bool step(const World& w,const Actor& row,unsigned slot){
    const auto actor=row.locomotion;
    if(!actor||field<uintptr_t>(row.formation,0x14)!=w.battle)return false;
    const auto previous=get(slot);
    if(previous.body&&(!matches(previous,w,row)||!network_motion181::live(w,row,slot)||
        (!executing(previous,actor)&&!pending(w,row,slot))))set(slot,{});
    if(!(row.flags&coop181::HeldCharge))return false;
    const auto squad=field<uintptr_t>(actor,0x3b4);
    if(!admitted(w,row,slot,squad))return false;
    const auto manager=field<uintptr_t>(w.common,0xcc);
    const auto minimum=field<float>(base,0x1a4d960+0x5c);
    if(!manager||!std::isfinite(minimum)||minimum<=0)return false;
    Target selected{},confirmed{};
    const auto result=forward(w,row,manager,minimum,selected);
    if(result==Query::Blocked||(result==Query::None&&!formation(w,row,manager,minimum,selected)))return false;
    unsigned budget=2000;
    if(!admitted(w,row,slot,squad)||!identify(w,row,selected.body,confirmed)||
       confirmed.serial!=selected.serial||confirmed.formation_id!=selected.formation_id||
       confirmed.formation!=selected.formation||confirmed.body!=selected.body||
       confirmed.distance<=minimum||!rostered(w,confirmed,budget))return false;
    const auto action=field<uintptr_t>(field<uintptr_t>(actor,0),0x154);
    if(action!=base+(row.lease.mounted()?0x459ea0:0x3d8dd0))return false;
    const ChargeIntent139 intent{confirmed.body,confirmed.formation,
        confirmed.dx/confirmed.distance,confirmed.dz/confirmed.distance,0,0,{}};
    reinterpret_cast<ChargeOrder139>(action)(reinterpret_cast<void*>(actor),&intent);
    if(!charge_native_task146(actor)||field<uintptr_t>(actor,0x26c)!=confirmed.body||
       field<uintptr_t>(actor,0x270)!=confirmed.formation)return false;
    set(slot,{w.battle,actor,w.cohort,row.lease.generation,row.lease.unit,row.lease.actor,
              row.lease.mount,w.tick,confirmed,row.lease.mounted()});
    return true;
}

static void before_unit(uintptr_t current){
    World w{};
    if(!current||!network181::world(&w))return;
    for(unsigned slot=0;slot<coop181::seats;++slot){
        const auto& row=w.players[slot];
        if(row.formation==current&&((row.flags&coop181::HeldCharge)||get(slot).body)){
            network_motion181::run(w,row,slot,&step);
            return;
        }
    }
}
} // namespace network_charge181
