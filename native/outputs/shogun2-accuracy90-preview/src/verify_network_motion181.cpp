// Offline paired movement. The original native intent setter (3936f0) and
// integrator (367600) run on both independent actors. Geometry, broadphase,
// controller initialization and the pace-only gait sample are providers.
// The gait cases also run the original 366a10 and native pose selectors.
#ifndef PHASE_SHARED_FIXTURE191
#define main unused_motion_commands181
#include "verify_native_commands100.cpp"
#undef main
#endif
#include "network_motion181.h"
#include "network_play_fixture181.h"
#include "phase_fixture191.h"
#include "phase_full_step191.h"
#include <limits>
extern "C" unsigned long _tls_index;

namespace motion_test181 {
using namespace network_fixture181;
static unsigned steps{},yielded{},idle_stops{},broadphase{},detoured{};
static float slope{};
static float fatigue[8]{};

static float __fastcall body_scale(void*,void*){return 1.f;}
static uintptr_t __fastcall fatigue_row(void*,void*){return uintptr_t(fatigue);}
static float terrain_y191(float z){
#ifdef PHASE_SHARED_FIXTURE191
    // Long course with consecutive inclines. Join the next segment at the
    // prior endpoint so a new gradient cannot introduce a vertical step.
    extern float origin_z191,origin_y191;
    return origin_y191+slope*(z-origin_z191);
#else
    return slope*z;
#endif
}
static float __fastcall height(void*,void*,const float* xz){return terrain_y191(xz[1]);}
static float __fastcall probe(void*,void*,const float* xz,void*){return terrain_y191(xz[1]);}
static void __fastcall idle_stop(void* object,void*){field<uintptr_t>(uintptr_t(object),0x474)=0;++idle_stops;}
static void __fastcall empty(void*,void*){}
static void __fastcall no_contacts(void*,void*,void*,void*,unsigned){++broadphase;}
static bool __fastcall no_collision(void*,void*,void*,void*){return false;}
static void __fastcall ground_only(void*,void*,void*){}
static bool __fastcall foot(void*,void*){return true;}
static void __fastcall count_and_integrate(void* actor,void*){
    ++detoured;
    reinterpret_cast<Motion>(base+0x367600)(actor);
}

static void fixtures(P& fixture,bool replace_stop=true){
    DWORD old{},ignored{};
    require(VirtualProtect(fixture.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Private movement providers");
    fixture.jump(0x14f2b0,reinterpret_cast<void*>(&identity));
    fixture.jump(0x3d1b90,reinterpret_cast<void*>(&fatigue_row));
    fixture.jump(0x1804a0,reinterpret_cast<void*>(&foot));
    fixture.jump(0x17c0a0,reinterpret_cast<void*>(&probe));
    fixture.jump(0x3d4d00,reinterpret_cast<void*>(&height));
    if(replace_stop)fixture.jump(0x3dd9b0,reinterpret_cast<void*>(&idle_stop));
    // No world spatial index is constructed. The original integrator still
    // combines intent, impulse, heading and timestep and consumes the intent.
    for(const auto rva:{0x39f720u,0x39f3b0u,0x365dd0u,0x365a50u})
        fixture.jump(rva,reinterpret_cast<void*>(&empty));
    fixture.jump(0x384570,reinterpret_cast<void*>(&no_contacts));
    fixture.jump(0x39a9a0,reinterpret_cast<void*>(&no_collision));
    fixture.jump(0x3afb50,reinterpret_cast<void*>(&ground_only));
    require(VirtualProtect(fixture.image,0x1580000,old,&ignored)!=0,"Restore fixture code protection");
    FlushInstructionCache(GetCurrentProcess(),fixture.image,0x1580000);
    // The mapped image has no CRT startup. Its four collision scratch lists
    // remain empty and its native static guards must see the fixture's TLS.
    field<unsigned long>(base,0x1cb06d0)=_tls_index;
    for(unsigned i=0;i<4;++i)field<int>(base,0x1a1ff54+i*16)=INT_MIN;
    field<float>(base,0x15b2448)=dt;
    field<float>(base,0x15b2454)=1.f/dt;
    field<float>(base,0x15de874)=-dt;
    for(const auto rva:{0x15dfec8u,0x15e8524u})field<uintptr_t>(base+rva,0x88)=uintptr_t(&body_scale);
    fatigue[4]=1;
    run_allowed102=true;
    possession_lease.release();
    original=reinterpret_cast<Motion>(&count_and_integrate);
}

struct Sample {
    float x{},y{},z{},vx{},vz{},dx{},dz{},length{};
    unsigned heading{},turn{};
};

struct Context:PoseContext {
    using PoseContext::PoseContext;

    Sample integrate(unsigned controls,unsigned flags,float yaw,bool camera){
        pose(controls,flags,yaw);
        return integrate_current191(camera);
    }
    Sample integrate_current191(bool camera){
        // Contradictory local input, camera and rounding modes must produce
        // identical simulation intent. Neither peer needs a camera lease.
        state->mode=camera?POSSESSED:IDLE;
        state->input=camera?LEFT|BACKWARD:RIGHT|RUN;
        state->yaw=camera?-1.75f:2.5f;
        possessed=camera?P::ptr(person):0;
        InterlockedExchange(&network_actor_lease,camera?1:0);
        const auto actor=body();
        const auto start_x=field<float>(actor,0x48),start_z=field<float>(actor,0x50);
        const auto start_heading=field<unsigned short>(actor,0x64);
        const auto previous_rounding=fegetround();
        const auto local_rounding=camera?FE_DOWNWARD:FE_UPWARD;
        require(!fesetround(local_rounding),"Fixture floating point mode");
        const auto mxcsr=_mm_getcsr();
        const auto sent=network_motion181::prepare(actor);
        const bool restored=fegetround()==local_rounding&&_mm_getcsr()==mxcsr;
        fesetround(previous_rounding);
        require(restored,"Movement leaked caller floating-point state at "+std::to_string(steps));
        require(sent,"Controlled movement unexpectedly yielded at "+std::to_string(steps));
        require(field<float>(actor,0x48)==start_x&&field<float>(actor,0x50)==start_z&&
                field<unsigned short>(actor,0x64)==start_heading&&field<unsigned char>(actor,0x198)==1,
                "Movement bypassed the original intent setter");
        Sample result{};
        result.dx=field<float>(actor,0xd8);result.dz=field<float>(actor,0xe0);
        result.turn=field<unsigned short>(actor,0xe4);
        result.length=field<float>(actor,0x150);
        const auto seconds=network_motion181::step_seconds190();
        const auto pushed_x=result.dx+field<float>(actor,0x70)*seconds;
        const auto pushed_z=result.dz+field<float>(actor,0x74)*seconds;
        reinterpret_cast<Motion>(base+0x367600)(reinterpret_cast<void*>(actor));
        result.x=field<float>(actor,0x48);result.y=field<float>(actor,0x4c);result.z=field<float>(actor,0x50);
        result.vx=field<float>(actor,0x8c);result.vz=field<float>(actor,0x94);
        result.heading=field<unsigned short>(actor,0x64);
        require(result.x==start_x+pushed_x&&result.z==start_z+pushed_z&&
                result.heading==static_cast<unsigned short>(start_heading+result.turn)&&
                field<float>(actor,0xd8)==0&&field<float>(actor,0xe0)==0&&field<unsigned short>(actor,0xe4)==0&&
                field<float>(actor,0x70)==0&&field<float>(actor,0x74)==0,
                "The stock integrator did not apply and consume the exact movement");
        field<float>(actor,0x1ac)=std::hypot(result.vx,result.vz);
        ++steps;
        return result;
    }
    void reject(uintptr_t actor){
        Bytes before(0x800);
        std::memcpy(before.data(),reinterpret_cast<const void*>(actor),before.size());
        require(!network_motion181::prepare(actor)&&
                !std::memcmp(before.data(),reinterpret_cast<const void*>(actor),before.size()),
                "An unavailable actor or stock animation was overridden");
        ++yielded;
    }
    void control_cases(){
        pose(FORWARD,0,0);
        const auto actor=body();
        reject(P::ptr(mounted?person:horse));
        field<unsigned char>(actor,0xf0)=0;reject(actor);field<unsigned char>(actor,0xf0)=1;
        field<unsigned char>(actor,0xa2)=1;reject(actor);field<unsigned char>(actor,0xa2)=0;
        field<uintptr_t>(actor,0x18)=P::ptr(held);reject(actor);field<uintptr_t>(actor,0x18)=0;
        field<unsigned>(actor,0x1f0)=12;reject(actor);field<unsigned>(actor,0x1f0)=0;
        field<unsigned>(actor,0x1c8)^=7;reject(actor);field<unsigned>(actor,0x1c8)^=7;
        field<unsigned>(owner(),0x9c)=0;reject(actor);field<unsigned>(owner(),0x9c)=1;
        field<float>(base,0x15b2448)=0;reject(actor);field<float>(base,0x15b2448)=dt;
        field<float>(P::ptr(config),0x6c)=std::numeric_limits<float>::infinity();
        reject(actor);field<float>(P::ptr(config),0x6c)=2;
        field<unsigned char>(P::ptr(env),0x28254)=1;reject(actor);field<unsigned char>(P::ptr(env),0x28254)=0;
        Bytes pair(0xe0),enemy(0x800);
        field<uintptr_t>(P::ptr(pair),4)=P::ptr(env);
        field<unsigned char>(P::ptr(pair),0xc)=field<unsigned char>(P::ptr(pair),0xd1)=1;
        field<unsigned>(P::ptr(pair),0x38)=2;
        field<uintptr_t>(P::ptr(pair),0x30)=P::ptr(person);
        field<uintptr_t>(P::ptr(pair),0x34)=P::ptr(enemy);
        field<uintptr_t>(P::ptr(enemy),0x28)=P::ptr(env);
        field<uintptr_t>(P::ptr(enemy),0x688)=field<uintptr_t>(P::ptr(person),0x688)=P::ptr(pair);
        reject(actor);
        field<unsigned char>(P::ptr(pair),0xd1)=0;
        reject(actor);field<uintptr_t>(P::ptr(person),0x688)=0;
        if(mounted){
            passengers[0]=0;reject(actor);passengers[0]=P::ptr(person);
            field<unsigned>(actor,0x248)=16;
            field<unsigned char>(actor,0x2e8)=1;field<uintptr_t>(actor,0x250)=base+0x15e0cec;
            field<uintptr_t>(actor,0x254)=actor;reject(actor);
            field<unsigned char>(actor,0x2e8)=0;field<uintptr_t>(actor,0x250)=field<uintptr_t>(actor,0x254)=0;
        }else{
            field<unsigned>(actor,0x1f0)=72;field<unsigned>(actor,0x1d4)=1067;
            reject(actor);field<unsigned>(actor,0x1f0)=0;
            uintptr_t db[4]{},clips[2]{};
            unsigned idle[]{1,0,0};
            db[3]=uintptr_t(clips);clips[1]=uintptr_t(idle);
            field<uintptr_t>(actor,0x23c)=uintptr_t(db);field<uintptr_t>(actor,0x474)=uintptr_t(idle);
            field<unsigned>(actor,0x1d4)=1;
            const auto prior=idle_stops;
            require(network_motion181::prepare(actor)&&idle_stops==prior+1,"Verified standing idle was not released");
            field<uintptr_t>(actor,0x474)=uintptr_t(idle);
            pose(FORWARD,coop181::Aim,0);
            require(network_motion181::prepare(actor)&&idle_stops==prior+1,"Aim action pose was interrupted");
            field<uintptr_t>(actor,0x474)=field<uintptr_t>(actor,0x23c)=0;
        }
        network181::group.advance(tick+1,mask,profile_id+1);
        network181::clear_stale();network181::publish();
        require(!network181::has_players&&!network181::paired(P::ptr(env)),"Build change retained matched motion");
        reject(actor);
        select();
        network181::active.tick+=13;network181::publish();reject(actor);
        select();
        network181::receive(slot,message(Kind::Release));network181::publish();reject(actor);
    }
    void detour_case(bool local){
        pose(FORWARD,0,0);
        state->mode=local?POSSESSED:IDLE;
        state->input=BACKWARD;
        possessed=local?P::ptr(person):0;
        InterlockedExchange(&network_actor_lease,local?1:0);
        const auto before=detoured;
        detour(reinterpret_cast<void*>(body()),nullptr);
        require(detoured==before+1&&std::abs(field<float>(body(),0x50)-.1f)<.001f,
                "Production adapter skipped or duplicated the original integrator");
    }
};

// Give the original squad planner a valid main squad and a different lead
// member. A detached actor still belongs to this unit and keeps its bonuses.
struct MainSquad {
    Bytes squad=Bytes(0x2800),leader=Bytes(0x800),config=Bytes(0x180);
    uintptr_t squads[1]{P::ptr(squad)},members[2]{P::ptr(leader),0};
    Context& peer;
    explicit MainSquad(Context& side):peer(side){
        const auto u=P::ptr(peer.formation),s=squads[0],first=members[0],battle=P::ptr(peer.env);
        field<uintptr_t>(u,0xb9c)=s;
        field<unsigned>(u,0xb8c)=1;field<uintptr_t>(u,0xb90)=uintptr_t(squads);
        field<uintptr_t>(s,0)=base+0x15bb21c;field<uintptr_t>(s,4)=battle;
        field<unsigned>(s,8)=3;field<uintptr_t>(s,0x510)=u;field<uintptr_t>(s,0x1c)=uintptr_t(members);
        field<uintptr_t>(first,0)=field<uintptr_t>(peer.body(),0);
        field<uintptr_t>(first,0x28)=battle;field<uintptr_t>(first,0x214)=u;
        field<unsigned>(first,0x1c8)=89;field<unsigned char>(first,0xf0)=1;
        field<uintptr_t>(first,0x3b4)=s;field<uintptr_t>(first,0x20c)=P::ptr(config);
        field<float>(P::ptr(config),0x1c)=1;field<float>(P::ptr(config),0x20)=3;
        if(peer.mounted)field<uintptr_t>(P::ptr(peer.person),0x20c)=P::ptr(config);
        require(squad_registered130(s,u,battle),"The main squad was absent from the test unit");
    }
    void arrange(bool joined,float alignment,float spacing,float modifier,bool same_config){
        const auto u=P::ptr(peer.formation),s=squads[0];
        members[1]=joined?peer.body():0;field<unsigned>(s,0x18)=joined?2:1;
        field<uintptr_t>(peer.body(),0x3b4)=joined?s:0;
        field<uintptr_t>(members[0],0x20c)=same_config?P::ptr(peer.config):P::ptr(config);
        field<float>(u,0xbb0)=alignment;field<float>(s,0x2774)=spacing;
        field<float>(u,0x22c)=modifier;
    }
};

static Sample paired(Context& a,Context& b,unsigned controls,unsigned flags,float yaw){
    const auto left=a.integrate(controls,flags,yaw,true);
    const auto right=b.integrate(controls,flags,yaw,false);
    require(!std::memcmp(&left,&right,sizeof left),"Camera owner and RTS observer diverged");
    return left;
}

static void personal(bool riding,unsigned slot){
    Context a(riding,slot),b(riding,slot);
    const auto test=[&](unsigned controls,unsigned flags){
        return paired(a,b,controls,flags,0);
    };
    MainSquad own(a),remote(b);
    const auto check=[&](bool joined,float alignment,float spacing,float bonus,bool same_config,unsigned flags){
        for(auto* side:{&own,&remote})side->arrange(joined,alignment,spacing,bonus,same_config);
        for(unsigned i=0;i<8;++i)test(FORWARD,flags);
        const auto walking=2.f*bonus*field<float>(base,0x18d1c80+0x5c);
        const auto running=6.f*bonus*field<float>(base,0x18d1ce0+0x5c);
        require(std::abs(test(FORWARD,flags).vz-walking)<.001f,"Main squad replaced personal walk speed");
        for(unsigned i=0;i<5;++i)test(FORWARD|RUN,flags);
        require(std::abs(test(FORWARD|RUN,flags).vz-running)<.001f,"Main squad replaced personal sprint speed");
    };
    check(true,.625f,1,1,true,0);
    check(true,1,.5f,1,true,coop181::Follow);
    check(false,1,1,1,false,0);
    field<float>(base,0x18d1c80+0x5c)=.625f;field<float>(base,0x18d1ce0+0x5c)=.75f;
    check(false,1.25f,1.125f,1.5f,false,coop181::Follow);
    field<float>(base,0x18d1c80+0x5c)=field<float>(base,0x18d1ce0+0x5c)=1;
    check(true,.625f,.5f,1,false,0);
    // The two seats have different local camera, input and FP settings.
    // Only their corresponding simulated squads agree.
    for(unsigned gait:{0u,1u}){
        const float order=gait?6.24f:2.08f;
        for(auto* side:{&own,&remote}){
            side->arrange(false,1,1.04f,1,true);
            auto peer=side->members[0];
            field<unsigned>(peer,0x244)=gait;
            field<float>(peer,0x94)=field<float>(peer,0x110)=order;
        }
        for(int i=0;i<12;++i)test(FORWARD|(gait?RUN:0),coop181::Follow);
        require(std::abs(test(FORWARD|(gait?RUN:0),0).vz-order)<.002f,
                "Ordered pace differed between shared foot or horse motion and moving rank");
        for(auto* side:{&own,&remote})field<float>(side->members[0],0x94)=0;
    }
    if(riding){
        for(auto* side:{&a,&b})field<float>(side->body(),0x74)=-.75f;
        test(FORWARD|RUN,0);
        require(!network_motion181::exchange_contact185(slot).pressure.plan,"A mount stored infantry pressure");
    }
}

static void identity_checks(Context& c){
    using Step=network_motion181::ContactStep185;
    const auto& w=c.active;
    const auto& row=w.players[c.slot];
    const auto tick=field<unsigned>(w.common,0x50);
    const auto prior=network_motion181::exchange_contact185(c.slot);
    require(prior.pressure.plan>0&&prior.matches(w,row,tick,true)&&prior.matches(w,row,tick+1,true)&&
            !prior.matches(w,row,tick,false),"Contact step lost its exact gait or clock");
    const auto mismatch=[&](auto key){
        auto stale=prior;
        ++(stale.*key);
        require(!stale.matches(w,row,tick,true),"A different actor, world or lease inherited contact speed");
    };
    mismatch(&Step::battle);mismatch(&Step::common);mismatch(&Step::cohort);
    mismatch(&Step::formation);mismatch(&Step::unit_id);mismatch(&Step::body);
    mismatch(&Step::generation);mismatch(&Step::actor_id);
    require(!network_motion181::exchange_contact185(c.slot,prior).pressure.plan,"Reused a consumed contact step");
}

// Each peer runs its entire sequence in a separate native world. The real
// integrator applies the supplied +70/+74 contact velocity on every step.
static std::vector<Sample> contact(Context& c,bool camera){
    MainSquad squad(c);
    squad.arrange(true,.625f,.5f,1,false);
    const auto actor=c.body(),world=P::ptr(c.common);
    field<float>(actor,0x160)=10;
    std::vector<Sample> history;
    const auto move=[&](unsigned input,float push=0,unsigned flags=0){
        ++field<unsigned>(world,0x50);
        field<float>(actor,0x74)=push;
        history.push_back(c.integrate(input,flags,0,camera));
        return history.back();
    };
    for(unsigned i=0;i<4;++i)move(FORWARD);
    for(unsigned i=0;i<10;++i)move(FORWARD|RUN,-.75f,i<5?coop181::Follow:0);
    require(std::abs(history.back().dz-6*dt)<.001f&&std::abs(history.back().vz-5.25f)<.001f,
            "Repeated contact cancelled sprint acceleration or bypassed physical collision");
    identity_checks(c);
    require(std::abs(move(FORWARD).vz-4.25f)<.001f,"Walk release kept the previous sprint plan");
    for(unsigned i=0;i<6;++i)move(FORWARD|RUN,-.75f);
    ++field<unsigned>(world,0x50);
    require(std::abs(move(FORWARD|RUN).vz-5.75f)<.001f,"Missed simulation step retained contact velocity");
    move(FORWARD|RUN,-.75f);
    ++c.tick;
    require(std::abs(move(FORWARD|RUN).vz-5.75f)<.001f,"Missed command tick retained contact velocity");
    move(FORWARD|RUN,-.75f);
    field<unsigned char>(actor,0xa2)=1;c.reject(actor);field<unsigned char>(actor,0xa2)=0;
    require(std::abs(move(FORWARD|RUN).vz-5.75f)<.001f,"Native override retained contact velocity");
    move(FORWARD|RUN,-.75f);
    require(std::abs(move(FORWARD|RUN,0,coop181::AimWalk).vz-2.f)<.001f,"Contact interrupted aim walk");
    move(FORWARD|RUN,-.75f);
    field<float>(actor,0x94)=field<float>(actor,0x1ac)=0;
    require(std::abs(move(FORWARD|RUN).vz-.5f)<.001f,"Blocked motion inherited the uncompleted sprint");
    move(FORWARD);
    for(unsigned i=0;i<4;++i)move(FORWARD,-.75f,coop181::Follow);
    require(std::abs(history.back().vz-1.25f)<.001f,"Contact changed walk acceleration or removed the push");
    require(std::abs(move(RIGHT|RUN).vx-.5f)<.001f,"A lateral turn retained forward speed");
    return history;
}

static void compare(bool riding,unsigned slot){
    personal(riding,slot);
    if(!riding){
        Context one(false,slot),two(false,slot);
        const auto left=contact(one,true),right=contact(two,false);
        require(left.size()==right.size()&&!std::memcmp(left.data(),right.data(),left.size()*sizeof(Sample)),
                "Contact response diverged between the camera owner and observer");
    }
    {
        Context owner(riding,slot),observer(riding,slot);
        owner.detour_case(true);
        observer.detour_case(false);
    }
    Context a(riding,slot),b(riding,slot);
    const auto test=[&](unsigned controls,unsigned flags=0,float yaw=0){
        return paired(a,b,controls,flags,yaw);
    };
    const auto walk=test(FORWARD);
    require(std::abs(walk.vz-2.f)<.001f&&!walk.vx,"Native walk pace");
    test(FORWARD|RUN);
    require(std::abs(test(FORWARD|RUN).vz-6.f)<.001f,"Sprint acceleration and cap");
    if(!riding){
        const auto aim=test(FORWARD|RUN,coop181::Aim);
        require(std::abs(aim.vz-2.f)<.001f,"Foot aiming retained sprint speed");
        test(FORWARD|RUN);
        require(std::abs(test(FORWARD|RUN,coop181::AimWalk).vz-2.f)<.001f,"Reload retained sprint speed");
        require(!test(0,coop181::Crouch).length,"Kneeling motion failed to stop");
        test(FORWARD|RUN,coop181::Crouch);
        require(std::abs(test(FORWARD,coop181::Follow).vz-walk.vz)<.001f,"Follow forced a network sprint");
        test(FORWARD|RUN,coop181::Follow);
        require(std::abs(test(FORWARD|RUN,coop181::Follow).vz-6.f)<.001f,"Follow lost held network sprint");
        // Use the native braking curve as the reference for every step.
        float released[8]{};
        for(auto& speed:released)speed=test(FORWARD,coop181::Follow).vz;
        require(released[0]<6.f&&std::abs(released[7]-walk.vz)<.001f,"Follow retained sprint after release");
        test(FORWARD|RUN);test(FORWARD|RUN);
        for(auto speed:released)require(std::abs(test(FORWARD).vz-speed)<.001f,"Follow altered native braking");
        require(std::abs(test(FORWARD|WALK_OVERRIDE,coop181::Follow).vz-walk.vz)<.001f,"Legacy walk lost");
        run_allowed102=false;
        require(test(FORWARD|RUN).vz<2.01f,"Native run prohibition was ignored");run_allowed102=true;
        fatigue[4]=.5f;
        require(std::abs(test(FORWARD|RUN).vz-3.f)<.001f,"Native fatigue row was ignored");fatigue[4]=1;
        for(auto* peer:{&a,&b})field<float>(P::ptr(peer->surface),0x14)=.5f;
        test(FORWARD);
        require(std::abs(test(FORWARD).vz-1.f)<.001f,"Terrain surface factor was ignored");
        for(auto* peer:{&a,&b})field<float>(P::ptr(peer->surface),0x14)=1;
        slope=.25f;
        test(FORWARD);
        const auto hill=test(FORWARD);
        require(std::abs(hill.vz-2.f/1.75f)<.001f,"Uphill grade multiplier was ignored");
        slope=0;
        test(0);
        const auto diagonal=test(FORWARD|RIGHT,0,1.f);
        require(diagonal.turn&&std::abs(diagonal.length-.1f)<.001f,"Foot yaw or normalized diagonal");
    }else{
        const auto brake=test(BACKWARD|RUN);
        require(brake.vz>0&&brake.vz<6,"A mounted reverse skipped native braking");
        for(unsigned i=0;i<6;++i)test(BACKWARD|RUN);
        const auto reverse=test(BACKWARD|RUN);
        require(std::abs(reverse.vz+20.f/38.f)<.001f&&reverse.heading==0,"Mounted reverse exceeded stock backstep pace");
        const auto turn=test(FORWARD|RIGHT,0,-2);
        require(turn.vx>0&&turn.vz>0&&turn.heading>0&&turn.heading<32768,"Mounted steering used camera yaw");
    }
    for(unsigned i=0;i<64;++i)test(i%2?FORWARD|RIGHT:BACKWARD|LEFT,i%3?0:coop181::AimWalk,float(i%7)*.4f);
    a.control_cases();b.control_cases();
}

// The real movement caller integrates the network intent and computes +1ac
// before the shared post-pass. Only the capability checks are providers.
static bool __fastcall normal_gait187(void*,void*){return false;}
static bool __fastcall no_ability187(void*,void*,unsigned){return false;}
static unsigned gait_steps187{},gait_guards187{};
enum class Guard187 {
    None, Aim, Reload, Pending, Recoil, HeldCharge, Impact, Transition, Root, Foreign, Combat, Mounted,
    Stop, Lease, Owner, Identity, Permission, Tick, Wall, NoTravel, Unmarked, OtherClip, Shot, SneakAim,
    ZeroFrames, BadFrames, WrongId, Owned
};
static Guard187 guard187{};
static bool planar_only187{};
static uintptr_t holder187{};
static void __fastcall complete_fixture187(void* object,void*){
    const auto actor=uintptr_t(object);
    if(guard187==Guard187::Unmarked){
        field<float>(actor,0x1ac)=field<float>(actor,0x94)=2;
        return;
    }
    reinterpret_cast<UnitTick130>(base+0x366a10)(object);
    if(planar_only187)field<float>(actor,0x1ac)=0;
    // Revoke a decision *after* the inner movement hook accepted it.
    if(guard187==Guard187::Lease||guard187==Guard187::Owner||guard187==Guard187::Tick){
        for(auto& row:network181::active.players)if(row.person==actor){
            if(guard187==Guard187::Lease)++row.lease.generation;
            if(guard187==Guard187::Owner)row={};
        }
        if(guard187==Guard187::Tick)++network181::active.tick;
        network181::publish();
    }
    if(guard187==Guard187::Wall)field<uintptr_t>(actor,0x18)=actor;
    if(guard187==Guard187::Combat)field<uintptr_t>(actor,0x688)=actor;
    if(guard187==Guard187::Identity)field<unsigned>(actor,0x1c8)^=1;
    if(guard187==Guard187::Permission)field<unsigned>(holder187,0x9c)=0;
    if(guard187==Guard187::NoTravel)
        field<float>(actor,0x1ac)=field<float>(actor,0x8c)=field<float>(actor,0x94)=0;
}

static void gait_case187(unsigned seat,bool local,unsigned mode,unsigned id,unsigned input,unsigned flags,
                         unsigned expected,Guard187 guard=Guard187::None){
    using G=Guard187;
    // Each case starts a fresh battle. The allocator can reuse all of the
    // previous fixture's addresses and serials, including a pending shot.
    network_pose181::reset();
    Context c(guard==G::Mounted,seat);
    const auto actor=c.body(),formation=P::ptr(c.formation);
    Bytes rig(0x40),metadata(0x7000),asset(0x110),track(0x50);
    uintptr_t db[8]{},slots[0x4a3]{},active[4]{id,P::ptr(asset)},sneak[4]{845,P::ptr(asset)};
    db[0]=P::ptr(rig);db[3]=uintptr_t(slots);slots[845]=uintptr_t(sneak);
    field<uintptr_t>(db[0],0x28)=P::ptr(metadata);
    field<unsigned>(P::ptr(asset),0x64)=guard==G::ZeroFrames?0:guard==G::BadFrames?4097:12;
    if(id&&guard!=G::Foreign)slots[id]=uintptr_t(active);
    if(guard==G::Root){
        active[2]=P::ptr(track);
        field<uintptr_t>(active[2],0x34)=P::ptr(metadata);
    }
    field<uintptr_t>(actor,0x23c)=uintptr_t(db);
    field<unsigned>(actor,0x1f0)=mode;
    field<unsigned>(actor,0x1d4)=guard==G::WrongId?id+1:id;
    field<unsigned>(actor,0x1d8)=3;
    field<uintptr_t>(actor,0x474)=id?uintptr_t(active):0;
    field<unsigned char>(formation,0xead)=mode==10;
    field<unsigned>(actor,0x1b4)=1;
    field<unsigned>(actor,0x244)=(input&RUN)?0:1;
    field<unsigned>(actor,0x1d0)=83;
    if(guard==G::Impact)field<unsigned char>(actor,0x488)=1;
    if(guard==G::Transition)field<unsigned char>(actor,0x489)=1;
    if(guard==G::Reload)field<float>(actor,0x390)=.5f;
    guard187=guard;
    holder187=c.owner();
    planar_only187=input==RIGHT;
    for(unsigned i=0;i<(guard==G::None?3u:1u);++i){
        // The third invocation shares a command tick with the second.
        if(i<2){c.pose(input,flags,0);++field<unsigned>(P::ptr(c.common),0x50);}
        state->mode=local?POSSESSED:IDLE;
        state->input=local?LEFT|BACKWARD:RIGHT|RUN;
        possessed=local?P::ptr(c.person):0;
        InterlockedExchange(&network_actor_lease,local?1:0);
        if(guard==G::Pending||guard==G::Recoil){
            auto& t=network_pose181::tracks[seat];
            t=network_pose181::binding(c.active,c.active.players[seat],c.tick);
            if(guard==G::Pending)t.pending.serial=7;
            else{t.id=id;t.clip=uintptr_t(active);}
        }
        if(!i&&(guard==G::Owned||(guard==G::None&&mode==14))){
            // A previous raise can lose its clip when the formation installs
            // a new idle. Only the current owned clip is still protected.
            auto& t=network_pose181::tracks[seat];
            t=network_pose181::binding(c.active,c.active.players[seat],c.tick);
            t.aiming=t.integrated=true;
            if(guard==G::Owned){t.id=id;t.clip=uintptr_t(active);}
        }
        if(guard==G::Shot){
            auto& row=network181::active.players[seat];
            row.shot_tick=c.tick;row.shot_serial=8;
            network181::publish();
        }
        motion_complete203(reinterpret_cast<void*>(actor),nullptr);
        require(!network_motion181::completing187,"Network completion escaped the caller");
        if(guard==G::None){
            const auto seen=field<unsigned>(actor,0x1d0);
            if(seen!=expected)std::cerr<<"gait mode "<<mode<<" clip "<<id<<" input "<<input
                <<" expected "<<expected<<" saw "<<seen<<" phase "<<i<<'\n';
            require(planar_speed62(actor)>.01f&&(!planar_only187||!field<float>(actor,0x1ac))&&
                     !field<uintptr_t>(actor,0x474)&&seen==expected&&
                     field<unsigned>(actor,0x244)==unsigned(expected==13||expected==14)&&
                     field<unsigned>(actor,0x1d8)==3,"Shared movement selected the wrong pose or rewound its clock");
            require(footclock188::current(actor,P::ptr(c.env),seen),
                    "Shared foot clock failed to recognize the completed participant");
            require(!footclock188::current(actor,P::ptr(c.env),seen==13?8u:13u),
                    "Shared foot clock accepted a different action");
            ++gait_steps187;
        }else{
            require(field<unsigned>(actor,0x1d0)==83&&field<unsigned>(actor,0x1f0)==mode&&
                    field<uintptr_t>(actor,0x474)==(id?uintptr_t(active):0),
                    "A guarded action or reassigned participant lost its pose");
            ++gait_guards187;
        }
    }
}

static void gait_fixture187(P& fixture){
    using G=Guard187;
    fixtures(fixture,false);
    DWORD old{},ignored{};
    require(VirtualProtect(fixture.image,0x1580000,PAGE_EXECUTE_READWRITE,&old)!=0,"Private gait providers");
    fixture.jump(0x38a850,reinterpret_cast<void*>(&normal_gait187));
    fixture.jump(0x15c530,reinterpret_cast<void*>(&no_ability187));
    require(VirtualProtect(fixture.image,0x1580000,old,&ignored)!=0,"Restore gait providers");
    FlushInstructionCache(GetCurrentProcess(),fixture.image,0x1580000);
    original_motion_complete203=reinterpret_cast<UnitTick130>(&complete_fixture187);
    original_change=reinterpret_cast<ChangeState>(base+0x3e3f50);
    original_play=reinterpret_cast<PlayAnimation>(base+0x3e8b50);
    original_animation_stop82=reinterpret_cast<RangedAction>(base+0x3ca920);
    require(MH_Initialize()==MH_OK&&
            MH_CreateHook(reinterpret_cast<void*>(base+0x367600),reinterpret_cast<void*>(&detour),
                          reinterpret_cast<void**>(&original))==MH_OK&&MH_EnableHook(MH_ALL_HOOKS)==MH_OK,
            "Cannot route private native movement through the production detour");
    for(unsigned slot:{0u,1u})for(bool owner:{false,true}){
        struct Case {unsigned mode,clip;};
        const Case cases[]={{0,0},{0,4},{4,5},{8,4},{8,62},{10,4},{10,5},{10,63},{0,141},{0,124},{4,0},{4,109},{8,90},{8,0},{9,106},
                            {10,109},{10,0},{10,431},{0,440},{14,124},{15,127},{16,0},{17,0}};
        for(const auto& row:cases)for(unsigned input:{unsigned(FORWARD),unsigned(FORWARD|RUN),unsigned(RIGHT)}){
            const auto expected=row.mode==4?(input&RUN?14u:9u):(input&RUN?13u:8u);
            gait_case187(slot,owner,row.mode,row.clip,input,0,expected);
        }
        gait_case187(slot,owner,10,109,FORWARD,coop181::Crouch|coop181::AimWalk,12);
        gait_case187(slot,owner,10,5,FORWARD,coop181::Crouch|coop181::AimWalk,12);
        for(auto g:{G::Impact,G::Transition,G::Foreign,G::Combat,G::Lease,G::Owner,G::Identity,
                    G::Permission,G::Tick,G::Wall,G::NoTravel,G::Unmarked,G::ZeroFrames,G::BadFrames,
                    G::WrongId,G::Owned,G::Reload,G::Pending,G::Shot})
            gait_case187(slot,owner,8,4,FORWARD|RUN,0,0,g);
        gait_case187(slot,owner,10,63,FORWARD,coop181::Aim,0,G::Aim);
        gait_case187(slot,owner,8,62,0,0,0,G::Stop);
        run_allowed102=false;
        gait_case187(slot,owner,10,109,FORWARD|RUN,coop181::Follow,8);
        run_allowed102=true;
        for(auto g:{G::Impact,G::Transition,G::Root,G::Foreign,G::Combat,G::Lease,G::Owner,G::Identity,
                    G::Permission,G::Tick,G::Wall,G::NoTravel,G::Unmarked})
            gait_case187(slot,owner,10,109,FORWARD|RUN,0,0,g);
        for(unsigned id:{6u,57u,91u,93u,108u,110u,113u,119u,1079u,125u,130u,132u,133u,138u,430u,441u})
            gait_case187(slot,owner,16,id,FORWARD|RUN,0,0,G::OtherClip);
        for(auto g:{G::ZeroFrames,G::BadFrames,G::WrongId,G::Owned})
            gait_case187(slot,owner,0,124,FORWARD,0,0,g);
        gait_case187(slot,owner,10,431,FORWARD,0,0,G::Combat);
        gait_case187(slot,owner,10,431,FORWARD,0,0,G::Root);
        gait_case187(slot,owner,8,90,FORWARD,0,0,G::ZeroFrames);
        gait_case187(slot,owner,10,109,FORWARD,0,0,G::BadFrames);
        gait_case187(slot,owner,14,124,FORWARD,coop181::Aim,0,G::Aim);
        gait_case187(slot,owner,9,106,FORWARD,coop181::Crouch|coop181::Aim,0,G::SneakAim);
        gait_case187(slot,owner,14,124,FORWARD,0,0,G::Reload);
        gait_case187(slot,owner,14,124,FORWARD,0,0,G::Shot);
        gait_case187(slot,owner,16,133,FORWARD,coop181::AimWalk,0,G::Reload);
        gait_case187(slot,owner,14,124,FORWARD,0,0,G::Pending);
        gait_case187(slot,owner,16,130,FORWARD,0,0,G::Recoil);
        gait_case187(slot,owner,10,109,FORWARD|RUN,coop181::HeldCharge,0,G::HeldCharge);
        gait_case187(slot,owner,0,0,FORWARD,0,0,G::Mounted);
        gait_case187(slot,owner,10,109,0,0,0,G::Stop);
    }
    require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK&&MH_Uninitialize()==MH_OK,"Fixture hook cleanup");
    network181::reset();
    guard187=G::None;holder187=0;planar_only187=false;
    original_motion_complete203=nullptr;original_change=nullptr;original_play=nullptr;original_animation_stop82=nullptr;
}
// Both clients start at the normal world rate. Each receives exactly the
// same set of byte-preserved S2PB packets as an unsplit control. Odd phases
// never call the integrator. Pose acceptance and the six-step queue are
// production code. This fixture cannot establish pathfinding or rendering.
static void motion_phases191(unsigned seat,bool riding,bool reviewed) {
    using trial191::ok;
    network181::reset();
    Context control(riding,seat), left(riding,seat), right(riding,seat);
    Context* actors[]{&left,&right};
    trial191::Peers peers(reviewed?2:1);
    phase191::FullStep commits[2];
    using Data=std::vector<coop181::Action>;
    Data original_inputs;
    const auto advance=[&](Context& person,const Data& orders,bool camera) {
        person.select();
        ++person.tick;
        field<unsigned>(P::ptr(person.env),0x282bc)=person.tick;
        field<unsigned>(P::ptr(person.common),0x50)=person.tick;
        network181::group.advance(person.tick,mask,profile_id);
        network181::clear_stale();
        for (const auto& input:orders) {
            network181::receive(seat,input);
            require(network181::group.peers[seat].last==input.serial,"pose rejected");
        }
        network181::travel189.advance(network181::active);
        person.publish();
        return person.integrate_current191(camera);
    };
    unsigned serial=0;
    const unsigned controls[]{FORWARD,0,FORWARD|RUN,FORWARD|RUN|RIGHT,FORWARD|RUN|LEFT,
        BACKWARD,0,RIGHT,LEFT,0,FORWARD|RUN,FORWARD|RUN,FORWARD,0,0,0};
    for (unsigned i=0;i<64;++i) {
        const unsigned level=controls[i%16];
        const unsigned flags=coop181::TimedTravel|((i%16==10 || i%16==11)?coop181::AimWalk:0u);
        slope=i<16?.06f:i<32?-.07f:0.f;
        const auto push=[&](unsigned bits,phase191::U64 when) {
            control.select();
            auto pose=control.message(Kind::Pose);
            pose.count=4;
            pose.data[0]=bits;pose.data[3]=flags;
            float yaw=float(int(i%7)-3)*.15f;
            std::memcpy(pose.data+1,&yaw,4);
            original_inputs.push_back(pose);
            unsigned char packet[QUEUE_CAPACITY+4]{};
            unsigned size{};
            require(network181::encode(pose,packet,size),"real BCQ pose writer");
            auto& sender=seat?peers.second:peers.first;
            ok(sender.queue(when,{++serial,Bytes(packet,packet+size)}));
        };
        Sample reference{};
        for (unsigned half=0;half<2;++half) {
            const auto deadline=peers.first.due();
            if (!half) push(level,deadline-1000);
            if (half && (i%16==0 || i%16==7)) push(0,deadline-1);
            if (half) reference=advance(control,original_inputs,false);
            peers.step(deadline,[&](unsigned side,const phase191::Pair& pair,phase191::Receipt& r) {
                auto& actor=*actors[side];
                const auto body=actor.body();
                const auto before=actor.tick;
                const auto x=field<float>(body,0x48),z=field<float>(body,0x50);
                Data actual;
                const bool passed=commits[side].apply(pair,[&](const phase191::Ordered& orders) {
                    actor.select();
                    auto group=actor.group;
                    group.advance(actor.tick+1,mask,profile_id);
                    auto travel=actor.travel.by_seat[seat];
                    for (const auto& entry:orders) {
                        const auto& raw=entry.item.records;
                        coop181::Action a{};
                        unsigned grant{};
                        if (entry.seat!=seat || !coop181::parse(raw.data(),unsigned(raw.size()),a) ||
                            a.kind!=coop181::Kind::Pose || !group.accept(seat,a) ||
                            !network_authority181::holder(P::ptr(actor.env),P::ptr(actor.formation),grant) ||
                            grant!=seat) return false;
                        // Trial admission refuses a backlog that would evict a
                        // timed tap. Never silently trim or fast-forward it.
                        if (travel.count==network181::Travel189::capacity &&
                            (a.data[0]&network181::travel_axes189) &&
                            !(travel.sampled && travel.last_sample==a.tick)) return false;
                        auto row=actor.active.players[seat];
                        row.controls=a.data[0];
                        travel.offer(a.tick,row);
                        actual.push_back(a);
                    }
                    return true;
                },[&](const phase191::Ordered&) {
                    if (actual.size()!=original_inputs.size()) return false;
                    for (unsigned j=0;j<actual.size();++j)
                        for (unsigned k=0;k<coop181::header_words+4;++k)
                            if (actual[j].word(k)!=original_inputs[j].word(k)) return false;
                    auto observed=advance(actor,actual,(side==seat)^(i%3==0));
                    return !std::memcmp(&observed,&reference,sizeof reference);
                });
                if (!passed || actor.tick!=before+half || (!half &&
                    (field<float>(body,0x48)!=x || field<float>(body,0x50)!=z))) return false;
                Bytes sample;
                commits[side].append_state(sample);
                for (auto offset:{0x48,0x50,0x8c,0x94,0x1ac}) phase191::put(sample,field<unsigned>(body,offset));
                phase191::put(sample,field<unsigned short>(body,0x64));
                phase191::put(sample,actor.group.peers[seat].last);
                phase191::put(sample,actor.travel.by_seat[seat].count);
                r=trial191::receipt(pair,phase191::sha(sample));
                return true;
            },(i&1)!=0);
        }
        original_inputs.clear();
    }
    slope=0;
    require(serial==72 && peers.first.phase()==128 && control.tick==74 &&
            left.tick==control.tick && right.tick==control.tick,"world rate");
    peers.close();
    network181::reset();
    InterlockedExchange(&network_actor_lease,0);
    possessed=0;
}

} // namespace motion_test181

#ifndef MOTION181_ENTRY
#define MOTION181_ENTRY main
#endif
int MOTION181_ENTRY(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        require(argc==1||argc==2,"Supply stock or reviewed");
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Invalid engine profile");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha);
        motion_test181::gait_fixture187(fixture);
        motion_test181::fixtures(fixture);
        for(const auto seat:{0u,1u})for(const bool mounted:{false,true})motion_test181::compare(mounted,seat);
        network181::reset();
        field<uintptr_t>(NativeFixture100::ptr(fixture.root),0x110)=NativeFixture100::ptr(fixture.env);
        InterlockedExchange(&network_actor_lease,0);
        require(motion_test181::broadphase&&motion_test181::idle_stops==4&&motion_test181::detoured==8,
                "Movement fixture coverage");
        std::cout<<"PASS "<<profile<<" "<<motion_test181::steps<<" original 3936f0 and 367600 steps, "
                 <<motion_test181::detoured<<" extra adapter detours, "<<motion_test181::yielded
                 <<" yields, "<<motion_test181::gait_steps187<<" completed native gaits, "
                 <<motion_test181::gait_guards187<<" protected poses, paired host and guest, foot and mounted movement, "
                 <<"personal pace in and out of formation, contact, aim walk, terrain, braking and reversal. "
                 <<"Geometry and broadphase are providers.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

