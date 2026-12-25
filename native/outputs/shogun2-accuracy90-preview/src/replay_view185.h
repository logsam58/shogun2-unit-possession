#pragma once
#include "replay_eye185.h"

namespace replay185 {
static volatile LONG requested_view{};
static uintptr_t current_world185() noexcept {
    __try{
        const auto root=field<uintptr_t>(base,0x1bc8180);
        return root&&field<uintptr_t>(root,0)==base+0x170d284?field<uintptr_t>(root,0x110):0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static bool playback_env(uintptr_t& env) noexcept {
    env=0;
    __try{
        const auto battle=current_world185();
        if(!battle||!field<unsigned char>(battle,0x28254))return false;
        env=battle;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool replay_mode() noexcept {uintptr_t env{};return playback_env(env);}
static bool view_allowed(uintptr_t env) noexcept {
    __try{
        if(!watching(env)||!enabled||!state||!state->ready||state->stop||
           possessed||state->mode==POSSESSED||native_modal214()||
           field<unsigned char>(env,0x281e8))return false;
        const auto common=field<uintptr_t>(env,8);
        const auto phase=common?field<uintptr_t>(common,0xb4):0;
        const unsigned id=phase?field<unsigned>(phase,0x14):0;
        return id>=5&&id<=8;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static unsigned view_id() noexcept {
    replay147::Exclusive guard;
    return replay147::views.epoch;
}
static void toggle_eye(uintptr_t env,bool off=false) noexcept {
    if(off){InterlockedExchange(&requested_view,0);return;}
    if(!view_allowed(env))return;
    const auto session=LONG(view_id());
    if(session)InterlockedExchange(&requested_view,requested_view==session?0:session);
}
static bool keyboard_eye(HWND window,UINT message,WPARAM key,LPARAM flags) noexcept {
    if((message!=WM_KEYDOWN&&message!=WM_KEYUP)||(key!=VK_F9&&key!=VK_F10&&key!=VK_CAPITAL)||
       !window||window!=input_window||GetForegroundWindow()!=window)return false;
    uintptr_t env{};
    if(!playback_env(env))return false;
    if(message==WM_KEYDOWN&&!(flags&(1L<<30)))toggle_eye(env,key==VK_F10);
    return true;
}
static void observe_eye(uintptr_t env,unsigned actor,unsigned formation,const float* eye,const float* direction,
                        bool sea,bool station) noexcept {
    if(sea||station||!capturing(env))return;
    Event event{};
    if(eye_event185(event,actor,formation,eye,direction,sea,station))record(env,event);
}
static void observe_land(uintptr_t camera) noexcept {
    __try{
        if(!possessed||!possession_lease.active||state->release||state->stop||dead_view()||
           camera!=possession_lease.identity.camera||!camera_owned(camera))return;
        const auto& id=possession_lease.identity;
        const float* eye=reinterpret_cast<const float*>(camera+8);
        const float direction[]{eye[3]-eye[0],eye[4]-eye[1],eye[5]-eye[2]};
        observe_eye(id.environment,id.actor_id,id.unit_id,eye,direction,false,false);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

struct CameraOverlay185 {
    uintptr_t env{},manager{},camera{};
    land_camera193::Control saved{};
    bool applied{};
};
static CameraOverlay185 overlay;
static bool current_camera(uintptr_t env,uintptr_t camera,uintptr_t& manager,bool require_active=true) noexcept {
    __try{
        if(!env||!camera||field<uintptr_t>(camera,0)!=base+0x15d1a74)return false;
        manager=field<uintptr_t>(env,0x281fc);
        return manager&&field<uintptr_t>(manager,0)==base+0x15d26fc&&
            field<uintptr_t>(manager,0x8cc)==camera&&(!require_active||field<uintptr_t>(manager,0x8e0)==camera);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool current_skin_view185(const SkinView185& v,Event& owner) noexcept {
    uintptr_t manager{};
    if(!v.env||!v.session||unsigned(requested_view)!=v.session||current_world185()!=v.env||
       !view_allowed(v.env)||!current_camera(v.env,v.camera,manager)||manager!=v.manager||
       memcmp(reinterpret_cast<const void*>(v.camera+8),v.eye,sizeof v.eye)||
       !TryAcquireSRWLockShared(&replay147::lock))return false;
    const auto& track=replay147::views;
    const auto& current=track.current;
    const bool ok=!replay147::playback_failed&&track.env==v.env&&track.epoch==v.session&&
        current.tick==v.frame.tick&&current.actor==v.frame.actor&&current.unit==v.frame.unit&&
        current.kind==v.frame.kind&&!current.facing;
    if(ok)owner=replay147::recorded_owner;
    ReleaseSRWLockShared(&replay147::lock);
    return ok;
}
// This runs on the overhead camera's own update, before native movement and
// terrain limits. A retired or substituted camera never receives old values.
static void before_overhead(uintptr_t camera) noexcept {
    if(!overlay.applied)return;
    const auto env=current_world185();
    if(!env||env!=overlay.env){close_skin_view185();overlay.applied=false;return;}
    if(camera!=overlay.camera)return;
    close_skin_view185();
    overlay.applied=false;
    uintptr_t manager{};
    if(!current_camera(env,camera,manager,false)||manager!=overlay.manager)return;
    __try{
        // A new view can take +8e0 before the old overhead's final update.
        // Restore the manager's own +8cc camera only while our pose is
        // still there. Never push old values into a reused object.
        if(overlay.saved.camera_applied&&(!field<unsigned char>(env,0x28254)||
           field<uintptr_t>(manager,0x8e0)!=camera)){
            const auto pose=land_camera193::read_pose(camera);
            if(std::memcmp(&pose,&overlay.saved.shown,sizeof pose))return;
        }
        land_camera193::restore_numeric(overlay.saved,camera);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&requested_view,0);}
}
static bool project_eye185(uintptr_t env,uintptr_t manager,uintptr_t camera,const EyePose185& p) noexcept {
    __try{
        auto& c=overlay.saved;
        c.saved=land_camera193::read_pose(camera);
        if(!land_camera193::finite_pose(c.saved))return false;
        c.saved_height=field<float>(camera,0x180);
        std::memcpy(c.saved_render,reinterpret_cast<const void*>(camera+0x184),sizeof c.saved_render);
        c.camera_applied=false;
        overlay.camera=camera;overlay.manager=manager;overlay.env=env;overlay.applied=true;
        land_camera193::lens182(c,camera,true);
        std::memcpy(reinterpret_cast<void*>(camera+8),p.eye,12);
        std::memcpy(reinterpret_cast<void*>(camera+0x14),p.target,12);
        std::memcpy(reinterpret_cast<void*>(camera+0x58),p.up,12);
        for(unsigned offset:{0x184u,0x190u})std::memcpy(reinterpret_cast<void*>(camera+offset),p.eye,12);
        for(unsigned offset:{0x19cu,0x1a8u})std::memcpy(reinterpret_cast<void*>(camera+offset),p.target,12);
        reinterpret_cast<void(__thiscall*)(void*)>(base+0x134fe50)(reinterpret_cast<void*>(camera));
        c.shown=land_camera193::read_pose(camera);
        c.camera_applied=true;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){before_overhead(camera);InterlockedExchange(&requested_view,0);return false;}
}
static bool after_overhead(uintptr_t camera,float) noexcept {
    const auto requested=unsigned(requested_view);
    if(!requested||!camera)return false;
    uintptr_t env{},manager{};
    if(!playback_env(env)||!view_allowed(env)||!current_camera(env,camera,manager))return false;
    replay147::ViewTrack185 track{};
    {
        replay147::Exclusive guard;
        track=replay147::views;
    }
    if(track.env!=env||requested!=track.epoch||!track.current.tick||track.current.kind!=Kind::land_eye185)return false;
    // Native 3290a0 forwards two floats but its base update consumes only
    // the first. Derive smoothing from observed simulation ticks instead.
    const auto elapsed=GetTickCount64()-track.tick_time;
    const float blend=float(elapsed)/float(std::clamp<unsigned>(track.interval_ms,10,250));
    EyePose185 pose{};
    if(!eye_pose185(track.previous,track.current,blend,pose))return false;
    if(!project_eye185(env,manager,camera,pose))return false;
    if(!track.current.facing){
        SkinView185 v{env,camera,manager,requested,track.current};
        std::memcpy(v.eye,pose.eye,sizeof v.eye);
        open_skin_view185(v);
    }
    return true;
}
}
