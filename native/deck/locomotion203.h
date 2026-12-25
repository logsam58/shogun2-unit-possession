#pragma once
// 366a10 computes the native motion driver AFTER367600. Update the original
// pose classifier only after that result exists, only for our completed intent.
static UnitTick130 original_motion_complete203;
static float planar_speed62(uintptr_t actor){
    return std::hypot(field<float>(actor,0x8c),field<float>(actor,0x94));
}
static __declspec(thread) uintptr_t motion_completed203;
static __declspec(thread) unsigned motion_gait203;
struct HorseInput62 {uintptr_t actor;unsigned lease;bool forward;};
static __declspec(thread) HorseInput62 horse_input62;
// These are stock standing-idle categories, resolved from the pinned engine's
// animation-name table and owned-game fragments. Never cancel arbitrary clips.
static bool locomotion_idle204(unsigned clip){
    return clip==1||clip==60||clip==158||clip==184||clip==210||clip==217||clip==224||clip==589||
        (clip>=141&&clip<=157)||(clip>=178&&clip<=182)||(clip>=205&&clip<=209)||
        (clip>=212&&clip<=216)||(clip>=219&&clip<=223)||(clip>=226&&clip<=230);
}
// Native 3e3f50 uses CROUCH_IDLE_1 through CROUCH_IDLE_5 in this stance.
static constexpr unsigned concealed_stance=5;
static constexpr unsigned sneak_cycle=845;
static constexpr unsigned forest_terrain=0; // Terrain name table initialized by 3bad30.
static bool locomotion_has_static_idle(uintptr_t actor);
static bool foot_aim_exit203(uintptr_t actor,unsigned mode){
    return !possession_lease.identity.mount&&mode==equipment81::lower_mode(false,false)&&
        foot_aim_lower.actor==actor&&foot_aim_lower.lease==possession_lease.generation;
}
static bool formation_free187(uintptr_t actor){
    // Protect a shot between input and the weapon tick, including cooldown
    // when the native reload pose outlives our explicit weapon phase.
    return !equipment_crouched81()&&!state->fire_request&&!state->fire_ticket&&
        field<float>(actor,0x390)<=0.f;
}
namespace footclock188 {
static bool owner(const Step& s,unsigned slot){
    if(slot==solo)return state&&possessed==s.actor&&possession_lease.active&&!possession_lease.identity.mount&&
        possession_lease.generation==s.generation&&state->lease_generation==s.generation&&
        member_owned130(s.actor)&&!state->aiming&&!state->aim_pose&&!state->weapon_phase&&
        formation_free187(s.actor)&&!cheer_active(s.actor)&&!charge_input_locked146();
#ifdef S2_NETWORK_POSE181
    if(slot==replay)return replay147::playing_tick&&unsigned(replay147::playback_epoch)==s.generation&&
        unsigned(replay147::playing_tick)==s.tick&&field<unsigned char>(s.battle,0x28254)&&
        !field<uintptr_t>(s.battle,0x28248);
    if(slot>=peer&&network181::owns_motion(s.actor)){
        coop181::World w{};unsigned index{};
        if(!network181::participant(s.actor,w,index)||index+peer!=slot||w.cohort!=s.cohort||
           w.battle!=s.battle||w.common!=s.common)return false;
        const auto& row=w.players[index];
        return row.person==s.actor&&row.formation==s.formation&&!row.lease.mounted()&&
            row.lease.generation==s.generation&&row.lease.actor==s.serial&&row.lease.unit==s.unit_id&&
            !network_pose181::action_owns_pose187(w,row,index);
    }
#endif
    return false;
}
}
static bool locomotion_ordinary203(uintptr_t actor,bool admit_rider_idle=false,bool completing=false){
    // The horse integrates movement, then its original update attaches the rider.
    // A mounted rider's pose must never be classified as infantry locomotion.
    if(actor!=locomotion_actor()||!member_owned130(actor))return false;
    if(possession_lease.identity.mount){
        const auto rider_mode=field<unsigned>(possessed,0x1f0);
        if(native_mounted_jump140(actor)||(rider_mode!=29&&rider_mode!=30)||
           field<uintptr_t>(possessed,0x688)||(field<uintptr_t>(possessed,0x474)&&
               !(admit_rider_idle&&locomotion_has_static_idle(possessed)))||
           field<unsigned char>(possessed,0x488)||field<unsigned char>(possessed,0x489))return false;
    }
    const auto mode=field<unsigned>(actor,0x1f0);
    const bool formation=!possession_lease.identity.mount&&infantry187::formation_mode(mode);
    if(formation&&!formation_free187(actor))return false;
    // AI ready, aim and reload tasks can outlive their clips. Only admit
    // these extra stances for the controlled actor's own movement callback.
    const bool stepping=formation&&completing&&manual_translation173(unsigned(state->input));
    const bool foot_combat=formation&&mode==meleedisplay137::ready(false);
    return
        (mode<=7||foot_combat||stepping||foot_aim_exit203(actor,mode))&&!field<uintptr_t>(actor,0x18)&&
        !field<uintptr_t>(actor,0x688)&&!field<unsigned char>(actor,0x488)&&!field<unsigned char>(actor,0x489)&&
        !wall_subject97(actor)&&!native_airborne_subject99(actor)&&!native_recovery103(actor)&&
        !charge_input_locked146()&&!charge_native_task146(actor)&&!state->aiming&&!state->aim_pose&&!state->weapon_phase;
}
// Entries verified in the native animation table and owned horse fragment.
static unsigned horse_stop62(unsigned gait){
    switch(gait){
    case 11: return 16; // Walk
    case 29: return 30; // Trot
    case 34: return 35; // Canter
    case 39: return 40; // Gallop
    default: return 0;
    }
}
static constexpr unsigned horse_step_backward95=45; // STEP_BACKWARD in the stock animation-name table.
// The owned step-back animation travels one metre over 38 ticks at 20 Hz.
static constexpr float horse_reverse_pace96=20.f/38.f;
static float horse_forward_velocity96(uintptr_t actor){
    const auto forward=steering_mount(FORWARD,field<unsigned short>(actor,0x64),.125f,8.f,0.f);
    return field<float>(actor,0x8c)*forward.x+field<float>(actor,0x94)*forward.z;
}
static bool horse_braking96(uintptr_t actor){
    const bool leaving_forward=horse_input62.actor==actor&&horse_input62.lease==possession_lease.generation&&horse_input62.forward;
    return leaving_forward||horse_forward_velocity96(actor)>=.01f;
}
static bool horse_stop_clip95(unsigned id){return id==16||id==30||id==35||id==40;}
static uintptr_t locomotion_clip62(uintptr_t actor,unsigned id){
    const auto db=field<uintptr_t>(actor,0x23c);
    const auto clips=db?field<uintptr_t>(db,0xc):0;
    const auto clip=clips?field<uintptr_t>(clips,id*sizeof(uintptr_t)):0;
    return clip&&field<unsigned>(clip,0)==id?clip:0;
}
static bool locomotion_stance_idle(unsigned mode,unsigned id){
    return (mode==concealed_stance&&id>=868&&id<=872)||
           (mode==equipment81::lower_mode(false,false)&&id==90)||
           (mode==meleedisplay137::ready(false)&&id==109);
}
static bool locomotion_has_static_idle(uintptr_t actor){
    const auto clip=field<uintptr_t>(actor,0x474);
    if(!clip)return false;
    const unsigned id=field<unsigned>(clip,0);
    const unsigned mode=field<unsigned>(actor,0x1f0);
    const bool infantry=!possession_lease.identity.mount&&!equipment_crouched81();
    const bool stance_idle=infantry&&locomotion_stance_idle(mode,id);
    return (locomotion_idle204(id)||stance_idle)&&field<unsigned>(actor,0x1d4)==id&&
        locomotion_clip62(actor,id)==clip;
}
static void record_gait148(uintptr_t actor,exactreplay147::Kind kind,unsigned target,unsigned source,
                           uint32_t proof,exactreplay147::Boundary boundary,uint16_t argument) noexcept;
static void release_locomotion_idle(uintptr_t actor,exactreplay147::Boundary boundary=exactreplay147::Boundary::before_motion){
    // A stationary squad can put its ranged member in COMBAT_READY
    // without a preceding player aim. Only its exact rig idle may yield.
    if(!possession_lease.identity.mount&&actor==possessed&&!state->aiming&&!state->aim_pose&&
       !state->weapon_phase&&manual_translation173(unsigned(state->input))&&
       field<unsigned>(actor,0x1f0)==8&&field<unsigned>(actor,0x1d4)==90&&formation_free187(actor)&&
       locomotion_has_static_idle(actor)&&member_owned130(actor))track_foot_lower173(actor);
    if(cheer_active(actor)||!locomotion_ordinary203(actor,true))return;
    const auto stop=reinterpret_cast<UnitTick130>(base+0x3dd9b0);
    if(possession_lease.identity.mount&&locomotion_has_static_idle(possessed)){
        record_gait148(actor,exactreplay147::Kind::gait_cancel_idle,field<unsigned>(possessed,0x1d4),
                       field<unsigned>(possessed,0x1c8),0,boundary,1);
        stop(reinterpret_cast<void*>(possessed));
    }
    if(locomotion_has_static_idle(actor)){
        const auto clip=field<uintptr_t>(actor,0x474);
        record_gait148(actor,exactreplay147::Kind::gait_cancel_idle,field<unsigned>(clip,0),0,0,boundary,0);
        stop(reinterpret_cast<void*>(actor));
    }
}
static bool locomotion_root_clip95(uintptr_t clip){
    // 3f0370 uses the animation's frame count. 3f03d0 adds the
    // frame's root translation from the optional track to native intent.
    if(!clip)return false;
    const auto animation=field<uintptr_t>(clip,4),track=field<uintptr_t>(clip,8);
    if(!animation||!track||!field<uintptr_t>(track,0x34))return false;
    const auto frames=field<unsigned>(animation,0x64);
    return frames>0&&frames<=4096;
}
static bool inherited_idle187(uintptr_t actor,unsigned mode,uintptr_t clip,unsigned id){
    // The group can restore ordinary stance before the ready clip has
    // finished. Require a real stationary animation on this soldier's rig.
    if((mode>7&&!infantry187::formation_mode(mode))||!infantry187::stationary_clip(id)||
       !clip||field<unsigned>(actor,0x1d4)!=id||locomotion_clip62(actor,id)!=clip||
       !valid_weapon_clip(actor,id)||locomotion_root_clip95(clip))return false;
    const auto frames=field<unsigned>(field<uintptr_t>(clip,4),0x64);
    return frames>0&&frames<=4096;
}
// A squad can request readiness again as soon as movement restores the
// walking stance. 3dd9b0 refuses 4 and 5 even while the actor is moving.
// The native stop used for our own combat steps releases the active record
// without rewinding the clock. Only use it for the rig's exact ready entry.
// Mode may already have changed by the time the integrator returns.
static bool ready_entry188(uintptr_t actor,unsigned mode,uintptr_t clip,unsigned id){
    if(!infantry187::ready_entry(id)||!original_animation_stop82||!clip||
       (mode>7&&!infantry187::formation_mode(mode))||field<unsigned>(actor,0x1d4)!=id||
       locomotion_clip62(actor,id)!=clip||!valid_weapon_clip(actor,id))return false;
    const auto frames=field<unsigned>(field<uintptr_t>(clip,4),0x64);
    return frames<=4096&&field<unsigned>(actor,0x1d8)<frames;
}
// This is the possession's step, not a worker's. The native integrator can
// move the next update to another thread. Never replay a stalled step until
// the player changes direction or leaves contact.
struct CombatFootwork {
    uintptr_t actor,clip;
    unsigned lease,id,frame,tick;
    float stalled;
};
static CombatFootwork combat_footwork;
static unsigned combat_step_id(unsigned input){
    if(native_sprint_requested133(input))return 0;
    const int forward=int(bool(input&FORWARD))-int(bool(input&BACKWARD));
    const int right=int(bool(input&RIGHT))-int(bool(input&LEFT));
    // The stock rig supplies four cardinal steps. Keep free movement for
    // diagonals, whose displacement these authored steps cannot reproduce.
    if(forward&&right)return 0;
    if(forward)return forward>0?110u:111u;
    if(right)return right>0?113u:112u;
    return 0;
}
static bool combat_step_has_travel(uintptr_t clip,unsigned id){
    if(!locomotion_root_clip95(clip))return false;
    const auto frames=field<unsigned>(field<uintptr_t>(clip,4),0x64);
    if(frames>120)return false;
    const auto root=field<uintptr_t>(field<uintptr_t>(clip,8),0x34);
    float x=0,z=0;
    for(unsigned i=0;i<frames;++i){
        const float dx=field<float>(root+0x1c*i,0x10),dz=field<float>(root+0x1c*i,0x18);
        if(!std::isfinite(dx)||!std::isfinite(dz))return false;
        x+=dx;z+=dz;
    }
    const float travel=std::hypot(x,z);
    const float in_direction=id==110?z:id==111?-z:id==112?-x:x;
    return in_direction>=.04f&&travel<=4.f;
}
static bool prepare_combat_footwork(uintptr_t actor,unsigned input,float dt=0){
    if(possession_lease.identity.mount||!member_owned130(actor))return false;
    const auto generation=possession_lease.generation;
    const auto active=field<uintptr_t>(actor,0x474);
    const bool owned=combat_footwork.actor==actor&&combat_footwork.lease==generation&&
        active&&active==combat_footwork.clip&&field<unsigned>(actor,0x1d4)==combat_footwork.id;
    const auto id=combat_step_id(input);
    const bool step=id&&!equipment_crouched81()&&!personal_sneak173()&&locomotion_ordinary203(actor)&&combat_step_contact199();
    const bool same=step&&combat_footwork.actor==actor&&combat_footwork.lease==generation&&combat_footwork.id==id;
    if(same&&!combat_footwork.clip)return false;
    if(owned){
        if(same){
            const auto common=possession_lease.identity.common;
            if(!common)return true;
            const unsigned frame=field<unsigned>(actor,0x1d8),tick=field<unsigned>(common,0x50);
            if(frame!=combat_footwork.frame)combat_footwork.stalled=0;
            else if(tick!=combat_footwork.tick&&dt>=.001f&&dt<=.2f)combat_footwork.stalled+=dt;
            combat_footwork.frame=frame;combat_footwork.tick=tick;
            if(combat_footwork.stalled<.25f)return true;
        }
        // Interrupt only our exact clip. A native encounter can take over at
        // any point, including when the player changes direction or sprints.
        if(field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x688))return false;
        if(!original_animation_stop82)return true;
        original_animation_stop82(reinterpret_cast<void*>(actor));
        if(field<uintptr_t>(actor,0x474)==active)return true;
        record_gait148(actor,exactreplay147::Kind::gait_step185,combat_footwork.id,0,0,
                       exactreplay147::Boundary::before_motion,0);
        if(same){combat_footwork.clip=0;return false;}
    }
    combat_footwork={};
    if(!step||!original_play)return false;
    release_locomotion_idle(actor);
    if(field<uintptr_t>(actor,0x474))return false;
    const auto clip=locomotion_clip62(actor,id);
    if(!combat_step_has_travel(clip,id))return false;
    // Same native clock and root integration as an ordinary authored step.
    // While live, the caller yields before issuing a manual translation.
    original_play(reinterpret_cast<void*>(actor),id,0,0,1.f);
    if(field<uintptr_t>(actor,0x474)!=clip||field<unsigned>(actor,0x1d4)!=id)return false;
    record_gait148(actor,exactreplay147::Kind::gait_step185,id,0,0,exactreplay147::Boundary::before_motion,1);
    combat_footwork={actor,clip,generation,id};
    return true;
}
static bool horse_root_owns_motion95(uintptr_t actor,unsigned input){
    if(mounted_forward95(input)||!locomotion_ordinary203(actor))return false;
    const auto clip=field<uintptr_t>(actor,0x474);
    if(!clip)return false;
    const auto id=field<unsigned>(clip,0);
    return (id==horse_step_backward95||horse_stop_clip95(id))&&
        field<unsigned>(actor,0x1d4)==id&&locomotion_clip62(actor,id)==clip&&locomotion_root_clip95(clip);
}
static void locomotion_mark203(uintptr_t actor){
    __try{if(locomotion_ordinary203(actor,true,true)){
        motion_completed203=actor;
        const unsigned input=personal_travel_input91(unsigned(state->input),
            walk_only173(),possession_lease.identity.mount!=0);
        motion_gait203=native_sprint_requested133(input)&&reinterpret_cast<UnitRunAllowed>(base+0x15cb80)(reinterpret_cast<void*>(unit))?1u:0u;
    }}__except(EXCEPTION_EXECUTE_HANDLER){motion_completed203=0;}
}
#include "../outputs/shogun2-accuracy90-preview/src/replay_gait148.h"
static void __fastcall motion_complete203(void* object,void*){
    // The online integrator has a separate, shared intent. A camera owner
    // cannot independently stop a horse's clip or record a local replay.
    if(network_actor_active()||network181::online){network_motion181::complete187(object,original_motion_complete203);return;}
    const auto native_actor=reinterpret_cast<uintptr_t>(object);
    if(!possession_lease.active||native_actor!=locomotion_actor()){
        if(!replay147::actor_in_playback(native_actor)){original_motion_complete203(object);return;}
        const auto previous=replay147::actor_scope;
        const auto occurrence=replay147::clock_actor(native_actor,true);
        replay147::actor_scope={native_actor,occurrence};
        __try{
            original_motion_complete203(object);
            replay_gait148(object,occurrence);
        }__finally{replay147::actor_scope=previous;}
        return;
    }
    const auto prior_scope=replay147::actor_scope;
    replay147::actor_scope={native_actor,replay147::clock_actor(native_actor,false)};
    const auto saved=motion_completed203;const auto saved_gait=motion_gait203;motion_completed203=0;
    InterlockedIncrement(&motion_callback_depth);
    __try{
        const auto actor=reinterpret_cast<uintptr_t>(object);
        unsigned stop_clip=0;
        __try{
            if(possession_lease.identity.mount&&original_play&&locomotion_ordinary203(actor)){
                const auto lease=possession_lease.generation;
                const bool forward=mounted_forward95(unsigned(state->input));
                const bool released=horse_input62.actor==actor&&horse_input62.lease==lease&&
                    horse_input62.forward&&!forward;
                horse_input62={actor,lease,forward};
                if(released&&!field<uintptr_t>(actor,0x474)){
                    const auto speed=planar_speed62(actor);
                    if(std::isfinite(speed)&&speed>=.01f)stop_clip=horse_stop62(field<unsigned>(actor,0x1d4));
                }
            }else horse_input62={};
        }__except(EXCEPTION_EXECUTE_HANDLER){horse_input62={};stop_clip=0;}
        original_motion_complete203(object);
        __try{if(motion_completed203==actor&&locomotion_ordinary203(actor,true,true)){
            const auto input=unsigned(state->input);
            const bool mounted=possession_lease.identity.mount!=0;
            const bool translating=bool(input&FORWARD)!=bool(input&BACKWARD)||
                (!mounted&&(bool(input&LEFT)!=bool(input&RIGHT)));
            const float turn=field<float>(actor,0x158);
            const float speed=field<float>(actor,0x1ac);
            if(!std::isfinite(speed)||speed<0)return;
            // The native driver can project sideways travel to zero. Use the
            // measured planar velocity only to admit the native infantry gait.
            const float planar=!mounted&&translating?planar_speed62(actor):0.f;
            const bool moving=speed>=.01f||(std::isfinite(planar)&&planar>=.01f);
            const bool concealed_outside_forest=!mounted&&!equipment_crouched81()&&
                field<unsigned>(actor,0x1f0)==concealed_stance&&field<unsigned>(actor,0x1b4)!=forest_terrain&&!personal_sneak173();
            const bool manual_travel=moving&&translating;
            const bool formation=!mounted&&infantry187::formation_mode(field<unsigned>(actor,0x1f0));
            if(formation&&(!manual_travel||!original_change||cheer_active(actor)))return;
            if(!mounted&&(formation||field<uintptr_t>(actor,0x474))){
                melee60::Request melee;
                if(melee_request(melee))return;
            }
            if(translating||(std::isfinite(turn)&&turn!=0.f)||moving||concealed_outside_forest)
                release_locomotion_idle(actor,exactreplay147::Boundary::none);
            if(!locomotion_ordinary203(actor,false,true))return;
            const auto mode=field<unsigned>(actor,0x1f0);
            const bool lowered_on_foot=foot_aim_exit203(actor,mode);
            if(lowered_on_foot&&(!moving||!translating||!original_change))return;
            auto clip=field<uintptr_t>(actor,0x474);
            if(clip){
                // Horse braking and the weapon-lowering handoff still use
                // the original movement and ownership checks.
                const unsigned id=field<unsigned>(clip,0);
                const bool horse_transition=possession_lease.identity.mount&&
                    (horse_stop_clip95(id)||id==horse_step_backward95);
                const bool lowering=lowered_on_foot&&foot_aim_lower.clip==clip;
                const bool unowned=!mounted&&manual_travel&&formation_free187(actor)&&!cheer_active(actor);
                const bool entry=unowned&&ready_entry188(actor,mode,clip,id);
                const bool idle=entry||(unowned&&(inherited_idle187(actor,mode,clip,id)||
                    (formation&&locomotion_idle204(id)&&!locomotion_root_clip95(clip))));
                if(!moving||(!horse_transition&&!lowering&&!idle)||
                   (horse_transition&&!mounted_forward95(input))||
                   field<unsigned>(actor,0x1d4)!=id||locomotion_clip62(actor,id)!=clip)return;
                const auto lowered_proof=lowering&&replay147::actor_scope.occurrence?gait_proof148(actor):0;
                if(entry)original_animation_stop82(object);
                else reinterpret_cast<UnitTick130>(base+0x3dd9b0)(object);
                if(field<uintptr_t>(actor,0x474))return;
                if(horse_transition)record_gait148(actor,exactreplay147::Kind::gait_horse185,id,
                    field<unsigned>(possessed,0x1c8));
                else if(idle)record_gait148(actor,exactreplay147::Kind::gait_cancel_idle,id);
                else if(lowered_proof&&id&&id<0x4a3)
                    record_gait148(actor,exactreplay147::Kind::gait_cancel_idle,id,mode,lowered_proof,
                                   exactreplay147::Boundary::none,2);
            }
            if(stop_clip&&!mounted_forward95(input)&&locomotion_clip62(actor,stop_clip)){
                // Start at input release, while the native movement step can
                // still be braking. Use the gait from before deceleration,
                // then let the native clip player blend and complete it.
                original_play(object,stop_clip,0,0,1.f);
                if(field<uintptr_t>(actor,0x474)==locomotion_clip62(actor,stop_clip)&&
                   field<unsigned>(actor,0x1d4)==stop_clip)
                    record_gait148(actor,exactreplay147::Kind::gait_horse185,stop_clip,
                        field<unsigned>(possessed,0x1c8),0,exactreplay147::Boundary::none,1);
                if(field<uintptr_t>(actor,0x474))return;
            }
            if(possession_lease.identity.mount&&mounted_backward95(input)&&original_play&&
               horse_forward_velocity96(actor)<.01f&&
               locomotion_root_clip95(locomotion_clip62(actor,horse_step_backward95))){
                original_play(object,horse_step_backward95,0,0,1.f);
                if(field<uintptr_t>(actor,0x474)==locomotion_clip62(actor,horse_step_backward95)&&
                   field<unsigned>(actor,0x1d4)==horse_step_backward95)
                    record_gait148(actor,exactreplay147::Kind::gait_horse185,horse_step_backward95,
                        field<unsigned>(possessed,0x1c8),0,exactreplay147::Boundary::none,1);
                if(field<uintptr_t>(actor,0x474))return;
            }
            if(!mounted&&!equipment_crouched81()&&original_change){
                // Mode 5 with walk gait enters the native crouched walk state.
                // Use the actor's terrain and the current rig's own SNEAK clip.
                const bool sneak=manual_travel&&motion_gait203==0&&
                    (field<unsigned>(actor,0x1b4)==forest_terrain||personal_sneak173())&&valid_weapon_clip(actor,sneak_cycle);
                if(sneak&&mode!=concealed_stance)
                    change_foot_gait148(object,concealed_stance,field<unsigned>(actor,0x1b4)!=forest_terrain);
                if(!sneak&&(concealed_outside_forest||(manual_travel&&
                    (formation||mode==concealed_stance))))
                    change_foot_gait148(object,0);
                if(formation&&(field<unsigned>(actor,0x1f0)>7||field<uintptr_t>(actor,0x474)))return;
                if(lowered_on_foot)foot_aim_lower={};
            }
            // 3dd9d0 also requires planner intent+150, which can be zero
            // after integration. Use its pose routines with completed motion.
            classify_native_gait203(object,motion_gait203,moving);
            if(!mounted&&manual_travel)
                footclock188::publish(actor,footclock188::solo,possession_lease.generation);
            if(replay147::actor_scope.occurrence)
                record_gait148(actor,exactreplay147::Kind::gait_pose,motion_gait203,moving?1u:0u,gait_proof148(actor));
        }}__except(EXCEPTION_EXECUTE_HANDLER){}
    }__finally{
        replay147::actor_scope=prior_scope;
        motion_completed203=saved;motion_gait203=saved_gait;
        InterlockedDecrement(&motion_callback_depth);
    }
}
static void create_locomotion203(){
    const unsigned char signature[]={0x83,0xec,0x1c,0x56,0x8b,0xf1,0x57,0x80,0xbe,0x99,1,0,0,0};
    require(!memcmp(reinterpret_cast<void*>(base+0x366a10),signature,sizeof signature),"Native motion completion differs");
    require(MH_CreateHook(reinterpret_cast<void*>(base+0x366a10),reinterpret_cast<void*>(&motion_complete203),reinterpret_cast<void**>(&original_motion_complete203))==MH_OK,"Native motion completion hook failed");
}
