#pragma once
#include "../../shogun2-possession-cleanup-v46/src/actor_types152.h"
#include "aim_geometry.h"
#include "mounted_shot87.h"
#include "personal_weapon_metadata122.h"
#include "revolver65.h"
#include "manual_dispersion.h"
// UI thread creates an ordinary BCQ_FIRE_PROJECTILE packet with native serializers.
// Native simulation dispatch executes the shot, using the observed bow release pipeline.
using BowDispatch=void(__cdecl*)(const uint32_t*,void*);
using NativeGet=void*(__thiscall*)(void*);
using NativePoint=void*(__thiscall*)(void*,const float*);
using WriteUInt=void*(__cdecl*)(void*,uint32_t);
using WriteFloat=void*(__cdecl*)(void*,float);
using WriteObject=void*(__cdecl*)(void*,const void*);
using Parameters=void*(__thiscall*)(void*,const float*,float,void*,float,float,void*,void*,void*);
using Launch=void*(__thiscall*)(void*,void*,void*,void*,float);
using Ballistic=bool(__thiscall*)(void*,const float*);
using Consume=bool(__thiscall*)(void*);
using Spawn=void(__thiscall*)(void*,void*,float);
using Register=void(__thiscall*)(void*,void*);
static BowDispatch original_bow_dispatch;
static void begin_weapon(const uint32_t*,uintptr_t);
static volatile LONG fire_busy;
static uint32_t ticket_actor,ticket_unit,ticket_index;
static uintptr_t ticket_environment;
// One packet is in flight at a time. Keep its identity after canceling its
// gameplay effect, until native dispatch consumes it or its battle ends.
static SRWLOCK ticket_lock161=SRWLOCK_INIT;
static uintptr_t ticket_subject161,ticket_common161,ticket_queue161;
static unsigned ticket_tick161,ticket_lease161;
static float ticket_origin161[3],ticket_speed161;
static constexpr float personal_packet_angle161=3.141592654f;
enum { ShotPending161=1, ShotCanceled161=2, ShotDelivering161=3 };
static void cancel_queued_shot161(){
    if(!state||(!state->fire_ticket&&!fire_busy))return;
    AcquireSRWLockExclusive(&ticket_lock161);
    InterlockedCompareExchange(&state->fire_ticket,ShotCanceled161,ShotPending161);
    ReleaseSRWLockExclusive(&ticket_lock161);
}
static void enter_shot_battle161(){
    if(state->fire_ticket!=ShotCanceled161)return;
    const auto common=possession_lease.identity.common;
    const auto queue=field<uintptr_t>(environment,0x28048);
    if(!common||!queue)return;
    const unsigned tick=field<unsigned>(common,0x50),confirmed_tick=field<unsigned>(common,0x50);
    AcquireSRWLockExclusive(&ticket_lock161);
    if(state->fire_ticket==ShotCanceled161&&
       (environment!=ticket_environment||common!=ticket_common161||queue!=ticket_queue161||
        (tick<ticket_tick161&&confirmed_tick<ticket_tick161)))
        InterlockedExchange(&state->fire_ticket,0);
    ReleaseSRWLockExclusive(&ticket_lock161);
}
struct AimFrame {ViewRay ray;uintptr_t actor,env;uint64_t tick;unsigned lease101{},serial101{},unit101{};};
static AimFrame aim_frame;
static volatile LONG aim_sequence;
static void capture_aim_frame(uintptr_t camera){
    if(state->mode!=POSSESSED||!camera_owned(camera))return;
    __try {
        AimFrame frame{};
        if(!camera_ray(reinterpret_cast<float*>(camera+8),reinterpret_cast<float*>(camera+0x14),frame.ray))return;
        frame.actor=possessed;frame.env=environment;frame.tick=GetTickCount64();
        frame.lease101=possession_lease.generation;frame.serial101=possession_lease.identity.actor_id;frame.unit101=possession_lease.identity.unit_id;
        InterlockedIncrement(&aim_sequence);MemoryBarrier();memcpy(&aim_frame,&frame,sizeof(frame));MemoryBarrier();InterlockedIncrement(&aim_sequence);
    }__except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&state->release,1);state->shot_error=94;}
}
static bool read_aim_frame(ViewRay& ray,bool presentation101=false,bool* retry181=nullptr){
    if(retry181)*retry181=false;
    (void)presentation101; // Compatibility argument: every consumer now proves the same lease.
    for(unsigned i=0;i<4;++i){
        LONG seq=aim_sequence;if(seq&1)continue;
        AimFrame frame{};MemoryBarrier();memcpy(&frame,&aim_frame,sizeof(frame));MemoryBarrier();
        if(seq!=aim_sequence)continue;
        if(frame.actor!=possessed||frame.env!=environment)return false;
        if(!possession_lease.active||frame.lease101!=possession_lease.generation||frame.serial101!=possession_lease.identity.actor_id||frame.unit101!=possession_lease.identity.unit_id)return false;
        if(GetTickCount64()-frame.tick>250){if(retry181)*retry181=true;return false;}
        ray=frame.ray;return true;
    }
    // A busy publisher can be sampled again. A different actor never can.
    if(retry181)*retry181=true;
    return false;
}
static void manual_accuracy(void* pool,void* launch,float angle){
    bool previous_override=manual_cone_override90;float previous_angle=manual_cone_angle90;manual_cone_override90=true;manual_cone_angle90=angle;
    void* previous=manual_dispersion_launch;manual_dispersion_launch=launch;
    __try {reinterpret_cast<Spawn>(base+0x427400)(pool,launch,1.0f);}
    __finally {manual_dispersion_launch=previous;manual_cone_override90=previous_override;manual_cone_angle90=previous_angle;}
}
static bool native_bow_signatures(uintptr_t b){
    // Exact engine hash is checked separately. Entry prefixes avoid relocated immediates.
    {const unsigned char v[]={0x81,0xec,0xe4,0,0,0,0x53,0x8b};if(memcmp(reinterpret_cast<void*>(b+0x2ac0b0),v,8))return false;}
    {const unsigned char v[]={0x8b,0x44,0x24,4,0x56,0x8b,0xf1};if(memcmp(reinterpret_cast<void*>(b+0x40ebe0),v,7))return false;}
    {const unsigned char v[]={0x8b,0x44,0x24,4,0x56,0x8b,0x74,0x24};if(memcmp(reinterpret_cast<void*>(b+0x40e9d0),v,8))return false;}
    {const unsigned char v[]={0x55,0x8b,0xec,0x83,0xe4,0xf0};if(memcmp(reinterpret_cast<void*>(b+0x420050),v,6))return false;}
    {const unsigned char v[]={0x83,0xec,0x3c,0x53,0x55,0x8b,0xd9};if(memcmp(reinterpret_cast<void*>(b+0x1a9290),v,7))return false;}
    {const unsigned char v[]={0x83,0xec,0x2c,0x53,0x8b,0x5c,0x24,0x34};if(memcmp(reinterpret_cast<void*>(b+0x427400),v,8))return false;}
    {const unsigned char v[]={0x83,0xec,0x44,0x53,0x55,0x8b,0x6c,0x24};if(memcmp(reinterpret_cast<void*>(b+0x41c760),v,8))return false;}
    return true;
}
// Recovered420050 direct branch accepts all native projectile families.
// Aim sets initial direction; gravity, fuse, collision and effects remain native.
static bool personal_direct_projectile(uintptr_t record){return native_personal_kind(record)!=PersonalWeaponKind::Unsupported;}
static bool active_suppression_projectile98(uintptr_t actor_unit,uintptr_t projectile);
static uintptr_t unit_projectile152(uintptr_t actor_unit,bool personal=false){
    if(field<unsigned>(actor_unit,0xf7c)==0)return 0;
    uintptr_t record=reinterpret_cast<uintptr_t>(reinterpret_cast<NativeGet>(base+0x14ad40)(reinterpret_cast<void*>(actor_unit)));
    if(!record)return 0;
    // Suppression selects a formation projectile. Its firearm classification
    // alone does not establish an individual ready/fire animation profile.
    // Keep the verified standard rifle for the player during that ability.
    if(personal){
        const auto standard=field<uintptr_t>(actor_unit,0xf1c);
        if(standard!=record&&active_suppression_projectile98(actor_unit,record)&&
           native_personal_kind(standard)==PersonalWeaponKind::Firearm)return standard;
    }
    return native_personal_kind(record)!=PersonalWeaponKind::Unsupported?record:0;
}
static uintptr_t bow_record(uintptr_t actor_unit){
    if(possessed&&actor_unit==unit&&actor152::individual(base,field<uintptr_t>(possessed,0))){
        auto actions=field<uintptr_t>(possessed,0x23c),root=actions?field<uintptr_t>(actions,0):0;
        auto definitions=root?field<uintptr_t>(root,0x28):0;
        if(!definitions||!field<unsigned>(definitions,0xc44))return 0;
        auto personal=field<uintptr_t>(possessed,0x6cc);
        if(personal)return native_personal_kind(personal)==PersonalWeaponKind::Unsupported?0:personal;
    }
    return unit_projectile152(actor_unit,possessed&&actor_unit==unit);
}
static bool is_bow_projectile(uintptr_t record){return native_personal_kind(record)==PersonalWeaponKind::Bow;}
#include "bow_input142.h"
// Both window and worker observations share the locked edge sampler. No bow
// path may emit a full-power request on mouse-down. Unknown families wait.
static void weapon_mouse143(UINT message,bool active){
    if(bow_family142==1)bow_sample142(message!=WM_LBUTTONUP,active);
    else if(message==WM_LBUTTONDOWN){
        if(active&&bow_family142==0)InterlockedExchange(&state->fire_request,1);
        else if(!active)++state->shots_blocked;
    }
}
#include "native_audio143.h"
static uintptr_t database(uintptr_t env){
    uintptr_t owner=field<uintptr_t>(env,0x2804c);if(!owner)return 0;
    uintptr_t data=field<uintptr_t>(owner,0x10);if(!data)return 0;
    return reinterpret_cast<uintptr_t>(reinterpret_cast<NativeGet>(base+0xbd6980)(reinterpret_cast<void*>(data)));
}
static bool weapon_ready_held(){
    auto request=equipment_requests_snapshot81();
    bool changing_ammo=request.lease==state->lease_generation&&request.tabs&&!state->weapon_phase&&!state->fire_ticket;
    return equipment_ranged_selected81()&&!changing_ammo&&state->aiming&&(deck181::key_state(VK_RBUTTON)&0x8000)!=0;
}
#include "native_accuracy90.h"
#ifdef S2UP_REPLAY185_IO
namespace replay185 {
enum class LandPose : unsigned short { stop=1, change, play, choose, reload, hold, revolver };
static void land_pose(uintptr_t actor,LandPose op,unsigned value=0,unsigned option=0) noexcept;
static bool land_ticket(const uint32_t* payload,uintptr_t common) noexcept;
static void land_deliver(const uint32_t* payload,uintptr_t common,bool deliver);
static void land_fired(uintptr_t actor,uintptr_t formation,uintptr_t env,const uint32_t* payload,
                       float speed,float spread,float before,float after,const float* velocity,float duration,
                       uintptr_t record,unsigned rounds) noexcept;
static bool land_reload_seen(uintptr_t actor) noexcept;
static bool land_ranged_subject(uintptr_t subject) noexcept;
static bool land_clock(uintptr_t actor,uintptr_t clip=0,unsigned frame=0) noexcept;
}
#endif
static void manual_bow_apply(const uint32_t* payload,uintptr_t context){
    alignas(16) unsigned char parameters[0x48]{},launch[0x80]{};
    __try {
        state->shot_thread=GetCurrentThreadId();
        uintptr_t actor=payload[11],env=field<uintptr_t>(context,0);
        if(!enabled||state->stop||state->release||state->mode!=POSSESSED||actor!=possessed||env!=environment||env!=ticket_environment||!followed(actor,false)){state->shot_error=70;return;}
        if(!actor152::human(base,field<uintptr_t>(actor,0))||field<unsigned char>(actor,0xf0)!=1||field<uintptr_t>(actor,0x214)!=unit
            ||field<unsigned>(actor,0x1c8)!=ticket_actor||field<unsigned>(unit,4)!=ticket_unit){state->shot_error=71;return;}
        // A queued shot must never cancel or replace a native get-up animation.
        if(native_recovery103(actor)){InterlockedExchange(&state->weapon_phase,0);state->aim_pose=0;InterlockedExchange(&state->fire_request,0);++state->shots_canceled;return;}
        // Check again at the native release boundary, before consuming ammunition.
        if(!weapon_ready_held()){
            InterlockedExchange(&state->weapon_phase,0);state->aim_pose=0;++state->shots_canceled;
            using StopPose=void(__thiscall*)(void*);
            using ReadyPose=void(__thiscall*)(void*,unsigned,unsigned,unsigned);
#ifdef S2UP_REPLAY185_IO
            replay185::land_pose(actor,replay185::LandPose::stop);
            replay185::land_pose(actor,replay185::LandPose::change,equipment81::lower_mode(weapon_mounted(),equipment_crouched81()));
#endif
            reinterpret_cast<StopPose>(base+0x3ca920)(reinterpret_cast<void*>(payload[11]));
            reinterpret_cast<ReadyPose>(base+0x3e3f50)(reinterpret_cast<void*>(payload[11]),equipment81::lower_mode(weapon_mounted(),equipment_crouched81()),0,0);
            return;
        }
        uintptr_t record=bow_record(unit),db=database(env);
        if(!record||!db||payload[0]>=field<unsigned>(db,8)||field<uintptr_t>(field<uintptr_t>(db,0xc),payload[0]*4)!=record){state->shot_error=72;return;}
        state->ammo_before=field<float>(unit,0xf78);
        if(!std::isfinite(state->ammo_before)||state->ammo_before<1){state->shot_error=73;return;}
        const float* origin=reinterpret_cast<const float*>(payload+2);
        const float* aim=reinterpret_cast<const float*>(payload+5);
        for(unsigned i=0;i<3;++i)if(!std::isfinite(origin[i])||!std::isfinite(aim[i])||std::abs(origin[i])>100000||std::abs(aim[i])>100000){state->shot_error=74;return;}
        float damage=field<float>(unit,0x164),aux=field<float>(unit,0x170);
        if(!std::isfinite(damage)||!std::isfinite(aux)){state->shot_error=74;return;}
        reinterpret_cast<Parameters>(base+0x40ebe0)(parameters,origin,mountedshot87::native_arc(weapon_mounted()),reinterpret_cast<void*>(actor),damage,aux,nullptr,nullptr,nullptr);
        // The native first-person projectile command sets this direct-aim flag.
        // Manual launch direction follows the reticle for both supported weapons.
        // The native arrow record still supplies gravity during projectile flight.
        bool direct=personal_direct_projectile(record);
        parameters[0x44]=direct?1:0;state->direct_fire=direct?1:0;
        const float launch_speed=bow_speed142(record,field<float>(record,0x6c));
        reinterpret_cast<Launch>(base+0x40e9d0)(launch,reinterpret_cast<void*>(context),reinterpret_cast<void*>(record),parameters,launch_speed);
        if(!reinterpret_cast<Ballistic>(base+0x420050)(launch,aim)){state->shot_error=76;return;}
        float solved_velocity[3];memcpy(solved_velocity,launch+0x50,sizeof(solved_velocity));
        uint32_t accuracy_lease=state->lease_generation;accuracy90::Envelope accuracy{};
        if(!measure_accuracy90(actor,context,record,launch,accuracy)){state->shot_error=105;publish_accuracy90(nullptr,record,6);return;}
        if(state->lease_generation!=accuracy_lease){state->shot_error=106;return;}
#ifdef S2UP_REPLAY185_IO
        const auto rounds_before=field<unsigned>(actor,0x394);
#endif
        if(!reinterpret_cast<Consume>(base+0x1a9290)(reinterpret_cast<void*>(unit))){state->shot_error=73;return;}
        manual_accuracy(reinterpret_cast<void*>(field<uintptr_t>(context,0x9c)),launch,accuracy.half_angle);
        publish_accuracy90(&accuracy,record,0,accuracy_lease);
        state->spread_removed=manual_spread_removed;
        state->conical_shots=static_cast<uint32_t>(cone_shot_total);state->cone_errors=static_cast<uint32_t>(cone_error_total);
        state->cone_half_angle=cone_metrics.half_angle;state->native_spread_horizontal=cone_metrics.horizontal;
        state->native_spread_vertical=cone_metrics.vertical;
        state->launch_delta=0;
        for(unsigned i=0;i<3;++i){
            state->shot_origin[i]=origin[i];state->shot_velocity[i]=field<float>(reinterpret_cast<uintptr_t>(launch),0x50+i*4);
            state->launch_delta=std::max(state->launch_delta,std::abs(state->shot_velocity[i]-solved_velocity[i]));
        }
        unsigned arrow=arrowcam107::no_projectile;
        const auto pool=field<uintptr_t>(context,0xe8);
        friendly_register109(pool,launch,is_bow_projectile(record)?&arrow:nullptr);
        if(arrow!=arrowcam107::no_projectile)arrow_capture107(context,pool,arrow,accuracy_lease);
        // Match the ordinary ranged task: native unit/weapon modifiers determine reload.
        using ReloadDuration=float(__thiscall*)(void*,void*);
        float duration=reinterpret_cast<ReloadDuration>(base+0x3c86e0)(reinterpret_cast<void*>(actor),reinterpret_cast<void*>(record));
        if(!std::isfinite(duration)||duration<0||duration>300){state->shot_error=86;InterlockedExchange(&state->release,1);return;}
        schedule_personal_reload65(reinterpret_cast<NativeReloadSchedule65>(base+0x3ea970),actor,record,duration);
        state->ammo_after=field<float>(unit,0xf78);++state->shots_spawned;state->shot_error=0;
#ifdef S2UP_REPLAY185_IO
        // The animation marker is the shot. The queued camera ray can be
        // many ticks older, and the player may have lowered the weapon.
        replay185::land_fired(actor,unit,env,payload,launch_speed,accuracy.half_angle,
            state->ammo_before,state->ammo_after,state->shot_velocity,duration,record,rounds_before);
#endif
    }__except(EXCEPTION_EXECUTE_HANDLER){state->shot_error=75;InterlockedExchange(&state->release,1);}
}
static bool is_ticket(const uint32_t* payload,void* context){
    // The native vector writer (285970 -> b90390) copies these 12 bytes
    // verbatim. The dispatch routine 2ac0b0 reads the same vector at word 2.
    // An ordinary shot from the same soldier must reach its own handler.
    __try {return context&&field<uintptr_t>(reinterpret_cast<uintptr_t>(context),0)==ticket_environment&&
        payload[0]==ticket_index&&payload[11]==ticket_subject161&&
        !memcmp(payload+1,&personal_packet_angle161,sizeof(float))&&
        !memcmp(payload+2,ticket_origin161,sizeof(ticket_origin161))&&
        !memcmp(payload+12,&ticket_speed161,sizeof(float));}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void coop_trace_shot(const uint32_t* payload, unsigned phase, bool personal) {
    if(!coop_adapter_trace.on()) return;
    coop_trace::Event event{};
    if(!coop_trace_clock(event.tick, event.network)) return;
    __try {
        if(!payload || !payload[11] || (!event.network && payload[11] != possessed)) return;
        const auto actor = uintptr_t(payload[11]);
        const auto formation = field<uintptr_t>(actor, 0x214);
        if(!formation || !actor152::human(base, field<uintptr_t>(actor, 0))) return;
        event.kind = coop_trace::Shot;
        event.value[0] = phase;
        event.value[1] = field<unsigned>(actor, 0x1c8);
        event.value[2] = field<unsigned>(formation, 4);
        event.value[3] = payload[0];
        event.value[4] = personal;
        const float ammo = field<float>(formation, 0xf78);
        event.value[5] = std::isfinite(ammo) && ammo >= 0 && ammo < 100000 ? unsigned(ammo) : UINT_MAX;
        event.value[6] = state->shots_spawned;
        event.value[7] = state->shot_error;
        coop_adapter_trace.write(event);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}
static void __cdecl bow_dispatch(const uint32_t* payload,void* context){
#ifdef S2UP_REPLAY185_IO
    if(replay185::land_ticket(payload,reinterpret_cast<uintptr_t>(context)))return;
#endif
    if(state&&!network_actor_active()&&state->fire_ticket){
        bool owned=false,deliver=false;
        AcquireSRWLockExclusive(&ticket_lock161);
        if((state->fire_ticket==ShotPending161||state->fire_ticket==ShotCanceled161)&&is_ticket(payload,context)){
            owned=true;
            const LONG prior=InterlockedExchange(&state->fire_ticket,ShotDelivering161);
            deliver=prior==ShotPending161&&state->lease_generation==ticket_lease161;
        }
        ReleaseSRWLockExclusive(&ticket_lock161);
        if(owned){
            coop_trace_shot(payload,1,true);
#ifdef S2UP_REPLAY185_IO
            replay185::land_deliver(payload,reinterpret_cast<uintptr_t>(context),deliver);
#else
            if(deliver)begin_weapon(payload,reinterpret_cast<uintptr_t>(context));
            else ++state->shots_canceled;
#endif
            InterlockedExchange(&state->fire_ticket,0);
            return;
        }
    }
    coop_trace_shot(payload,1,false);
    original_bow_dispatch(payload,context);
    coop_trace_shot(payload, 2, false);
}
static bool queue_bow(uintptr_t){
    alignas(16) unsigned char context[16]{},goal[24]{},packet[QUEUE_CAPACITY+4]{};
    __try {
        uintptr_t record=bow_record(unit);if(!record){state->shot_error=80;return false;}
        if(field<float>(unit,0xf78)<1){state->shot_error=73;return false;}
        uintptr_t db=database(environment);if(!db)return false;
        unsigned count=field<unsigned>(db,8);uintptr_t array=field<uintptr_t>(db,0xc);
        if(!array||count>4096){state->shot_error=81;return false;}
        unsigned index=0;for(;index<count&&field<uintptr_t>(array,index*4)!=record;++index){}
        if(index==count){state->shot_error=81;return false;}
        ViewRay ray{};if(!read_aim_frame(ray)){state->shot_error=94;return false;}
        float origin[3],aim[3];for(unsigned i=0;i<3;++i)origin[i]=ray.origin[i]+ray.direction[i]*0.4f;
        crosshair_target(ray,aim,personal_direct_projectile(record)?6000.0f:80.0f);
        for(unsigned i=0;i<3;++i)if(!std::isfinite(origin[i])||!std::isfinite(aim[i]))return false;
        reinterpret_cast<NativePoint>(base+0x3511d0)(goal,aim);
        uint32_t key=field<uint32_t>(base,0x1931ee8);unsigned flags=0;
        uintptr_t native_queue=field<uintptr_t>(environment,0x28048);
        if(!native_queue||!descriptor_flags(key,flags)){state->shot_error=82;return false;}
        reinterpret_cast<ContextConstructor>(base+0x1cc200)(context,packet,key,flags);
        reinterpret_cast<WriteUInt>(base+0x285a00)(context,index);
        reinterpret_cast<WriteFloat>(base+0x285a20)(context,personal_packet_angle161);
        reinterpret_cast<WriteObject>(base+0x285970)(context,origin);
        reinterpret_cast<WriteObject>(base+0x361a10)(context,goal);
        reinterpret_cast<WriteObject>(base+0x285b30)(context,reinterpret_cast<void*>(possessed));
        const float packet_speed=field<float>(record,0x6c);
        reinterpret_cast<WriteFloat>(base+0x285a20)(context,packet_speed);
        reinterpret_cast<NativeCleanup>(base+0x1d0d40)(context);
        uint32_t size=field<uint32_t>(reinterpret_cast<uintptr_t>(packet),QUEUE_CAPACITY);
        auto& used=field<uint32_t>(native_queue+4,QUEUE_CAPACITY);
        if(!valid_packet(packet,size,key)||used>QUEUE_CAPACITY||size>QUEUE_CAPACITY-used){state->shot_error=83;return false;}
        const auto common=possession_lease.identity.common;
        if(!common)return false;
        const auto actor_id=field<uint32_t>(possessed,0x1c8),unit_id=field<uint32_t>(unit,4);
        const auto tick=field<unsigned>(common,0x50),lease=possession_lease.generation;
        AcquireSRWLockExclusive(&ticket_lock161);
        bool published=false,appended=false;
        __try {
        if(state->fire_ticket||state->mode!=POSSESSED||state->release||!possession_lease.active||
           state->lease_generation!=lease||possession_lease.identity.actor!=possessed)return false;
        ticket_actor=actor_id;ticket_unit=unit_id;ticket_index=index;ticket_environment=environment;
        ticket_subject161=possessed;ticket_common161=common;ticket_queue161=native_queue;
        ticket_tick161=tick;ticket_lease161=lease;ticket_speed161=packet_speed;
        memcpy(ticket_origin161,origin,sizeof(ticket_origin161));
        state->shot_actor=ticket_actor;state->shot_unit=ticket_unit;state->shot_index=index;state->shot_packet_size=size;
        for(unsigned i=0;i<3;++i)state->shot_target[i]=aim[i];
        InterlockedExchange(&state->fire_ticket,ShotPending161);
        published=true;
        appended=append_packet(reinterpret_cast<unsigned char*>(native_queue+4),used,packet,size,key);
        }__finally{
            if(published&&!appended)InterlockedExchange(&state->fire_ticket,0);
            ReleaseSRWLockExclusive(&ticket_lock161);
        }
        if(!appended){state->shot_error=83;return false;}
        ++state->shots_queued;state->shot_origin_thread=GetCurrentThreadId();state->shot_error=0;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){state->shot_error=85;InterlockedExchange(&state->release,1);return false;}
}
static bool foot_fire_ready171(uintptr_t actor);
static void process_bow(uintptr_t camera){
    if(!enabled||state->stop||state->release||state->mode!=POSSESSED||!state->fire_request)return;
    const auto pending=pending_release171();
    if(!weapon_ready_held()){take_request171(pending);++state->shots_blocked;return;}
    if(!camera_owned(camera)||GetCurrentThreadId()!=state->window_thread)return;
    // Paused battles have no actor motion frames. A paused click is discarded.
    if(GetTickCount64()-state->last_motion_tick>250){take_request171(pending);return;}
    if(state->fire_ticket||state->weapon_phase||field<float>(possessed,0x390)>0){take_request171(pending);return;}
    // Keep an early LMB click pending until RMB's native draw transition ends.
    // Releasing RMB above cancels it without consuming ammo or spawning an arrow.
    uintptr_t record=bow_record(unit);
    bool from_type=false;
    const auto kind=native_personal_kind(record,&from_type);
    if(pending.serial&&kind!=PersonalWeaponKind::Bow){take_request171(pending);return;}
    if(!weapon_mounted()&&kind==PersonalWeaponKind::Firearm&&!revolver_record65(record)){
        if(!foot_fire_ready171(possessed)){
            // Preserve an early click through a raise, never across a sprint
            // or a lost hold. The held-input and reload checks above still apply.
            if(state->aim_pose==1||((state->input&RUN)&&!equipment_crouched81()))take_request171(pending);
            return;
        }
    }else if((weapon_mounted()||kind==PersonalWeaponKind::Bow||from_type)&&state->aim_pose!=1)return;
    if(InterlockedCompareExchange(&fire_busy,1,0))return;
    __try {
        if(take_request171(pending)&&followed(possessed,false)&&selected_possessed_group()){
            if(bow_bind142(record,weapon_mounted(),pending))queue_bow(camera);
            else {state->shot_error=106;++state->shots_canceled;} // No unbound full-power bow shot.
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){state->shot_error=85;InterlockedExchange(&state->release,1);}
    InterlockedExchange(&fire_busy,0);
}
static void create_dispersion_hook(){
    const unsigned char dispersion_signature[]={0x83,0xec,0x0c,0x56,0x57,0x8b,0x7c,0x24,0x18};
    require(memcmp(reinterpret_cast<void*>(base+0x4272e0),dispersion_signature,sizeof(dispersion_signature))==0,"Projectile dispersion signature differs");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x4272e0),reinterpret_cast<void*>(&dispersion_hook),reinterpret_cast<void**>(&original_dispersion))==MH_OK,"Manual dispersion hook failed");
}
