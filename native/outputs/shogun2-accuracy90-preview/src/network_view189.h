#pragma once

// A presentation offset relative to this frame's real eye. Only the window
// thread uses it. It never writes actor motion, yaw, orders, or the shared world.
namespace network_view189 {
struct Lead {
    uintptr_t body{};
    unsigned cohort{},generation{},tick{},intent{},epoch{};
    uint64_t frame_ms{},tick_ms{},changed_ms{};
    float x{},z{},from_x{},from_z{},eye_x{},eye_z{},horizon{};
    bool pending{},braking{},shoulder{};

    bool sample(uintptr_t actor,unsigned group,unsigned lease,unsigned world_epoch,
                unsigned now_tick,uint64_t now,const float* eye,unsigned keys,unsigned echo,
                Intent direction,float pace,bool mounted,bool third,float step,unsigned delay,
                unsigned short bearing,float vx,float vz){
        if(!std::isfinite(eye[0])||!std::isfinite(eye[2])||
           !std::isfinite(direction.x)||!std::isfinite(direction.z)||
           !std::isfinite(vx)||!std::isfinite(vz)||!std::isfinite(pace)||pace<0){
            *this={};return false;
        }
        const bool same=actor==body&&group==cohort&&lease==generation&&world_epoch==epoch;
        // Stay suspended for the whole stalled tick. Discarding its identity
        // would re-arm the old key on each subsequent camera callback.
        if(same&&now_tick==tick&&now>=tick_ms&&now-tick_ms>200){
            intent=0;pending=braking=false;x=z=0;frame_ms=now;
            eye_x=eye[0];eye_z=eye[2];return false;
        }
        if(!same||third!=shoulder||now_tick<tick||now<frame_ms||now-frame_ms>250){
            *this={};body=actor;cohort=group;generation=lease;epoch=world_epoch;
            shoulder=third;tick=now_tick;tick_ms=frame_ms=now;
            eye_x=eye[0];eye_z=eye[2];
        }
        if(tick!=now_tick){tick=now_tick;tick_ms=now;}
        const auto dt=std::min<uint64_t>(now-frame_ms,40);
        const float travel_x=eye[0]-eye_x,travel_z=eye[2]-eye_z;
        frame_ms=now;eye_x=eye[0];eye_z=eye[2];
        const bool moving=manual_translation173(keys,mounted);
        const bool turning=mounted&&direction.turn!=0;
        const float cap=mounted?.55f:.32f;
        if(keys!=intent){
            // The generic provider may send the same controls repeatedly. Only
            // a new local edge arms feedback; a gap in the echo cannot restart it.
            braking=manual_translation173(intent,mounted)&&!moving&&!turning&&
                    manual_translation173(echo,mounted);
            pending=keys!=echo&&(moving||turning||braking);
            intent=keys;changed_ms=now-dt;from_x=x;from_z=z;
            // The most recently delivered local order gives a better scale
            // than a fixed 130 ms. The amount of lead is still strictly capped.
            horizon=std::clamp(float(delay?delay:6u)*step,.20f,1.20f);
        }
        if(keys==echo)pending=false;
        if(pending&&braking){
            // During a stop the body can still be moving. Take up part of its
            // actual forward travel. Never simulate a reverse step at rest.
            const float velocity=std::hypot(vx,vz);
            if(velocity>.05f&&velocity<100.f){
                const float dx=vx/velocity,dz=vz/velocity;
                const float swept=std::clamp(travel_x*dx+travel_z*dz,0.f,velocity*.001f*float(dt));
                const float taken=std::min(.65f*swept,std::max(0.f,x*dx+z*dz+cap*.45f));
                x-=dx*taken;z-=dz*taken;
            }
        }else if(pending){
            const float progress=std::min(1.f,.001f*float(now-changed_ms)/horizon);
            const float blend=.5f*(std::sqrt(progress)+progress);
            const bool same_gait=mounted&&((keys^echo)&(FORWARD|BACKWARD|RUN))==0;
            const float distance=same_gait?0.f:std::min(pace*horizon*.45f,cap);
            float wanted_x=direction.x*distance,wanted_z=direction.z*distance;
            if(turning){
                // A/D pivots a stationary horse. Translate slightly toward the
                // steering side in the horse's frame, independently of mouse look.
                const auto right=steering_mount(FORWARD,static_cast<unsigned short>(bearing+16384u),.1f,10.f,0);
                const float side=direction.turn>0?.20f:-.20f;
                wanted_x+=right.x*side;wanted_z+=right.z*side;
            }
            const auto range=std::hypot(wanted_x,wanted_z);
            if(range>cap){wanted_x*=cap/range;wanted_z*=cap/range;}
            const float dx=from_x+(wanted_x-from_x)*blend-x,dz=from_z+(wanted_z-from_z)*blend-z;
            const float length=std::hypot(dx,dz);
            if(length>0){
                const float step_limit=std::min(1.f,cap*float(dt)/(130.f*length));
                x+=dx*step_limit;z+=dz*step_limit;
            }
        }else{
            const auto range=std::hypot(x,z);
            if(range>0){
                const float returned=std::min(1.f,cap*float(dt)/(300.f*range));
                x-=x*returned;z-=z*returned;
            }
        }
        const float range=std::hypot(x,z);
        if(range>cap){x*=cap/range;z*=cap/range;}
        if(range<.002f){if(!pending)x=z=0;return false;}
        return true;
    }
};
static Lead lead;

// Only the first Begin can render before its echo. A retry, a dropped seat,
// or losing the session after acknowledgement cannot reopen this window.
struct Entry {
    uintptr_t person{};
    unsigned generation{},epoch{},slot{},first{},cohort{};
    bool closed{};
    bool waiting(const network181::Snapshot& view,const network181::Sender& sent,
                 const PossessionIdentity& id){
        if(person!=id.actor||generation!=sent.generation){
            person=id.actor;generation=sent.generation;epoch=sent.epoch;slot=sent.slot;
            first=sent.first_begin_tick;cohort=view.world.cohort;closed=false;
        }
        if(closed)return false;
        if(!first||view.epoch!=epoch||sent.epoch!=epoch||slot!=sent.slot||
           view.world.cohort!=cohort||view.tick-first>12||first!=sent.first_begin_tick)closed=true;
        for(unsigned i=0;!closed&&i<coop181::seats;++i){
            const auto& p=view.world.players[i];
            if((i==slot&&(p.person||p.lease.generation||p.locomotion))||p.person==id.actor||
               (p.lease.generation&&p.lease.actor==id.actor_id))closed=true;
        }
        return !closed;
    }
};
static Entry entry;

static bool apply(uintptr_t camera,uint64_t now){
    if(!state||GetCurrentThreadId()!=state->window_thread||camera!=possession_lease.identity.camera)return false;
    const auto& id=possession_lease.identity;
    const auto& sent=network181::sender;
    const auto clear=[](){lead={};return false;};
    if(state->release||state->stop||state->mode!=POSSESSED||!id.actor||!id.phase||possessed!=id.actor||!network_actor_active()||
       !sent.have_pose||!sent.begun||sent.generation!=possession_lease.generation||
       sent.slot!=network_slot181||sent.slot>=coop181::seats)return clear();
    const auto view=network181::read();
    const bool early=entry.waiting(view,sent,id);
    const bool mounted=id.mount!=0;
    const auto keys=sent.last_controls;
    const bool steering=mounted&&(keys&(LEFT|RIGHT|TURN_LEFT|TURN_RIGHT));
    if(!manual_translation173(keys,mounted)&&!steering&&!lead.pending&&!lead.intent&&!lead.x&&!lead.z)
        return false;
    if(!network181::sending(view)||view.epoch!=sent.epoch||view.battle.session!=network_session181||
       state->lease_generation!=sent.generation||state->actor_id!=id.actor_id||state->unit_id!=id.unit_id||
       view.world.common!=id.common||view.world.tick!=view.tick||view.world.battle!=id.environment||
       view.world.mask!=sent.mask||view.world.cohort!=view.digest||!sent.nonce||
       view.tick-sent.sent_pose>5||!network_owner181()){
        entry.closed=true;return clear();
    }
    if(!(sent.last_flags&coop181::TimedTravel)||state->aiming||state->aim_pose||
       state->weapon_phase||state->fire_request||state->weapon_reload_remaining>0||
       command_placing100||commander76::pc_wheel||arrow_watch107||deck_arrow_watch107||
       dead_view()||mount_camera_locked154||animation_view_active78||combat_entry_locked126||
       network_in_exchange181()||charge_input_locked146()||native_modal214()||!camera_owned(camera))
        return clear();
    AcquireSRWLockShared(&view_lock152);
    const bool orbit=orbit_held154;
    ReleaseSRWLockShared(&view_lock152);
    if(orbit)return clear();
    const auto body=mounted?id.mount:id.actor;
    // Reuse the exact native holder, person, formation, mount and live-actor
    // checks for a sent pose awaiting its first echo. This local copy cannot
    // grant a lease, produce a command, change an actor, or enter the world.
    coop181::Actor issued{};
    if(early){
        issued.person=id.actor;issued.formation=id.unit;issued.locomotion=body;
        issued.lease={id.actor_id,id.unit_id,sent.generation,id.mount_id,sent.first_begin_tick,
                      mounted&&!id.mount_id};
        issued.yaw=sent.yaw;issued.pose_tick=sent.sent_pose;
    }
    const auto& row=early?issued:view.world.players[sent.slot];
    if(row.person!=id.actor||row.formation!=id.unit||row.locomotion!=body||
       row.lease.generation!=sent.generation||row.lease.actor!=id.actor_id||row.lease.unit!=id.unit_id||
       (row.flags&(coop181::Aim|coop181::HeldCharge))||
       !network_motion181::live(view.world,row,sent.slot)||!root_motion_subject(body,false)||
       field<uintptr_t>(body,0x10)||field<uintptr_t>(body,0x18)||field<uintptr_t>(body,0x688)||
       field<uintptr_t>(id.actor,0x688)||!field<uintptr_t>(body,0x20c)||
       wall_subject97(id.actor)||native_mounted_jump140(body)||native_airborne_subject99(id.actor)||
       charge_native_task146(body)||charge_native_task146(id.actor)||
       native_recovery103(id.actor)||(mounted&&native_recovery103(body)))return clear();
    float walk{},speed{},turn{};
    if(!network_motion181::pace(view.world,row,(keys&RUN)!=0,walk,speed,turn))return clear();
    if(mounted&&mounted_backward95(keys))speed=std::min(speed,20.f/38.f);
    const auto bearing=field<unsigned short>(body,0x64);
    const auto step=network_motion181::step_seconds190();
    if(!std::isfinite(step)||step<.001f||step>.2f)return clear();
    const auto direction=mounted?steering_mount(keys,bearing,step,1.f/step,turn):steering_view(keys,sent.yaw,1.f,1.f);
    const float start[]={field<float>(camera,8),field<float>(camera,0xc),field<float>(camera,0x10)};
    if(!lead.sample(body,view.world.cohort,sent.generation,view.epoch,view.tick,now,start,keys,
                    row.controls,direction,speed,mounted,third_person152!=0,step,row.delivery_ticks,
                    bearing,field<float>(body,0x8c),field<float>(body,0x94)))return false;
    const float end[]={start[0]+lead.x,start[1],start[2]+lead.z};
    const float length=std::hypot(lead.x,lead.z);
    if(!(camera_clearance152(start,end,id.phase)+.0001f>=length)){
        lead.x=lead.z=0;lead.pending=false;return false;
    }
    for(unsigned off:{8u,0x14u}){
        field<float>(camera,off)+=lead.x;
        field<float>(camera,off+8)+=lead.z;
    }
    reinterpret_cast<Cancel>(field<uintptr_t>(field<uintptr_t>(camera,0),0xf4))(reinterpret_cast<void*>(camera));
    return true;
}
static bool preview(uintptr_t camera,uint64_t now){
    __try{return apply(camera,now);}
    __except(EXCEPTION_EXECUTE_HANDLER){lead={};entry.closed=true;return false;}
}
} // namespace network_view189
