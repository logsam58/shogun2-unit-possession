#include "binding_profiles182.h"
#pragma once
// Versioned public Steam ABI, checked against Valve's Proton SDK162 declarations.
// No Steam SDK binary/header is redistributed and no game Steam DLL is replaced.
#include "input174.h"
#include "device192.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <stdexcept>
#include <type_traits>
#include "steam_recovery169.h"

namespace deck174 {
namespace steam006 {
constexpr int deck_type=remote130::deck_type, joystick_mode=6, trigger_mode=10;
constexpr char interface_name[]="SteamInput006";
#pragma pack(push,1)
// These must remain trivial PODs, like Valve's declarations. Default member
// initializers change x86 MSVC's small-structure return convention.
struct Digital { bool state,active; };
struct Analog { int mode;float x,y;bool active; };
struct MotionData {float qx,qy,qz,qw,ax,ay,az,vx,vy,vz;};
#pragma pack(pop)
static_assert(sizeof(Digital)==2&&sizeof(Analog)==13&&sizeof(MotionData)==40,"SteamInput006 ABI drift");
static_assert(std::is_trivial_v<Digital>&&std::is_trivial_v<Analog>&&std::is_trivial_v<MotionData>,"Steam return types must remain trivial");
struct DigitalSpec {const char* name;int origin;};
inline constexpr DigitalSpec digital[button_count]={
    {"A",333},{"B",334},{"X",335},{"Y",336},{"L1",337},{"R1",338},
    {"L3",360},{"R3",367},{"Up",378},{"Down",379},{"Left",380},{"Right",381},
    {"View",340},{"Menu",339},{"L4",373},{"L5",375},{"R4",374},{"R5",376},
    {"LeftPadTouch",341},{"RightPadTouch",348},{"LeftPadClick",343},{"RightPadClick",350},
    {"LeftStickTouch",365},{"RightStickTouch",372}};
inline constexpr const char* analog[6]={"LeftStick","RightStick","LeftPad","RightPad","L2","R2"};
inline constexpr int analog_origin[6]={359,366,342,349,355,357};
constexpr int left_trigger_soft=355,left_trigger_full=356,right_trigger_soft=357,right_trigger_full=358;
inline bool same_physical_origin(int expected,int actual,bool digital_action){
    if(actual==expected)return true;
    // Steam can return both pull origins for the SAME analog trigger. Keep
    // left/right distinct and keep every digital/stick/pad origin exact.
    return !digital_action&&((expected==left_trigger_soft&&actual==left_trigger_full)||
                      (expected==right_trigger_soft&&actual==right_trigger_full));
}
// Minimal versioned public interface. Explicit placeholders retain unused
// SteamInput006 slots. Typed virtual calls preserve MSVC's member-function
// structure-return ABI; an ordinary function-pointer cast does not.
struct Interface {
    virtual bool Init(bool)=0; // 0
    virtual bool Shutdown()=0;
    virtual bool SetInputActionManifestFilePath(const char*)=0;
    virtual void RunFrame(bool)=0;
    virtual void unused4()=0;
    virtual void unused5()=0;
    virtual int GetConnectedControllers(uint64_t*)=0;
    virtual void unused7()=0;
    virtual void unused8()=0;
    virtual uint64_t GetActionSetHandle(const char*)=0;
    virtual void ActivateActionSet(uint64_t,uint64_t)=0;
    virtual uint64_t GetCurrentActionSet(uint64_t)=0;
    virtual void unused12()=0;
    virtual void unused13()=0;
    virtual void unused14()=0;
    virtual void unused15()=0;
    virtual uint64_t GetDigitalActionHandle(const char*)=0;
    virtual Digital GetDigitalActionData(uint64_t,uint64_t)=0;
    virtual int GetDigitalActionOrigins(uint64_t,uint64_t,uint64_t,int*)=0;
    virtual void unused19()=0;
    virtual uint64_t GetAnalogActionHandle(const char*)=0;
    virtual Analog GetAnalogActionData(uint64_t,uint64_t)=0;
    virtual int GetAnalogActionOrigins(uint64_t,uint64_t,uint64_t,int*)=0;
    virtual const char* GetGlyphPNGForActionOrigin(int,int,uint32_t)=0;
    virtual void unused24()=0;
    virtual void unused25()=0;
    virtual void unused26()=0;
    virtual void unused27()=0;
    virtual void unused28()=0;
    virtual MotionData GetMotionData(uint64_t)=0;
    virtual void unused30()=0;
    virtual void unused31()=0;
    virtual void unused32()=0;
    virtual void unused33()=0;
    virtual void unused34()=0;
    virtual void unused35()=0;
    virtual bool ShowBindingPanel(uint64_t)=0; //36, Valve SteamInput006
    virtual int GetInputTypeForHandle(uint64_t)=0;
    virtual void unused38()=0;
    virtual int GetGamepadIndexForController(uint64_t)=0;
    virtual void unused40()=0;
    virtual void unused41()=0;
    virtual void unused42()=0;
    virtual void unused43()=0;
    virtual void unused44()=0;
    virtual uint32_t GetRemotePlaySessionID(uint64_t)=0;
    virtual void unused46()=0;
    virtual void unused47()=0;
};
struct Api {
    void* self{};
    Interface* methods()const{return static_cast<Interface*>(self);}
    bool init()const{return methods()->Init(true);}
    bool shutdown()const{return methods()->Shutdown();}
    bool manifest(const char* p)const{return methods()->SetInputActionManifestFilePath(p);}
    void run()const{methods()->RunFrame(true);}
    int connected(uint64_t* h)const{return methods()->GetConnectedControllers(h);}
    uint64_t action_set(const char* n)const{return methods()->GetActionSetHandle(n);}
    void activate(uint64_t h,uint64_t a)const{methods()->ActivateActionSet(h,a);}
    uint64_t current(uint64_t h)const{return methods()->GetCurrentActionSet(h);}
    uint64_t digital_handle(const char* n)const{return methods()->GetDigitalActionHandle(n);}
    Digital digital_data(uint64_t h,uint64_t a)const{return methods()->GetDigitalActionData(h,a);}
    int digital_origins(uint64_t h,uint64_t a,uint64_t d,int* o)const{return methods()->GetDigitalActionOrigins(h,a,d,o);}
    uint64_t analog_handle(const char* n)const{return methods()->GetAnalogActionHandle(n);}
    Analog analog_data(uint64_t h,uint64_t a)const{return methods()->GetAnalogActionData(h,a);}
    int analog_origins(uint64_t h,uint64_t a,uint64_t d,int* o)const{return methods()->GetAnalogActionOrigins(h,a,d,o);}
    const char* glyph(int origin)const{return methods()->GetGlyphPNGForActionOrigin(origin,0,2);}
    MotionData motion(uint64_t h)const{return methods()->GetMotionData(h);}
    int type(uint64_t h)const{return methods()->GetInputTypeForHandle(h);}
    int gamepad_index(uint64_t h)const{return methods()->GetGamepadIndexForController(h);}
    bool binding_panel(uint64_t h)const{return methods()->ShowBindingPanel(h);}
    uint32_t remote_session(uint64_t h)const{return methods()->GetRemotePlaySessionID(h);}
};
} // steam006

enum class BackendState : unsigned {Idle,WaitingSteam,NoInterface,UnsupportedEnvironment,
    InitializationFailed,ManifestRejected,WaitingDevice,AmbiguousDevice,RemoteDevice,
    WaitingBindings,Ready,WrongThread,Failed};
inline bool retry_open(BackendState state) {
    return state == BackendState::WaitingSteam || state == BackendState::WaitingDevice ||
           state == BackendState::InitializationFailed || state == BackendState::ManifestRejected;
}
struct BackendInfo {
    bool initialized{},manifest_accepted{},handles_present{};
    int connected_count{},bad_origin_expected{},bad_origin_observed{};
    uint64_t active_physical_buttons{};std::array<int,6> analog_modes{};
};
class SteamBackend {
    steam006::Api api_{};DWORD owner_{};bool initialized_{};
    uint64_t handle_{},action_set_{},sequence_{},epoch_{1};
    std::array<uint64_t,button_count> digital_{};std::array<uint64_t,6> analog_{};
    uint64_t last_sample_{},reassert_after214_{};bool focused214_{};
    std::string manifest_path_;
    bool manifest_pending_{};
    uint64_t inactive_since_{};
    bool manifest_refreshed_{};
    static constexpr uint64_t inactive_delay_us=6000000;

    void reset_inactive() {
        inactive_since_=0;
        manifest_refreshed_=false;
    }
    bool refresh_inactive_bindings(uint64_t now,bool focused,bool any_active) {
        if(!remote_)return false;
        if(!focused||any_active){
            inactive_since_=0;
            return false;
        }
        if(!inactive_since_)inactive_since_=now;
        if(manifest_refreshed_||now-inactive_since_<inactive_delay_us)return false;
        // Recovery of the admitted layout only. Keep the existing SDK owner,
        // session proof and focus guard. Suppress the failed sample regardless
        // of whether Steam accepts the refresh.
        manifest_refreshed_=true;
        if(submit_manifest169()){
            forget_handles();
            ++epoch_;
            api_.run();
            if(fetch_handles()){
                activate169(RecoveryManifest169);
                api_.run();
            }
        }
        reassert_after214_=now+500000;
        return true;
    }
    bool remote_{};
    uint64_t next_session_check_{}, next_manifest_attempt_{};
    uint32_t active_session_{};
    remote130::Sessions sessions_{};

    void refresh_sessions(uint64_t now) {
        if (!remote_ || now < next_session_check_) return;
        sessions_ = remote130::direct_sessions(GetModuleHandleW(L"steam_api.dll"));
        next_session_check_ = now + 250000; // input timestamps use microseconds
    }
    bool accepts(uint32_t session) const {
        return remote_ ? sessions_.contains(session) : session == 0;
    }
    uint64_t rts_refresh_us_{},rts_retry_us_{};
    unsigned rts_misses_{};
    void reset_rts_retry(){
        rts_refresh_us_=rts_retry_us_=0;rts_misses_=0;
    }
    void forget_handles() {
        action_set_=0;digital_={};analog_={};reset_rts_retry();
    }
    // Hold back all unconfirmed local frames. After a short handoff grace
    // period, throttle activation and re-resolve a stale handle twice a second.
    // This never reinitializes the reader or submits another manifest.
    void wait_for_rts(uint64_t now,bool focused){
        state_=BackendState::WaitingBindings;
        if(!focused)return;
        if(!rts_refresh_us_)rts_refresh_us_=now+500000;
        if(now>=rts_refresh_us_){forget_handles();++epoch_;return;}
        if(++rts_misses_>4)rts_retry_us_=now+50000;
    }
    void lose_controller() {
        if(!handle_)return;
        handle_=0;active_session_=0;last_sample_=0;forget_handles();reset_inactive();++epoch_;
    }
    std::string context_set_,context_prefix_;
    Context selected_context_{Context::Inactive};
    BackendState state_{BackendState::Idle};int gamepad_index_{-2};mutable BackendInfo info_{};
    RecoveryTrace169 recovery169_{};
    unsigned recovery_depth169_{};
    void begin_recovery169(uint64_t now,unsigned event,bool focus){
        if(recovery_depth169_++)return;
        InterlockedIncrement(&recovery169_.sequence);MemoryBarrier();
        recovery169_.event=event;recovery169_.sample_us=now;
        recovery169_.sampling_thread=GetCurrentThreadId();
        recovery169_.desired_set=action_set_;recovery169_.desired_valid=action_set_!=0;
        recovery169_.observed_queried=0;recovery169_.activation_reasons=0;recovery169_.availability_queried=0;
        recovery169_.raw_digital_available=0;recovery169_.invalid_digital_origins=0;
        recovery169_.raw_analog_available=recovery169_.valid_analogs=0;
        recovery169_.flags=focus?2u:0u;
    }
    void end_recovery169(){
        if(--recovery_depth169_)return;
        auto& t=recovery169_;t.wall_ms=GetTickCount64();t.owner_thread=owner_;
        t.context=unsigned(selected_context_);t.state=unsigned(state_);
        t.flags=(t.flags&2u)|(initialized_?1u:0u)|(remote_?4u:0u)|(info_.manifest_accepted?8u:0u);
        t.poll_sequence=sequence_;t.epoch=epoch_;t.controller=handle_;t.cached_set=action_set_;
        t.physical_digital=info_.active_physical_buttons;
        t.required_digital=deck182::buttons(selected_context_)&~deck182::optional_buttons(selected_context_);
        t.required_analogs=deck182::analogs(selected_context_);t.handles_present=info_.handles_present;
        for(unsigned i=0;i<6;++i)t.analog_modes[i]=info_.analog_modes[i];
        t.connected_count=info_.connected_count;t.bad_origin_expected=info_.bad_origin_expected;t.bad_origin_observed=info_.bad_origin_observed;
        t.inactive_since=inactive_since_;t.manifest_refreshed=manifest_refreshed_;t.manifest_pending=manifest_pending_;
        MemoryBarrier();InterlockedIncrement(&t.sequence);
    }
    struct RecoveryScope169 {
        SteamBackend& backend;bool owned;
        RecoveryScope169(SteamBackend& b,uint64_t now,unsigned event,bool focus,bool record=true):backend(b),owned(record&&(!b.owner_||b.owner_==GetCurrentThreadId())){
            if(owned)backend.begin_recovery169(now,event,focus);
        }
        ~RecoveryScope169(){if(owned)backend.end_recovery169();}
    };
    bool submit_manifest169(){
        ++recovery169_.manifest_attempts;recovery169_.manifest_wall_ms=GetTickCount64();
        const bool ok=api_.manifest(manifest_path_.c_str());
        recovery169_.manifest_result_valid=1;recovery169_.manifest_result=ok;
        return ok;
    }
    void activate169(unsigned reason){
        ++recovery169_.activation_attempts;recovery169_.activation_reasons|=reason;
        api_.activate(handle_,action_set_);
    }
    bool valid_origins(uint64_t handle,uint64_t action,int expected,bool digital)const {
        int origins[8]{};
        int count=digital?api_.digital_origins(handle,action_set_,action,origins):
            api_.analog_origins(handle,action_set_,action,origins);
        if(count<1||count>8){info_.bad_origin_expected=expected;info_.bad_origin_observed=-1;return false;}
        // Physical controls must be distinct, not a grip aliased to a face key.
        for(int i=0;i<count;++i)if(!steam006::same_physical_origin(expected,origins[i],digital)){
            info_.bad_origin_expected=expected;info_.bad_origin_observed=origins[i];return false;}
        return true;
    }
    bool fetch_handles() {
        if(!action_set_)action_set_=api_.action_set(context_set_.empty()?"DeckHardware174":context_set_.c_str());
        recovery169_.desired_set=action_set_;recovery169_.desired_valid=action_set_!=0;
        bool valid=action_set_!=0;
        const auto used_buttons=deck182::buttons(selected_context_);
        const auto required_buttons=used_buttons&~deck182::optional_buttons(selected_context_);
        for(unsigned i=0;i<button_count;++i){
            const auto mask=uint64_t(1)<<i;
            digital_[i]=(used_buttons&mask)?api_.digital_handle((context_prefix_+steam006::digital[i].name).c_str()):0;
            valid&=!(required_buttons&mask)||digital_[i]!=0;
        }
        for(unsigned i=0;i<6;++i){const bool used=(deck182::analogs(selected_context_)&(1u<<i))!=0;analog_[i]=used?api_.analog_handle((context_prefix_+steam006::analog[i]).c_str()):0;valid&=!used||analog_[i]!=0;}
        return valid;
    }
public:
    const RecoveryTrace169* recovery_probe169()const{return &recovery169_;}
    bool select_context(Context context){
        if(initialized_&&owner_!=GetCurrentThreadId())return false;
        const char* prefix=context==Context::Possession?"Possession_":context==Context::RTS?"RTS_":context==Context::Campaign?"Campaign_":"Menu_";
        const char* name=context==Context::Possession?"Possession181":context==Context::RTS?"RTS181":context==Context::Campaign?"Campaign181":"Menu181";
        RecoveryScope169 trace_scope169(*this,0,RecoverySelect169,focused214_,selected_context_!=context||context_set_!=name);
        selected_context_=context;
        if(context_set_!=name){context_set_=name;context_prefix_=prefix;forget_handles();reset_inactive();++epoch_;last_sample_=0;}
        return true;
    }
    const std::string& context_set()const{return context_set_;}
    BackendState state()const{return state_;}
    BackendInfo info()const{return info_;}
    int emulated_gamepad_index()const{return gamepad_index_;}
    bool initialized()const{return initialized_;}
    const char* glyph_file(int origin)const{return initialized_&&GetCurrentThreadId()==owner_&&info_.manifest_accepted?api_.glyph(origin):nullptr;}
    bool initialize(steam006::Api api,const char* absolute_manifest,bool require_deck=false) {
        if(initialized_||!api.self||!absolute_manifest||!absolute_manifest[0])return false;
        owner_=GetCurrentThreadId();api_=api;info_={};manifest_path_=absolute_manifest;manifest_pending_=false;reset_inactive();
        remote_=device192::streaming();next_session_check_=next_manifest_attempt_=0;sessions_={};
        RecoveryScope169 trace_scope169(*this,0,RecoveryInitialize169,false);
        initialized_=api_.init();
        info_.initialized=initialized_;
        if(!initialized_){state_=BackendState::InitializationFailed;return false;}
        if(require_deck){
            refresh_sessions(0);next_session_check_=0;
            api_.run();uint64_t controllers[16]{};int count=api_.connected(controllers);unsigned decks=0;
            if(count<0||count>16){state_=BackendState::Failed;close();return false;}
            // Discovery can complete on a later RunFrame. Keep this owned Init
            // alive instead of repeatedly shutting it down before data arrives.
            for(int i=0;i<count;++i)
                if(controllers[i]&&api_.type(controllers[i])==steam006::deck_type&&
                   accepts(api_.remote_session(controllers[i])))++decks;
            if(decks!=1){
                state_=decks?BackendState::AmbiguousDevice:BackendState::WaitingDevice;
                // The session and forwarded controller can arrive on different
                // frames during a handoff. Keep the owned reader waiting.
                if(remote_||!count){manifest_pending_=true;return true;}
                close();return false;
            }
        }
        if(!submit_manifest169()){
            state_=BackendState::ManifestRejected;
            if(remote_){manifest_pending_=true;return true;}
            close();return false;
        }
        info_.manifest_accepted=true;
        api_.run();state_=BackendState::WaitingDevice;return true;
    }
    bool open_existing(const char* absolute_manifest,bool require_deck=false) {
        if(!device192::enabled()){
            state_=BackendState::UnsupportedEnvironment;return false;
        }
        HMODULE steam=GetModuleHandleW(L"steam_api.dll");
        if(!steam){state_=BackendState::WaitingSteam;return false;}
        using HandleFn=int(__cdecl*)();using ClientFn=void*(__cdecl*)();
        using GenericFn=void*(__cdecl*)(void*,int,int,const char*);
        auto user=reinterpret_cast<HandleFn>(GetProcAddress(steam,"SteamAPI_GetHSteamUser"));
        auto pipe=reinterpret_cast<HandleFn>(GetProcAddress(steam,"SteamAPI_GetHSteamPipe"));
        auto client=reinterpret_cast<ClientFn>(GetProcAddress(steam,"SteamClient"));
        auto generic=reinterpret_cast<GenericFn>(GetProcAddress(steam,"SteamAPI_ISteamClient_GetISteamGenericInterface"));
        if(!user||!pipe||!client||!generic){state_=BackendState::NoInterface;return false;}
        int u=user(),p=pipe();void* c=client();
        if(!u||!p||!c){state_=BackendState::WaitingSteam;return false;}
        void* iface=generic(c,u,p,steam006::interface_name);
        if(!iface){state_=BackendState::NoInterface;return false;}
        // Inspect before indirect calls. No interface probing by arbitrary indices.
        void** table{};SIZE_T read{};
        if(!ReadProcessMemory(GetCurrentProcess(),iface,&table,sizeof table,&read)||read!=sizeof table||!table){state_=BackendState::NoInterface;return false;}
        void* methods[48]{};
        if(!ReadProcessMemory(GetCurrentProcess(),table,methods,sizeof methods,&read)||read!=sizeof methods){state_=BackendState::NoInterface;return false;}
        for(unsigned i:{0u,1u,2u,3u,6u,9u,10u,11u,16u,17u,18u,20u,21u,22u,23u,29u,37u,39u,45u}) {
            if(i==29&&!context_set_.empty())continue; // Motion is used only by the hardware probe.
            MEMORY_BASIC_INFORMATION info{};
            if(!VirtualQuery(methods[i],&info,sizeof info)||info.State!=MEM_COMMIT||
                (info.Protect&(PAGE_GUARD|PAGE_NOACCESS))||
                !(info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))) {
                state_=BackendState::NoInterface;return false;
            }
        }
        return initialize({iface},absolute_manifest,require_deck);
    }
    bool sample(uint64_t now,bool focused,Frame& f) {
        f={};f.sample_us=now;f.source=Source::SteamInput006;f.focused=focused;
        if(!initialized_)return false;
        if(GetCurrentThreadId()!=owner_){state_=BackendState::WrongThread;return false;}
        RecoveryScope169 trace_scope169(*this,now,RecoverySample169,focused);
        info_.bad_origin_expected=info_.bad_origin_observed=0;
        const bool regained214=focused&&!focused214_;focused214_=focused;
        // Steam screensaver/overlay focus can leave an unchanged controller
        // handle and current-set value with an inactive binding data stream.
        // Re-resolve handles and reassert our existing action set on return;
        // never replace the user's layout, restart Steam or reinitialize input.
        if(regained214){forget_handles();last_sample_=0;reassert_after214_=0;inactive_since_=0;++epoch_;}
        refresh_sessions(now);
        api_.run();uint64_t handles[16]{};int count=api_.connected(handles);
        info_.connected_count=count;
        if(count<0||count>16){state_=BackendState::Failed;return false;}
        uint64_t selected=0;
        uint32_t selected_session=0;
        bool remote_rejected=false;
        for(int i=0;i<count;++i){
            if(!handles[i]||api_.type(handles[i])!=steam006::deck_type)continue;
            const auto session=api_.remote_session(handles[i]);
            if(!accepts(session)){remote_rejected|=session!=0;continue;}
            if(selected){
                lose_controller();
                state_=BackendState::AmbiguousDevice;return false;
            }
            selected=handles[i];selected_session=session;
        }
        if(!selected){
            lose_controller();
            state_=remote_rejected?BackendState::RemoteDevice:BackendState::WaitingDevice;
            return false;
        }
        if(manifest_pending_){
            if(now<next_manifest_attempt_)return false;
            if(!submit_manifest169()){
                if(remote_)next_manifest_attempt_=now+500000;
                state_=BackendState::ManifestRejected;return false;
            }
            manifest_pending_=false;info_.manifest_accepted=true;api_.run();
        }
        gamepad_index_=api_.gamepad_index(selected);
        const bool changed=handle_!=selected||active_session_!=selected_session;
        const bool sample_gap=last_sample_&&now-last_sample_>250000;
        if(changed)reset_inactive();
        if(changed||sample_gap){handle_=selected;active_session_=selected_session;forget_handles();++epoch_;}
        last_sample_=now;
        info_.handles_present=fetch_handles();
        const bool local_rts=!remote_&&selected_context_==Context::RTS;
        if(!info_.handles_present){
            inactive_since_=0;state_=BackendState::WaitingBindings;
            if(local_rts&&action_set_)wait_for_rts(now,focused);
            return false;
        }
        bool activate_current169=regained214||changed||(remote_&&sample_gap);
        if(!activate_current169){
            recovery169_.observed_set=api_.current(handle_);recovery169_.observed_queried=1;++recovery169_.current_queries;
            activate_current169=recovery169_.observed_set!=action_set_;
        }
        if(activate_current169){
            if(local_rts&&(!focused||now<rts_retry_us_)){
                state_=BackendState::WaitingBindings;
                return false;
            }
            const unsigned reason=(regained214?RecoveryRegained169:0u)|(changed?RecoveryDevice169:0u)|
                ((remote_&&sample_gap)?RecoveryRemoteGap169:0u)|(!regained214&&!changed&&!(remote_&&sample_gap)?RecoverySetMismatch169:0u);
            activate169(reason);api_.run();
            // A context request can precede Steam switching sets. Never
            // deliver the old set's data as a local RTS frame. Retry on
            // the same owner without another manifest or a reader restart.
            if(local_rts){
                recovery169_.observed_set=api_.current(handle_);
                recovery169_.observed_queried=1;++recovery169_.current_queries;
                if(recovery169_.observed_set!=action_set_){
                    wait_for_rts(now,focused);
                    return false;
                }
            }
        }
        reset_rts_retry();
        f.epoch=epoch_;f.sequence=++sequence_;f.connected=true;
        f.capabilities=Sticks|Triggers|Pads|Grips|StickTouch;
        bool bound=true,any_active=false;
        for(unsigned i=0;i<button_count;++i) {
            if(!digital_[i])continue;
            auto d=api_.digital_data(handle_,digital_[i]);
            any_active|=d.active;if(d.active)recovery169_.raw_digital_available|=uint64_t(1)<<i;
            const bool physical=d.active&&valid_origins(handle_,digital_[i],steam006::digital[i].origin,true);
            if(d.active&&!physical)recovery169_.invalid_digital_origins|=uint64_t(1)<<i;
            if(physical)f.active_buttons|=uint64_t(1)<<i;
            if(physical&&d.state)f.buttons|=uint64_t(1)<<i;
            if(i<unsigned(Button::LeftStickTouch)&&!(deck182::optional_buttons(selected_context_)&(uint64_t(1)<<i)))bound&=physical;
        }
        if((f.active_buttons&(bit(Button::LeftStickTouch)|bit(Button::RightStickTouch)))!=
            (bit(Button::LeftStickTouch)|bit(Button::RightStickTouch)))f.capabilities&=~StickTouch;
        info_.active_physical_buttons=f.active_buttons;
        Vec2 values[6]{};
        for(unsigned i=0;i<6;++i) {
            if(!analog_[i])continue;
            auto a=api_.analog_data(handle_,analog_[i]);
            any_active|=a.active;if(a.active)recovery169_.raw_analog_available|=1u<<i;
            info_.analog_modes[i]=a.mode;
            bool good=a.active&&a.mode==(i<4?steam006::joystick_mode:steam006::trigger_mode)&&
                std::isfinite(a.x)&&std::isfinite(a.y)&&
                valid_origins(handle_,analog_[i],steam006::analog_origin[i],false);
            if(good)recovery169_.valid_analogs|=1u<<i;
            if(!good)bound=false;
            values[i]={a.x,a.y};
        }
        recovery169_.availability_queried=1;
        f.left_stick=values[0];f.right_stick=values[1];f.left_pad=values[2];f.right_pad=values[3];
        f.left_trigger=values[4].x;f.right_trigger=values[5].x;
        if(context_set_.empty()){
            f.capabilities|=Motion;
            const auto m=api_.motion(handle_);
            // SDK162 specifies +/-32767 for +/-2000 degrees/s, and +/-2g acceleration.
            constexpr float radians_per_unit=2000.f/32767.f*3.14159265358979323846f/180.f;
            constexpr float acceleration_per_unit=2.f*9.80665f/32767.f;
            f.gyro={m.vx*radians_per_unit,m.vy*radians_per_unit,m.vz*radians_per_unit};
            f.accelerometer={m.ax*acceleration_per_unit,m.ay*acceleration_per_unit,m.az*acceleration_per_unit};
        }
        f.native_bindings=bound;
        if(!bound||!valid(f,now)){
            state_=BackendState::WaitingBindings;
            if(refresh_inactive_bindings(now,focused,any_active))return false;
            // A bounded retry repairs an inactive stream after client focus
            // handoff without continually modifying a valid live action set.
            if(focused&&now>=reassert_after214_){activate169(RecoveryReassert169);api_.run();action_set_=0;digital_={};analog_={};reassert_after214_=now+500000;}
            return false;
        }
        reset_inactive();reassert_after214_=now+500000;state_=BackendState::Ready;return true;
    }
    bool show_bindings(){
        if(!initialized_||GetCurrentThreadId()!=owner_||state_!=BackendState::Ready||!handle_||!info_.manifest_accepted)return false;
        // The native action set supplies Steam's real labels for this context.
        // Steam owns its diagram, overlay focus and dismissal, not a fake panel.
        RecoveryScope169 trace_scope169(*this,0,RecoveryBindings169,focused214_);
        activate169(RecoveryShowBindings169);return api_.binding_panel(handle_);
    }
    bool close() {
        if(!initialized_)return true;
        if(GetCurrentThreadId()!=owner_){state_=BackendState::WrongThread;return false;}
        RecoveryScope169 trace_scope169(*this,0,RecoveryClose169,focused214_);
        bool ok=api_.shutdown();initialized_=false;handle_=action_set_=sequence_=last_sample_=0;
        forget_handles();active_session_=0;manifest_pending_=false;manifest_path_.clear();reset_inactive();focused214_=false;reassert_after214_=0;++epoch_;return ok;
    }
};
} // namespace deck174
