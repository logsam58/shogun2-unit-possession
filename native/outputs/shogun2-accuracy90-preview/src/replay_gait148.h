#pragma once
static void classify_native_gait203(void* object,unsigned gait,bool moving){
    field<unsigned>(reinterpret_cast<uintptr_t>(object),0x244)=gait;
    reinterpret_cast<UnitTick130>(base+0x3e4850)(object);
    if(moving)reinterpret_cast<UnitTick130>(base+0x3e44f0)(object);
}
static uint32_t gait_proof148(uintptr_t actor){
    uint32_t result=2166136261u;
    for(unsigned offset:{0x1ac,0x1d4,0x1f0,0x244})
        result=(result^field<uint32_t>(actor,offset))*16777619u;
    return result?result:1;
}
static void record_gait148(uintptr_t actor,exactreplay147::Kind kind,unsigned target,unsigned source=0,
                           uint32_t proof=0,exactreplay147::Boundary boundary=exactreplay147::Boundary::none,
                           uint16_t argument=0) noexcept {
    const auto scope=replay147::actor_scope;
    if(scope.actor!=actor||!scope.occurrence||
       (possession_lease.identity.mount&&possession_lease.identity.mount!=actor))return;
    exactreplay147::Event event{};
    event.kind=kind;
    event.boundary=boundary;
    event.target=target;
    event.source=source;
    event.proof=proof;
    event.occurrence=scope.occurrence;
    event.facing=argument;
    replay147::record_action(actor,event,unit);
}
static void change_foot_gait148(void* object,unsigned mode,bool manual_sneak=false){
    const auto actor=reinterpret_cast<uintptr_t>(object);
    const auto before=field<unsigned>(actor,0x1f0);
    if(before!=mode)record_gait148(actor,exactreplay147::Kind::gait_mode,mode,before,0,
        exactreplay147::Boundary::none,manual_sneak&&mode==concealed_stance?1:0);
    original_change(object,mode,1,0);
}
// A stationary crouch clears horizontal inertia before submitting intent. A
// replay must do this at the same boundary without disturbing vertical motion.
static constexpr unsigned horizontal185[]={0x70,0x78,0x8c,0x94,0xd8,0xe0};
static void stop_horizontal_motion185(uintptr_t actor){
    const bool recording=replay147::actor_scope.actor==actor&&replay147::actor_scope.occurrence;
    const auto before=recording?replay147::motion_proof(actor):0;
    for(auto offset:horizontal185)field<float>(actor,offset)=0;
    if(recording)record_gait148(actor,exactreplay147::Kind::gait_stop185,before,0,
        replay147::motion_proof(actor),exactreplay147::Boundary::before_motion);
}
#if defined(S2UP_REPLAY_MEMBER185)
static void record_stance185(unsigned previous,unsigned mode){
    const auto actor=locomotion_actor();
    if(!possessed||!actor||actor!=replay147::actor_scope.actor||!replay147::actor_scope.occurrence)return;
    const auto passenger=actor==possessed?0:field<uint32_t>(possessed,0x1c8);
    record_gait148(actor,exactreplay147::Kind::gait_stance185,mode,previous,passenger,
                   exactreplay147::Boundary::before_motion,1);
}
static bool play_stance185(uintptr_t actor,uintptr_t rider,const exactreplay147::Event& event){
    const bool mounted=rider!=0;
    const auto person=mounted?rider:actor;
    if(event.boundary!=exactreplay147::Boundary::before_motion||!original_change||
       field<unsigned>(person,0x1f0)!=event.source||!personal_weapon_mode(event.source,mounted)||
       field<uintptr_t>(person,0x18)||field<uintptr_t>(person,0x688))return false;
    if(mounted&&(field<uint32_t>(person,0x1c8)!=event.proof||native_mount_clip154(person)||
                 native_mounted_jump140(actor)))return false;
    const bool kneel=!mounted&&event.target==equipment81::lower_mode(false,true);
    if(kneel){
        for(unsigned id:{106u,127u,132u,138u})if(!valid_weapon_clip(person,id))return false;
    }else if(event.target!=personal_lower_mode(mounted)&&event.target!=meleedisplay137::ready(mounted))return false;
    const auto prior=own_weapon_call;
    own_weapon_call=1;
    __try{
        auto object=reinterpret_cast<void*>(person);
        if(event.facing)reinterpret_cast<RangedAction>(base+0x3ca920)(object);
        original_change(object,event.target,0,0);
    }__finally{own_weapon_call=prior;}
    return true;
}
static bool play_root_gait185(uintptr_t actor,uintptr_t rider,const exactreplay147::Event& event){
    const auto id=event.target;
    const bool horse=event.kind==exactreplay147::Kind::gait_horse185;
    if(horse){
        if(!rider||rider==actor||field<uint32_t>(rider,0x1c8)!=event.source||
           (!horse_stop_clip95(id)&&id!=horse_step_backward95)||
           native_mount_clip154(rider)||native_mounted_jump140(actor))return false;
    }else if(rider||id<110||id>113)return false;
    const auto clip=locomotion_clip62(actor,id);
    if(!clip||(!horse&&!combat_step_has_travel(clip,id)))return false;
    const auto active=field<uintptr_t>(actor,0x474);
    void* object=reinterpret_cast<void*>(actor);
    if(event.facing){
        if(active||!original_play||(horse&&id==horse_step_backward95&&
            (!locomotion_root_clip95(clip)||!(horse_forward_velocity96(actor)<.01f))))return false;
        original_play(object,id,0,0,1.f);
        return field<uintptr_t>(actor,0x474)==clip&&field<unsigned>(actor,0x1d4)==id;
    }
    if(active!=clip||field<unsigned>(actor,0x1d4)!=id)return false;
    if(horse)reinterpret_cast<UnitTick130>(base+0x3dd9b0)(object);
    else if(original_animation_stop82)original_animation_stop82(object);
    else return false;
    return field<uintptr_t>(actor,0x474)!=clip;
}
#endif
static bool replay_foot_mode187(uintptr_t actor,const exactreplay147::Event& event,unsigned mode){
    if(mode==event.source)return true;
    // The live weapon hook normalizes squad requests. Replay has no live
    // possession and receives the original request. Only admit those exact
    // one-way aliases on this recorded, unpaired infantryman's return to gait.
    if((event.target!=0&&event.target!=concealed_stance)||event.boundary!=exactreplay147::Boundary::none||
       field<uintptr_t>(actor,0x474)||field<unsigned char>(actor,0x488)||field<unsigned char>(actor,0x489)||
       !(field<float>(actor,0x390)<=0.f)||field<unsigned>(actor,0x1c8)!=event.actor)return false;
    const auto formation=field<uintptr_t>(actor,0x214);
    if(!formation||field<unsigned>(formation,4)!=event.unit)return false;
    if(event.source==meleedisplay137::ready(false)&&meleedisplay137::ready_request(mode,false)){
        if(!field<unsigned char>(formation,0xead)||!valid_weapon_clip(actor,109))return false;
        auto record=reinterpret_cast<uintptr_t>(reinterpret_cast<NativeGet>(base+0x14ad40)(reinterpret_cast<void*>(formation)));
        return native_personal_kind(record)!=PersonalWeaponKind::Unsupported;
    }
    return ((mode==9&&event.source==8)||(mode==15&&event.source==14)||(mode==17&&event.source==16))&&
        unit_projectile152(formation)!=0;
}
#if defined(S2UP_REPLAY_MEMBER185)
// Look ahead without advancing the playback cursor. The native readiness
// switch runs before the gait events and makes its own variation draw.
// Match the same actor call that will later consume the complete triplet.
static bool ready_sequence188(uintptr_t actor,uintptr_t env,unsigned tick,unsigned formation,
                              unsigned serial,unsigned stance,exactreplay147::Event& mode){
    using namespace exactreplay147;
    replay147::Exclusive guard;
    if(replay147::playing_env!=env||unsigned(replay147::playing_tick)!=tick||replay147::playback_failed)return false;
    const auto scope=replay147::actor_scope;
    unsigned occurrence=1;
    if(scope.actor==actor)occurrence=scope.occurrence;
    else for(const auto& row:replay147::actor_calls)if(row.object==actor){occurrence=row.count+1;break;}
    if(!occurrence)return false;
    const auto& batch=replay147::playing;
    unsigned entry=0;
    for(size_t i=0;i<batch.count;++i){
        const auto& e=batch.events[i];
        if(!replay147::has_value(e)||e.unit!=formation||e.actor!=serial||e.tick!=tick||e.occurrence!=occurrence||
           e.boundary!=Boundary::none||stream(e.kind)!=Stream::gait)continue;
        if(!entry){
            if(e.kind!=Kind::gait_cancel_idle||e.facing||!infantry187::ready_entry(e.target))return false;
            entry=e.target;
        }else if(mode.kind!=Kind::gait_mode){
            if(e.kind!=Kind::gait_mode||(e.source!=8&&e.source!=10)||
               (e.target!=0&&e.target!=concealed_stance)||entry!=(stance==4?62u:4u)+unsigned(e.source==10))return false;
            mode=e;
        }else return e.kind==Kind::gait_pose&&e.source==1&&e.proof;
    }
    return false;
}
static unsigned replay_ready_request188(uintptr_t actor,unsigned request) noexcept {
    if(!replay147::playing_tick||!actor||actor==possessed)return request;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!env||!formation||!field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248)||
           field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x210)||field<uintptr_t>(actor,0x688)||
           field<uintptr_t>(actor,0x474))return request;
        const auto stance=field<unsigned>(actor,0x1f0);
        if(stance!=0&&stance!=4)return request;
        exactreplay147::Event mode{};
        if(!ready_sequence188(actor,env,field<unsigned>(env,0x282bc),field<unsigned>(formation,4),
                              field<unsigned>(actor,0x1c8),stance,mode)||mode.source==request)return request;
        uintptr_t rider=0;
        if(!replay147::member185(actor,formation,env,&rider)||rider||
           !valid_weapon_clip(actor,(stance==4?62u:4u)+unsigned(mode.source==10))||
           !replay_foot_mode187(actor,mode,request))return request;
        return mode.source;
    }__except(EXCEPTION_EXECUTE_HANDLER){return request;}
}
#endif
static bool apply_gait148(void* object,const exactreplay147::Event& event){
    using exactreplay147::Kind;
    const auto actor=reinterpret_cast<uintptr_t>(object);
    if(field<uintptr_t>(actor,0x18)||field<uintptr_t>(actor,0x688))return false;
    uintptr_t rider=0;
    if(!replay147::member185(actor,field<uintptr_t>(actor,0x214),field<uintptr_t>(actor,0x28),&rider)||
        rider==actor)return false;
    switch(event.kind){
    case Kind::gait_stop185:{
        if(rider||event.boundary!=exactreplay147::Boundary::before_motion||
           replay147::motion_proof(actor)!=event.target)return false;
        uint32_t saved[6]{};
        unsigned i=0;
        for(auto offset:horizontal185){
            saved[i++]=field<uint32_t>(actor,offset);
            field<float>(actor,offset)=0;
        }
        if(replay147::motion_proof(actor)==event.proof)return true;
        i=0;
        for(auto offset:horizontal185)field<uint32_t>(actor,offset)=saved[i++];
        return false;
    }
#if defined(S2UP_REPLAY_MEMBER185)
    case Kind::wall_route185:
        return !rider&&replay_wall185::play_route(actor,event);
    case Kind::gait_stance185:
        return play_stance185(actor,rider,event);
    case Kind::gait_step185: case Kind::gait_horse185:
        return play_root_gait185(actor,rider,event);
#endif
    case Kind::gait_cancel_idle:{
#if defined(S2UP_REPLAY_MEMBER185)
        // Only the recorded, interruptible transition out of aim. The live
        // path never cancels an unrelated clip just because mode 8 is active.
        if(event.facing==2){
            const auto clip=field<uintptr_t>(actor,0x474);
            if(rider||!clip||event.boundary!=exactreplay147::Boundary::none||
               event.source!=equipment81::lower_mode(false,false)||field<unsigned>(actor,0x1f0)!=event.source||
               !event.target||event.target>=0x4a3||field<unsigned>(actor,0x1d4)!=event.target||
               field<unsigned char>(actor,0x488)||field<unsigned char>(actor,0x489)||
               locomotion_clip62(actor,event.target)!=clip||gait_proof148(actor)!=event.proof)return false;
            reinterpret_cast<UnitTick130>(base+0x3dd9b0)(object);
            return !field<uintptr_t>(actor,0x474);
        }
#endif
        if(event.facing&&(!rider||field<uint32_t>(rider,0x1c8)!=event.source||
           field<uintptr_t>(rider,0x18)||field<uintptr_t>(rider,0x688)))return false;
        const auto subject=event.facing?rider:actor;
        const auto clip=field<uintptr_t>(subject,0x474);
        const auto mode=field<unsigned>(subject,0x1f0);
        const bool foot=!rider&&!event.facing&&event.boundary==exactreplay147::Boundary::none&&
            !field<unsigned char>(actor,0x488)&&!field<unsigned char>(actor,0x489)&&field<float>(actor,0x390)<=0.f;
        if(foot&&ready_entry188(actor,mode,clip,event.target)){
            original_animation_stop82(object);
            return !field<uintptr_t>(actor,0x474);
        }
        const bool inherited=foot&&inherited_idle187(actor,mode,clip,event.target);
        if(!clip||(!inherited&&!locomotion_idle204(event.target)&&(rider||!locomotion_stance_idle(mode,event.target)))||
           field<unsigned>(clip,0)!=event.target||
           field<unsigned>(subject,0x1d4)!=event.target||locomotion_clip62(subject,event.target)!=clip)return false;
        reinterpret_cast<UnitTick130>(base+0x3dd9b0)(reinterpret_cast<void*>(subject));
        return !inherited||!field<uintptr_t>(subject,0x474);
    }
    case Kind::gait_mode:{
        const auto combat=meleedisplay137::ready(false);
        if(rider||!original_change||!replay_foot_mode187(actor,event,field<unsigned>(actor,0x1f0))||
           (event.facing&&event.target!=concealed_stance)||
           (event.target!=0&&event.target!=combat&&
            !(event.target==concealed_stance&&(event.facing==1||field<unsigned>(actor,0x1b4)==forest_terrain)&&
              valid_weapon_clip(actor,sneak_cycle))))return false;
        original_change(object,event.target,1,0);
        return true;
    }
    case Kind::gait_pose:{
        if(field<uintptr_t>(actor,0x474))return false;
        const auto pace=field<float>(actor,0x1ac);
        if(!std::isfinite(pace)||pace<0)return false;
        if(event.source==0&&pace>=.01f)return false;
        if(event.source==1&&pace<.01f){
            if(rider)return false;
            const auto planar=planar_speed62(actor);
            if(!std::isfinite(planar)||planar<.01f)return false;
        }
        classify_native_gait203(object,event.target,event.source!=0);
        if(gait_proof148(actor)!=event.proof)return false;
        if(!rider&&event.source&&replay147::playing_tick)
            footclock188::publish(actor,footclock188::replay,unsigned(replay147::playback_epoch));
        return true;
    }
    default:return false;
    }
}
static void replay_gait148(void* object,uint16_t occurrence,exactreplay147::Boundary boundary=exactreplay147::Boundary::none) noexcept {
    using namespace exactreplay147;
    if(!occurrence||!replay147::playing_tick)return;
    const auto actor=reinterpret_cast<uintptr_t>(object);
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!env||!formation||!field<unsigned char>(env,0x28254)||field<uintptr_t>(env,0x28248))return;
        const auto tick=field<uint32_t>(env,0x282bc);
        Event event;
        while(replay147::take(env,tick,field<uint32_t>(formation,4),field<uint32_t>(actor,0x1c8),
                              Stream::gait,boundary,occurrence,event)){
            if(apply_gait148(object,event))continue;
            replay147::fail_playback();
            break;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){replay147::fail_playback();}
}
