#pragma once
#include <fenv.h>
#include <float.h>
#include <xmmintrin.h>

// The rig helpers are defined later by deck/locomotion203.h. None of these
// use the local lease, the camera or frame-time input.
static bool locomotion_idle204(unsigned);
static bool locomotion_stance_idle(unsigned,unsigned);
static uintptr_t locomotion_clip62(uintptr_t,unsigned);
static bool locomotion_root_clip95(uintptr_t);
static bool horse_stop_clip95(unsigned);
static bool ready_entry188(uintptr_t,unsigned,uintptr_t,unsigned);
static bool inherited_idle187(uintptr_t,unsigned,uintptr_t,unsigned);
static void classify_native_gait203(void*,unsigned,bool);
namespace network_pose181 {
static bool action_owns_pose187(const coop181::World&,const coop181::Actor&,unsigned);
}

#define S2_NETWORK_CHARGE181
namespace network_charge181 {
static bool contact(void*,uintptr_t,uintptr_t);
static bool manual(uintptr_t);
static bool pending(const coop181::World&,const coop181::Actor&,unsigned);
}

namespace network_motion181 {
using coop181::Actor;
using coop181::World;

// Use only values from the shared native battle and its current command tick.
// The solo wrappers also publish HUD metrics and inspect the local camera,
// which may be in RTS or following a different person on the other machine.
static bool sane(float x,float limit=100.f){return std::isfinite(x)&&x>=0&&x<=limit;}

static bool live(const World& w,const Actor& row,unsigned slot){
    const auto actor=row.locomotion,person=row.person,formation=row.formation;
    if(!person||!actor||!formation||!row.lease.generation||!row.lease.unit||
       !row.pose_tick||w.tick-row.pose_tick>12||w.tick-row.lease.refreshed>coop181::lease_ticks||
       !std::isfinite(row.yaw)||std::abs(row.yaw)>10000.f||
       (row.controls&~network181::controls_mask)||!(w.mask>>slot&1))return false;
    unsigned owner{};
    if(!network_authority181::holder(w.battle,formation,owner)||owner!=slot||
       field<uintptr_t>(w.battle,8)!=w.common||field<unsigned>(formation,4)!=row.lease.unit||
       !actor152::human(base,field<uintptr_t>(person,0))||
       field<uintptr_t>(person,0x28)!=w.battle||field<uintptr_t>(person,0x214)!=formation||
       field<unsigned>(person,0x1c8)!=row.lease.actor||field<unsigned char>(person,0xf0)!=1||
       !field<uintptr_t>(person,0x20c)||field<uintptr_t>(person,0x18)||
       network_mount_transition181(person,formation,w.battle)||network_approach181::personal(person))return false;
    const auto mount=field<uintptr_t>(person,0x210);
    if(!mount)return !row.lease.mounted()&&person==actor;
    return row.lease.mounted()&&mount==actor&&network_mount_link181(mount,person,formation,w.battle,row.lease.mount);
}

// Use the personal part of native 18b310 on the validated soldier or horse.
// Querying a squad would read its first member's config, and the main squad
// also scales pace for formation alignment (+bb0 and +2774).
static bool pace(const World&,const Actor& row,bool run,float& walk,float& speed,float& turn){
    const auto formation=row.formation,config=field<uintptr_t>(row.locomotion,0x20c);
    const auto factor=field<float>(formation,0x22c);
    const auto walk_coefficient=field<float>(base,0x18d1c80+0x5c);
    const auto run_coefficient=field<float>(base,0x18d1ce0+0x5c);
    const float walking=field<float>(config,0x1c),running=field<float>(config,0x20);
    turn=field<float>(config,0x6c);
    if(!sane(factor)||!sane(walk_coefficient)||!sane(run_coefficient)||
       !sane(walking)||!sane(running)||!sane(turn))return false;
    walk=float(walking*factor)*walk_coefficient;
    speed=run?float(running*factor)*run_coefficient:walk;
    return sane(walk)&&sane(speed);
}

static bool modifiers(const World& w,const Actor& row,bool sprint,float& factor){
    const auto actor=row.locomotion,formation=row.formation;
    const auto terrain=field<uintptr_t>(w.common,0xa4),surface=field<uintptr_t>(actor,0x10);
    factor=1;
    if(!field<unsigned char>(formation,0x19c)){
        if(!terrain)return false;
        unsigned type{};
        if(surface)type=field<unsigned>(surface,0x60);
        else{
            const auto scale=field<float>(terrain,0x24),x=field<float>(actor,0x48),z=field<float>(actor,0x50);
            const auto shift=field<unsigned>(terrain,8),origin=field<unsigned>(terrain,0x10),last=field<unsigned>(terrain,0x14);
            const auto cells=field<uintptr_t>(terrain,0);
            if(!cells||!std::isfinite(scale)||scale<=0||!std::isfinite(x)||!std::isfinite(z)||
               std::abs(double(x)*scale)>1000000||std::abs(double(z)*scale)>1000000||
               shift>16||last>=(1u<<shift)||origin>last)return false;
            const auto cx=native_ground_cell(x,scale,origin,last),cz=native_ground_cell(z,scale,origin,last);
            const uint64_t cell=(uint64_t(cx)<<shift)+cz;
            if(cell>=(UINTPTR_MAX-cells)/sizeof(unsigned))return false;
            type=field<unsigned>(cells,unsigned(cell)*4)&0xff;
        }
        const auto table=field<uintptr_t>(terrain,0x44);
        const auto surface_row=table&&type<12?field<uintptr_t>(table,type*4):0;
        if(surface_row){
            if(!field<uintptr_t>(formation,0x2c))return false;
            auto* u=reinterpret_cast<void*>(formation);
            const bool horse=reinterpret_cast<NativeUnitPredicate>(base+0x180440)(u);
            const auto subtype=horse?field<unsigned>(field<uintptr_t>(formation,0x2c),0x20):0;
            const bool foot=!horse&&reinterpret_cast<NativeUnitPredicate>(base+0x1804a0)(u);
            const bool vehicle=!horse&&!foot&&reinterpret_cast<NativeUnitPredicate>(base+0x181ba0)(u);
            const auto column=native_surface_column(horse,subtype,foot,vehicle);
            if(column)factor=field<float>(surface_row,column);
        }
    }
    if(!sane(factor,10))return false;
    if(sprint){
        const auto fatigue=reinterpret_cast<NativeFatigueRow>(base+0x3d1b90)(reinterpret_cast<void*>(actor));
        if(fatigue){
            const auto multiplier=field<float>(fatigue,0x10);
            if(!sane(multiplier,10))return false;
            factor*=multiplier;
        }
    }
    return true;
}

static bool grade(const World& w,uintptr_t actor,Intent direction,float dt,float& factor,float* incline=nullptr){
    if(!direction.x&&!direction.z)return true;
    const auto previous=field<float>(actor,0x1ac),maximum=field<float>(actor,0x110);
    const auto acceleration=field<float>(actor,0x160),radius=field<float>(actor,0x58);
    if(!sane(previous)||!sane(maximum)||!sane(acceleration)||!sane(radius,10)||radius<.01f)return false;
    const auto distance=native_grade_probe(std::min(previous,maximum),acceleration,dt,radius,field<float>(base,0x15c2614));
    const float ahead[]={field<float>(actor,0x48)+direction.x*distance,field<float>(actor,0x50)+direction.z*distance};
    if(!std::isfinite(ahead[0])||!std::isfinite(ahead[1])||!(distance>0))return false;
    const auto surface=field<uintptr_t>(actor,0x10);
    const auto height=reinterpret_cast<NativeGroundHeight>(base+0x17c0a0)(
        reinterpret_cast<void*>(w.common),ahead,reinterpret_cast<void*>(surface));
    const float slope=(height-field<float>(actor,0x4c))/distance;
    if(!std::isfinite(slope)||std::abs(slope)>100)return false;
    if(incline)*incline=slope;
    factor*=native_grade_factor(slope,field<float>(base,0x15c26d4),field<float>(base,0x15c26ac));
    return true;
}

// Native reciprocal pairs start steering before the playback flag (+d1)
// changes. Preserve approach and alignment as well as the playing clip.
static bool registered(uintptr_t actor,uintptr_t battle){
    const auto pair=field<uintptr_t>(actor,0x688);
    if(!pair||field<uintptr_t>(pair,4)!=battle||field<unsigned char>(pair,0xc)!=1||
       field<unsigned>(pair,0x38)!=2||field<unsigned char>(pair,0xd1)>1)return false;
    const auto first=field<uintptr_t>(pair,0x30),second=field<uintptr_t>(pair,0x34);
    const auto other=actor==first?second:actor==second?first:0;
    return other&&other!=actor&&field<uintptr_t>(other,0x28)==battle&&field<uintptr_t>(other,0x688)==pair;
}

// A seat may change actors, sides or leases. Match the same physical body
// and both native clocks before reusing its most recent contact response.
struct ContactStep185 {
    StepPressure185 pressure{};
    uintptr_t battle{},common{},formation{},body{};
    unsigned cohort{},generation{},unit_id{},actor_id{},command{},simulation{};
    bool running{};
    bool matches(const World& w,const Actor& row,unsigned tick,bool sprint) const {
        return battle==w.battle&&common==w.common&&formation==row.formation&&body==row.locomotion&&
            cohort==w.cohort&&generation==row.lease.generation&&unit_id==row.lease.unit&&
            actor_id==row.lease.actor&&running==sprint&&w.tick-command<=1&&tick-simulation<=1;
    }
};
static ContactStep185 contacts185[coop181::seats];
static SRWLOCK contacts_lock185=SRWLOCK_INIT;
static ContactStep185 exchange_contact185(unsigned slot,const ContactStep185& next={}){
    AcquireSRWLockExclusive(&contacts_lock185);
    const auto prior=contacts185[slot];
    contacts185[slot]=next;
    ReleaseSRWLockExclusive(&contacts_lock185);
    return prior;
}

// Only the 367600 call nested in this particular 366a10 can authorize a
// post-motion pose. Workers and nested actor calls never share a marker.
struct Completion187 {
    uintptr_t body{},battle{},common{},unit{};
    unsigned cohort{},command{},simulation{},seat{},generation{},actor_id{},unit_id{};
    unsigned pose{},controls{},flags{};
    bool running{};
    bool matches(const World& w,const Actor& row,unsigned slot) const {
        return generation&&seat==slot&&body==row.locomotion&&body==row.person&&!row.lease.mounted()&&
            battle==w.battle&&common==w.common&&unit==row.formation&&cohort==w.cohort&&
            generation==row.lease.generation&&actor_id==row.lease.actor&&unit_id==row.lease.unit&&
            command==w.tick&&pose==row.pose_tick&&controls==row.controls&&flags==row.flags&&
            simulation==field<unsigned>(w.common,0x50);
    }
};
static __declspec(thread) Completion187* completing187;
static bool completing_foot187(uintptr_t actor){
    return completing187&&completing187->body==actor;
}

static float step_seconds190(){return field<float>(base,0x15b2448);}
static bool step(const World& w,const Actor& row,unsigned slot){
    // Consume once even if the native solver takes over or a check fails.
    const auto last=exchange_contact185(slot);
    if(!live(w,row,slot))return false;
    const auto actor=row.locomotion,person=row.person;
    const bool mounted=row.lease.mounted();
    // The stock integrator owns jumps, wall pipes and crests, attachment,
    // recovery, active charge tasks and reciprocal matched combat playback.
    if(!root_motion_subject(actor,false)||native_mounted_jump140(actor)||wall_subject97(person)||
       native_recovery103(person)||registered(person,w.battle)||
       (mounted&&(native_recovery103(actor)||registered(actor,w.battle)))||
       charge_native_task146(actor)||charge_native_task146(person)||
       network_charge181::pending(w,row,slot))return false;

    const auto dt=step_seconds190(),negative_dt=field<float>(base,0x15de874);
    if(!sane(dt,.2f)||dt<.001f||!sane(-negative_dt,.2f)||negative_dt>=0)return false;
    const bool walk_only=(row.flags&(coop181::Aim|coop181::AimWalk|coop181::Crouch))!=0;
    unsigned input=personal_travel_input91(row.controls,walk_only,mounted);
    const auto bearing=field<unsigned short>(actor,0x64);
    const float vx=field<float>(actor,0x8c),vz=field<float>(actor,0x94);
    if(!std::isfinite(vx)||!std::isfinite(vz))return false;
    const auto clip=field<uintptr_t>(actor,0x474);
    const auto id=clip?field<unsigned>(clip,0):0;
    if(mounted&&!mounted_forward95(input)){
        if(clip&&(id==45||horse_stop_clip95(id))&&field<unsigned>(actor,0x1d4)==id&&
           locomotion_clip62(actor,id)==clip&&locomotion_root_clip95(clip))return false;
        if(mounted_backward95(input)){
            const auto forward=steering_mount(FORWARD,bearing,.125f,8.f,0);
            if(vx*forward.x+vz*forward.z>=.01f)input&=~BACKWARD;
        }
    }
    const bool running=(input&RUN)&&reinterpret_cast<UnitRunAllowed>(base+0x15cb80)(reinterpret_cast<void*>(row.formation));
    float walk{},speed{},turn{};
    if(!pace(w,row,running,walk,speed,turn))return false;
    auto direction=mounted?steering_mount(input,bearing,dt,1/dt,turn):steering_view(input,row.yaw,1,1);
    const bool requested=direction.x!=0||direction.z!=0;
    if(!requested){
        const float magnitude=std::hypot(vx,vz);
        if(magnitude>0){direction.x=vx/magnitude;direction.z=vz/magnitude;}
    }
    float factor{};
    if(!modifiers(w,row,running&&speed>walk,factor)||!grade(w,actor,direction,dt,factor))return false;
    speed*=factor;
    if(requested&&!walk_only&&!(mounted&&mounted_backward95(input))&&!field<uintptr_t>(actor,0x688))
        speed=marching_speed199(w.battle,row.formation,actor,direction,running,factor,speed);
    float previous=field<float>(actor,0x1ac);
    const auto accel=field<float>(actor,0x160),decel=field<float>(actor,0x104);
    if(!sane(speed)||!sane(previous)||!sane(accel)||!sane(decel))return false;
    const bool ordinary=requested&&!mounted&&!walk_only&&!field<uintptr_t>(actor,0x688);
    const auto tick=ordinary?field<unsigned>(w.common,0x50):0;
    if(requested&&!mounted){
        previous=directed_speed95(previous,vx,vz,direction.x,direction.z);
        if(ordinary&&last.matches(w,row,tick,running))
            previous=last.pressure.resume(previous,vx,vz,direction.x,direction.z);
    }
    // As in solo, the native step-back is 1 m over 38 frames at 20 Hz.
    constexpr float reverse_pace=20.f/38.f;
    const bool reverse=mounted&&mounted_backward95(input);
    if(reverse)speed=std::min(speed,reverse_pace);
    const float requested_speed=requested?speed:0;
    speed=native_speed_step(previous,requested_speed,accel*factor,decel,dt,negative_dt);
    if(!sane(speed))return false;
    if(!direction.x&&!direction.z)speed=0;
    if(reverse)speed=std::min(speed,reverse_pace);
    if(!mounted&&walk_only&&requested)speed=std::min(speed,requested_speed);
    if(!mounted&&(row.flags&coop181::Crouch)&&!requested)speed=0;
    const auto delta=mounted?direction.turn:face_view(bearing,row.yaw,dt,turn);
    const auto x=field<float>(actor,0x48)+direction.x*speed*dt;
    const auto z=field<float>(actor,0x50)+direction.z*speed*dt;
    if(!std::isfinite(x)||!std::isfinite(z))return false;
    // Only a copied, exact idle from the current rig can yield to movement.
    // Keep the native action pose for ordinary aim and reload while walking.
    if(clip&&(requested||delta)&&!walk_only&&(mounted||!requested||!completing_foot187(actor))&&
       !field<uintptr_t>(actor,0x688)&&
       !field<unsigned char>(actor,0x488)&&!field<unsigned char>(actor,0x489)&&
       (locomotion_idle204(id)||(!mounted&&locomotion_stance_idle(field<unsigned>(actor,0x1f0),id)))&&
       field<unsigned>(actor,0x1d4)==id&&locomotion_clip62(actor,id)==clip&&
       (mounted||(!network_pose181::action_owns_pose187(w,row,slot)&&!locomotion_root_clip95(clip))))
        reinterpret_cast<UnitTick130>(base+0x3dd9b0)(reinterpret_cast<void*>(actor));
    // 3936f0 supplies intent. 367600 still performs every integration once.
    StepPressure185 pressure{};
    if(ordinary)pressure.remember(speed,direction.x,direction.z,field<float>(actor,0x70),field<float>(actor,0x74));
    apply_native_intent147(actor,x,z,static_cast<unsigned short>(bearing+delta));
    if(pressure.plan>0)
        exchange_contact185(slot,{pressure,w.battle,w.common,row.formation,actor,w.cohort,row.lease.generation,
                                  row.lease.unit,row.lease.actor,w.tick,tick,running});
    if(requested&&!mounted&&completing_foot187(actor))
        *completing187={actor,w.battle,w.common,row.formation,w.cohort,w.tick,field<unsigned>(w.common,0x50),
                        slot,row.lease.generation,row.lease.actor,row.lease.unit,row.pose_tick,row.controls,row.flags,running};
    return true;
}

using Step=bool(*)(const World&,const Actor&,unsigned);
// Camera callbacks can leave different rounding modes on the two PCs.
// Both charge selection and movement run in the same simulation environment.
static bool run(const World& w,const Actor& row,unsigned slot,Step operation){
    fenv_t saved{};
    if(fegetenv(&saved))return false;
    const auto mxcsr=_mm_getcsr();
    bool sent=false;
    __try{
        __try{
            if(!fesetenv(FE_DFL_ENV)){
                _mm_setcsr(0x1f80);
                sent=operation(w,row,slot);
            }
        }__finally{
            fesetenv(&saved);
            _mm_setcsr(mxcsr);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return sent;
}

static bool prepare(uintptr_t actor){
    if(completing_foot187(actor))completing187->generation=0;
    if(!network181::owns_motion(actor))return false;
    World w{};unsigned slot{};
    return network181::participant(actor,w,slot) && run(w,w.players[slot],slot,&step);
}

static bool gait187(const World& w,const Actor& row,unsigned slot){
    const auto step=*completing187;
    const auto actor=row.person;
    if(!step.matches(w,row,slot)||!live(w,row,slot)||!root_motion_subject(actor,false)||
       field<uintptr_t>(actor,0x688)||field<unsigned char>(actor,0x488)||field<unsigned char>(actor,0x489)||
       wall_subject97(actor)||native_recovery103(actor)||charge_native_task146(actor)||
       network_charge181::pending(w,row,slot)||network_pose181::action_owns_pose187(w,row,slot))return false;
    const auto speed=field<float>(actor,0x1ac);
    const auto planar=std::hypot(field<float>(actor,0x8c),field<float>(actor,0x94));
    if(!sane(speed)||!sane(planar)||(speed<.01f&&planar<.01f))return false;
    const auto mode=field<unsigned>(actor,0x1f0);
    if(mode>7&&(!infantry187::formation_mode(mode)||!original_change))return false;
    const auto db=field<uintptr_t>(actor,0x23c),rig=db?field<uintptr_t>(db,0):0;
    if(!rig||!field<uintptr_t>(rig,0x28)||!field<uintptr_t>(db,0xc))return false;
    auto* object=reinterpret_cast<void*>(actor);
    const auto active=field<uintptr_t>(actor,0x474);
    if(active){
        const unsigned id=field<unsigned>(active,0);
        const bool idle=locomotion_idle204(id)||(mode==5&&locomotion_stance_idle(mode,id));
        const bool entry=ready_entry188(actor,mode,active,id);
        if(!entry&&!inherited_idle187(actor,mode,active,id)&&
           !(idle&&field<unsigned>(actor,0x1d4)==id&&locomotion_clip62(actor,id)==active&&
             valid_weapon_clip(actor,id)&&!locomotion_root_clip95(active)))return false;
        if(entry)original_animation_stop82(object);
        else reinterpret_cast<UnitTick130>(base+0x3dd9b0)(object);
        if(field<uintptr_t>(actor,0x474)||field<unsigned>(actor,0x1f0)!=mode)return false;
    }
    // Crouch is also sent with AimWalk for a deliberate sneaking walk.
    // Personal aim, kneeling fire and reload have already been excluded.
    const bool sneak=!step.running&&((row.flags&coop181::Crouch)||!field<unsigned>(actor,0x1b4))&&
                     valid_weapon_clip(actor,845);
    if((sneak&&mode!=5)||(!sneak&&(mode==5||infantry187::formation_mode(mode)))){
        if(!original_change)return false;
        original_change(object,sneak?5:0,1,0);
        // A rig may refuse a stance or begin an authored transition.
        if(field<unsigned>(actor,0x1f0)>7||field<uintptr_t>(actor,0x474))return false;
    }
    if(field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x688)||
       field<unsigned char>(actor,0x488)||field<unsigned char>(actor,0x489))return false;
    classify_native_gait203(object,step.running?1:0,true);
    footclock188::publish(actor,footclock188::peer+slot,step.generation,step.cohort);
    return true;
}

static void complete187(void* object,UnitTick130 original_complete){
    const auto actor=uintptr_t(object);
    if(!network181::owns_motion(actor)){original_complete(object);return;}
    Completion187 frame{actor};
    auto* prior=completing187;
    completing187=&frame;
    __try{
        original_complete(object);
        World w{};unsigned slot{};
        if(frame.generation&&network181::participant(actor,w,slot))
            run(w,w.players[slot],slot,&gait187);
    }__finally{completing187=prior;}
}
} // namespace network_motion181

