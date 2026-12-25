// Private native engine mappings. The window, cursor and keyboard in this
// test are local data. No input is read from or sent to the desktop.
#include "../../../common/fixture_paths.h"
namespace test_window185 {
static HWND window=reinterpret_cast<HWND>(0x1234);
static POINT point{100,100};
static unsigned moved{},pressed{},released{},wheels{};
static SHORT WINAPI key(int){return 0;}
static BOOL WINAPI exists(HWND w){return w==window;}
static DWORD WINAPI owner(HWND w,DWORD* pid){
    if(w!=window)return 0;
    if(pid)*pid=GetCurrentProcessId();
    return GetCurrentThreadId();
}
static BOOL WINAPI rect(HWND w,RECT* area){*area={0,0,1280,800};return exists(w);}
static BOOL WINAPI coords(HWND w,POINT*){return exists(w);}
static BOOL WINAPI get(POINT* p){*p=point;return TRUE;}
static BOOL WINAPI put(int x,int y){point={x,y};++moved;return TRUE;}
static LRESULT CALLBACK proc(HWND,UINT msg,WPARAM,LPARAM){
    if(msg==WM_MOUSEMOVE)++moved;
    if(msg==WM_LBUTTONDOWN)++pressed;
    if(msg==WM_LBUTTONUP)++released;
    if(msg==WM_MOUSEWHEEL)++wheels;
    return 1;
}
static LRESULT WINAPI call(WNDPROC fn,HWND w,UINT msg,WPARAM wp,LPARAM lp){
    return fn==proc&&w==window?fn(w,msg,wp,lp):0;
}
}
#define GetAsyncKeyState test_window185::key
#define IsWindow test_window185::exists
#define GetWindowThreadProcessId test_window185::owner
#define GetClientRect test_window185::rect
#define ScreenToClient test_window185::coords
#define ClientToScreen test_window185::coords
#define GetCursorPos test_window185::get
#define SetCursorPos test_window185::put
#define CallWindowProcW test_window185::call
#define S2_REPLAY_VIEW_FIXTURE193
#include "verify_network_ranged181.cpp"
#undef S2_REPLAY_VIEW_FIXTURE193
#undef GetAsyncKeyState
#undef IsWindow
#undef GetWindowThreadProcessId
#undef GetClientRect
#undef ScreenToClient
#undef ClientToScreen
#undef GetCursorPos
#undef SetCursorPos
#undef CallWindowProcW

namespace view_test185 {
using P=NativeFixture100;
static unsigned checks;
static void test(bool condition,const char* label){require(condition,label);++checks;}
static void __fastcall refresh(void*,void*){}
static float __fastcall scale(void*,void*){return 1.f;}
struct LandWorld {
    shot_test181::World w{nullptr};
    P& ptr=w.fixture;
    const uintptr_t a=w.soldier,b=P::ptr(ptr.peer),env=w.battle,formation=w.formation;
    const uintptr_t common=w.common,phase=P::ptr(ptr.phase),mgr=P::ptr(ptr.manager),camera=P::ptr(ptr.camera);
    unsigned char side[0x40]{};
    uintptr_t members[2]{a,b},army=reinterpret_cast<uintptr_t>(w.army),sideptr=reinterpret_cast<uintptr_t>(side);
    LandWorld(){
        possession_lease.release();possessed=unit=environment=0;network_actor_lease=0;
        state->mode=IDLE;state->aiming=0;state->lease_generation=0;
        field<uintptr_t>(env,0x28248)=0;
        field<uintptr_t>(base,0x15d1a74+0xf4)=reinterpret_cast<uintptr_t>(&refresh);
        field<uintptr_t>(base,0x15dfec8+0x88)=reinterpret_cast<uintptr_t>(&scale);
        field<float>(base,0x15b2448)=.1f;field<float>(base,0x15b2454)=10.f;
        field<uintptr_t>(phase,0x8c)=reinterpret_cast<uintptr_t>(&sideptr);field<unsigned>(phase,0x88)=1;
        field<uintptr_t>(sideptr,0x24)=reinterpret_cast<uintptr_t>(&army);field<unsigned>(sideptr,0x20)=1;
        field<uintptr_t>(sideptr,0x10)=1;field<uintptr_t>(mgr,0)=base+0x15d26fc;
        field<uintptr_t>(mgr,0x8cc)=field<uintptr_t>(mgr,0x8e0)=camera;
        field<uintptr_t>(camera,0)=base+0x15d1a74;field<float>(camera,0x10)=-10;field<float>(camera,0x5c)=1;
        field<float>(camera,0x180)=10.f;
        field<float>(camera,0x24)=.92f;field<float>(camera,0x34)=.4f;field<float>(camera,0x38)=5000.f;
        field<unsigned>(a,0x1c8)=0;
    }
};
using replay185::Event;
using replay185::Kind;
using deck174::Button;
using deck174::Context;
using deck174::bit;
namespace pad=deck175::controller181;
using Byte=unsigned char;
using XYZ=std::array<float,3>;
static unsigned source[20];
static void tick(uintptr_t env,unsigned id){
    replay147::installed=true;
    field<uintptr_t>(env,0x2825c)=uintptr_t(source);
    field<unsigned>(env,0x282bc)=source[5]=id-1;
    replay147::start_tick(env,nullptr);
    field<unsigned>(env,0x282bc)=id;
    test(replay185::capturing(env),"Solo camera capture");
}
static Event recorded(unsigned id,Kind kind,bool station){
    Event found{};
    for(const auto& row:replay147::captured){
        if(row.tick!=id||!exactreplay147::valid(row)||
           exactreplay147::stream(row.kind)!=exactreplay147::Stream::view)continue;
        test(!found.tick,"One spectator view per tick");
        found=row;
    }
    test(found.tick==id&&found.kind==kind&&found.unit==7&&!found.actor&&
         found.facing==unsigned(station),"Correct view type, sailor/soldier serial zero and station flag");
    return found;
}
static void same(const float* v,const float* expected,const char* label){
    for(unsigned i=0;i<3;++i)test(std::isfinite(v[i])&&std::fabs(v[i]-expected[i])<.00005f,label);
}
static void recorded_eye(const Event& event,const float* expected){
    const XYZ pos{event.target_x,replay185::as_real185(event.target),event.target_z};
    same(pos.data(),expected,"Recorded the soldier eye");
}
static Event land(){
    NativeFixture100 w;
    const auto camera=w.ptr(w.camera),env=w.ptr(w.env);
    state->heartbeat=GetTickCount64();state->ready=1;
    tick(env,1);
    const float first[]{-1.f,2.f,-3.f,0.f,3.f,0.f};
    memcpy(reinterpret_cast<void*>(camera+8),first,sizeof first);
    replay185::observe_land(camera);
    const float actual[]{12.f,3.f,8.f,13.f,4.f,10.f};
    memcpy(reinterpret_cast<void*>(camera+8),actual,sizeof actual);
    replay185::observe_land(camera);
    Event result=recorded(1,Kind::land_eye185,false);
    recorded_eye(result,actual);
    ++field<unsigned>(possessed,0x1c8);
    field<float>(camera,8)=765.f;
    replay185::observe_land(camera);
    recorded_eye(recorded(1,Kind::land_eye185,false),actual);
    return result;
}
struct Camera {
    land_camera193::Pose pose{};
    float fov{},near_plane{},far_plane{},height{},render[12]{};
    explicit Camera(uintptr_t object){
        pose=land_camera193::read_pose(object);
        fov=field<float>(object,0x24);near_plane=field<float>(object,0x34);
        far_plane=field<float>(object,0x38);height=field<float>(object,0x180);
        memcpy(render,reinterpret_cast<void*>(object+0x184),sizeof render);
    }
    bool current(uintptr_t object) const {
        const Camera actual(object);
        return !memcmp(this,&actual,sizeof actual);
    }
};
static const Camera* expected{};
static unsigned native_frames{};
static bool native_clean=true;
static bool __fastcall original(void* object,void*,float,float){
    ++native_frames;
    if(expected&&!expected->current(uintptr_t(object)))native_clean=false;
    return false;
}
struct Replay:LandWorld {
    std::vector<Byte> packet=std::vector<Byte>(0x28030);
    Byte panels[0x80]{};
    unsigned serial{},generation{77};
    Replay(){
        replay147::installed=true;state->ready=1;state->heartbeat=GetTickCount64();
        field<Byte>(env,0x28254)=1;
        field<Byte>(army,0x270)=0;
        foreground178=input_window=deck175::owned_window=test_window185::window;
        native_window_proc=&test_window185::proc;
        land_camera193::original_overhead=reinterpret_cast<land_camera193::OverheadUpdate>(original);
        deck175::message_id=WM_APP+411;
        field<uintptr_t>(base,0x1bc73e4)=uintptr_t(panels);
        native214::admitted_image=base;native214::admitted_features=1;
        field<float>(camera,8)=14.f;field<float>(camera,12)=61.f;
        for(unsigned j=0;j<12;++j)field<float>(camera,0x184+4*j)=100.f+float(j);
    }
    ~Replay(){
        expected=nullptr;
        replay185::before_overhead(camera);replay185::toggle_eye(env,true);
        native214::admitted_image=0;native214::admitted_features=0;
        deck175::owned_window=foreground178=input_window=nullptr;
        native_window_proc=nullptr;
    }
    void watch(unsigned t,Event view,bool land_owner=false){
        memset(packet.data(),0,packet.size());
        if(view.kind!=Kind{}){
            view.tick=t;
            Byte row[exactreplay147::frame_size]{};
            test(exactreplay147::encode(row,view),"Camera wire encode");
            memcpy(packet.data()+4,row,sizeof row);
            field<unsigned>(uintptr_t(packet.data()),0x5004)=sizeof row;
            if(land_owner){
                Event owner{};owner.kind=Kind::owner185;
                owner.tick=t;owner.actor=view.actor;owner.unit=view.unit;
                test(exactreplay147::encode(row,owner),"Recorded owner wire encode");
                memcpy(packet.data()+4+sizeof row,row,sizeof row);
                field<unsigned>(uintptr_t(packet.data()),0x5004)=2*sizeof row;
            }
            field<unsigned>(uintptr_t(packet.data()),0x28024)=1;
        }
        field<unsigned>(env,0x282bc)=t-1;
        replay147::start_tick(env,packet.data());
        field<unsigned>(env,0x282bc)=t;
        test(!replay147::playback_failed&&replay185::watching(env)&&
            replay147::views.current.kind==view.kind&&!replay147::playing.count,
            "Camera decoded outside simulation actions");
    }
    bool apply(){
        const auto calls=native_frames;
        const auto changed=land_camera193::overhead(reinterpret_cast<void*>(camera),nullptr,.033f,0.f);
        test(native_frames==calls+1&&native_clean,"Exact native camera returned before original update");
        test(!possession_lease.active&&!possessed&&!state->acquire&&
             state->mode==IDLE&&!state->lease_generation&&!entry_pending,"No possession or commands");
        return changed;
    }
    void check_view(const Event& event){
        test(apply()&&replay185::overlay.applied,"Overhead projection applied");
        const Camera actual(camera);
        test(actual.fov==POSSESSION_FOV&&actual.near_plane==firstperson101::close_near&&
            actual.far_plane==5000.f,"Original near/far clip rules");
        recorded_eye(event,actual.pose.eye);
        for(unsigned i=0;i<4;++i)same(actual.render+i*3,i<2?actual.pose.eye:actual.pose.target,
            "Original renderer current and destination agree");
        const auto& p=actual.pose;
        const float dir[]{p.target[0]-p.eye[0],p.target[1]-p.eye[1],p.target[2]-p.eye[2]};
        test(std::fabs(std::atan2(dir[0],dir[2])-replay185::as_real185(event.source))<.0001f&&
            std::fabs(std::atan2(dir[1],std::hypot(dir[0],dir[2]))-replay185::as_real185(event.proof))<.0001f,
            "Recorded look direction");
    }
    void hotkey(WPARAM key,LPARAM repeat=0){
        test(weapon_window_proc(input_window,WM_KEYDOWN,key,repeat)==0,"Replay key consumed");
        test(weapon_window_proc(input_window,WM_KEYUP,key,0)==0,"Replay key up consumed");
    }
    void camera_cases(Event foot){
        const Camera baseline(camera);
        expected=&baseline;
        watch(1,foot);
        test(!apply()&&baseline.current(camera),"Replay starts with original overhead");
        hotkey(VK_F9);check_view(foot);
        hotkey(VK_F9,LPARAM(1)<<30);check_view(foot);
        watch(2,foot);check_view(foot);
        auto foreign=foot;foreign.kind=Kind::sea_eye185;
        watch(3,foreign);test(!apply()&&baseline.current(camera),"Unsupported replay view did not release the overhead camera");
        watch(4,{});test(!apply()&&baseline.current(camera),"Empty tick restores exact overhead");
        watch(5,foot);check_view(foot);
        hotkey(VK_F10);test(!apply()&&baseline.current(camera),"F10 restores spectator view");
        hotkey(VK_CAPITAL);check_view(foot);
        hotkey(VK_CAPITAL);test(!apply()&&baseline.current(camera),"Caps Lock toggles the same track");
        expected=nullptr;
    }
    void frame(uint64_t physical=0,float right_x=0,float left_y=0,float trigger=0,bool accepted=true){
        const auto hardware=pad::context();
        deck174::Frame f{};
        f.connected=f.focused=f.native_bindings=true;
        f.source=deck174::Source::Simulation;
        f.epoch=generation;f.sequence=++serial;
        // The real Steam reader requests handles only in this action set.
        // An unbound button cannot enter the replay through this fixture.
        f.active_buttons=::deck182::buttons(hardware);
        f.buttons=physical&f.active_buttons;
        f.right_pad.x=right_x;f.left_pad.y=left_y;f.right_trigger=trigger;
        f.left_stick={.8f,.9f};f.right_stick={.2f,.5f};
        f.sample_us=deck175::clock_us();
        const auto output=pad::sample(f,hardware);
        test(output.accepted==accepted&&output.context==Context::Menu&&!output.commander_rts_generation&&
             !output.commander_confirm&&!output.held(deck181::F9)&&!output.held(deck181::F10)&&
             !output.held(VK_LBUTTON)&&!output.held(VK_RBUTTON),"Only a menu frame reaches replay");
        test(deck175::mailbox.put(f,output,0,0,0)&&
            deck175::window(input_window,deck175::message_id,175,0),"Frame delivered to owned test window");
        test(pad::menu_open&&pad::in_menu&&!deck175::rts_mailbox.count&&
             !state->acquire&&!state->release&&!possessed,"No RTS or possession path");
    }
    void deck(Event foot){
        const Camera baseline(camera);
        expected=&baseline;
        watch(1,foot);
        deck175::ContextProof proof{};
        test(deck175::native_context(proof)&&proof.owner_thread&&proof.focused&&proof.rts&&proof.blocked&&
             !proof.permits_rts(),"Original replay blocker routes through battle menus");
        test((::deck182::buttons(Context::Menu)&bit(Button::Y))==0&&
            (::deck182::buttons(Context::RTS)&bit(Button::Y))!=0,"Y needs a battle hardware handle");
        frame();
        test(pad::context()==Context::RTS&&!apply(),"Replay requests Y without switching the UI");
        frame(bit(Button::Y));check_view(foot);
        frame(bit(Button::Y));check_view(foot);
        frame();frame(bit(Button::Y));test(!apply()&&baseline.current(camera),"A second Y press restores overhead");
        const auto battle=bit(Button::X)|bit(Button::R1)|bit(Button::L4)|bit(Button::Right)|bit(Button::L3);
        frame(battle);frame(battle|bit(Button::Y));check_view(foot);
        frame();
        const auto paused=bit(Button::Menu)|bit(Button::Y);
        frame(paused);
        Byte keyboard[256]{};
        test(deck181::native_escape218.apply(keyboard,true,input_window,GetTickCount64())&&keyboard[1]==0x80,
            "Menu and Y together still request a native pause");
        check_view(foot);
        field<unsigned>(uintptr_t(panels),0x30)=1;
        test(pad::context()==Context::Menu&&!apply()&&baseline.current(camera),"Native panel restores menu bindings and overhead");
        frame();frame(bit(Button::Y));
        const auto moved=test_window185::moved;
        frame(bit(Button::RightPadTouch),.05f);
        frame(bit(Button::RightPadTouch),.5f);
        test(test_window185::moved>moved,"Right pad still moves the menu pointer");
        frame();frame(0,0,0,1.f);frame();frame(bit(Button::A));frame();
        test(test_window185::pressed==2&&test_window185::released==2,"RT and A retain ordinary selection");
        frame(bit(Button::LeftPadTouch),0,.1f);frame(bit(Button::LeftPadTouch),0,.7f);
        test(test_window185::wheels,"Left pad scroll in replay menu");
        frame();frame(bit(Button::B));
        test(deck181::native_escape218.apply(keyboard,true,input_window,GetTickCount64()),
            "B still backs out of the menu");
        field<unsigned>(uintptr_t(panels),0x30)=0;
        frame(bit(Button::Y));check_view(foot);
        frame();frame(bit(Button::Y));test(!apply()&&baseline.current(camera),"No stale Y from a modal");
        ++generation;serial=0;
        frame(bit(Button::Y),0,0,0,false);
        test(!apply(),"Reconnect with Y held cannot toggle");
        frame();frame(bit(Button::Y));check_view(foot);
        watch(1,foot);frame(bit(Button::Y));
        test(!apply()&&baseline.current(camera),"Replay restart discards a held Y and the old toggle");
        field<Byte>(env,0x281e8)=1;
        frame();frame(bit(Button::Y));
        test(pad::context()==Context::Menu&&!apply(),"Movie mode keeps ordinary actions");
        field<Byte>(env,0x281e8)=0;
        expected=nullptr;
    }
    void transitions(Event foot){
        watch(1,foot);
        const Camera baseline(camera);
        expected=&baseline;
        hotkey(VK_F9);check_view(foot);
        const auto alternate=NativeFixture100::ptr(ptr.view);
        field<uintptr_t>(mgr,0x8e0)=alternate;
        test(!apply()&&baseline.current(camera),"Release overhead during a native view change");
        field<uintptr_t>(mgr,0x8e0)=camera;
        check_view(foot);
        field<Byte>(env,0x28254)=0;
        test(!apply()&&baseline.current(camera),"Release camera when replay mode ends");
        field<Byte>(env,0x28254)=1;
        check_view(foot);
        field<Byte>(env,0x28248)=1;
        test(!apply()&&baseline.current(camera),"No active view in a network battle");
        field<Byte>(env,0x28248)=0;
        check_view(foot);
        field<unsigned>(phase,0x14)=3;
        test(!apply()&&baseline.current(camera),"No view during deployment");
        field<unsigned>(phase,0x14)=6;
        check_view(foot);
        // A callback on another camera cannot receive or consume the
        // pending restore. Its own next native frame still gets the RTS pose.
        replay185::before_overhead(alternate);
        test(replay185::overlay.applied&&!replay185::after_overhead(alternate,.5f),"No substitute lens");
        hotkey(VK_F10);test(!apply()&&baseline.current(camera),"Correct camera still restores");
        hotkey(VK_F9);check_view(foot);
        field<Byte>(env,0x28254)=0;
        field<float>(camera,8)=997.f;field<float>(camera,0x24)=.78f;field<float>(camera,0x34)=.21f;
        const Camera replacement(camera);expected=&replacement;
        test(!apply()&&replacement.current(camera),"Do not restore across a replaced camera pose");
        field<Byte>(army,0x270)=1;
        deck175::ContextProof proof{};
        test(deck175::native_context(proof)&&proof.permits_rts(),"Ordinary battle recovered after playback");
        pad::menu_open=0;
        test(pad::context()==Context::RTS,"Live battle retains RTS actions");
        pad::menu_open=1;
        test(pad::context()==Context::Menu,"Live pause retains menu actions");
        pad::menu_open=0;
        expected=nullptr;
    }
};

// Exercise the original mapped 4c56d0 callback, including its retained
// result and its native head and shoulder caches. Only the rig is synthetic.
struct Human {
    uintptr_t holder;
    alignas(16) Byte binding[0xc0]{},asset[0x50]{},tree[48*20]{},bones[7*8]{},render[0xf0]{},result[12]{};
    float palette[48*12]{},raw[48*12]{};
    void skeleton(const rig89::Definition* nodes){
        for(unsigned i=0;i<48;++i){
            const auto node=uintptr_t(tree)+20*i;
            field<unsigned>(node,0)=unsigned(wcslen(nodes[i].name));
            field<uintptr_t>(node,12)=uintptr_t(nodes[i].name);
            field<int32_t>(node,16)=nodes[i].parent;
        }
    }
    void align(const Event& view){
        auto world=reinterpret_cast<float*>(holder+0x24);
        world[0]=world[5]=world[10]=1;
        world[3]=view.target_x;world[7]=replay185::as_real185(view.target)-1.7f;world[11]=view.target_z-.15f;
    }
    Human(uintptr_t object,const Event& view):holder(object){
        const auto table=base+0x15e9e00;
        test(field<uintptr_t>(table,4)==base+0x4cd620&&field<uintptr_t>(table,12)==base+0x4c56d0,
            "Verified native render holder");
        field<uintptr_t>(holder,0)=table;field<uintptr_t>(holder,0x14)=uintptr_t(render);
        field<uintptr_t>(holder,0x1e4)=uintptr_t(binding);
        field<uintptr_t>(uintptr_t(binding),0x1c)=uintptr_t(asset);
        field<unsigned>(uintptr_t(asset),0x3c)=field<unsigned>(uintptr_t(result),4)=48;
        field<uintptr_t>(uintptr_t(asset),0x40)=uintptr_t(tree);
        field<uintptr_t>(uintptr_t(result),8)=uintptr_t(palette);
        field<uintptr_t>(uintptr_t(render),0xec)=uintptr_t(asset);
        skeleton(rig89::human);
        const unsigned offsets[]{0x9c,0xa0,0xa8,0xa4,0x90,0x94,0x98},indices[]{21,17,15,18,1,2,3};
        for(unsigned i=0;i<7;++i){
            const auto bone=uintptr_t(bones)+8*i;
            field<unsigned>(bone,4)=indices[i];field<uintptr_t>(uintptr_t(binding),offsets[i])=bone;
        }
        align(view);
        for(unsigned i=0;i<48;++i){
            float* m=raw+i*12;
            m[0]=m[5]=m[10]=1;m[3]=float(i)*.001f;m[7]=1.62f;m[11]=float(i)*.002f;
        }
        raw[24*12+7]+=0.08f;
        memcpy(palette,raw,sizeof palette);
    }
    void evaluate(){skin_ready_hook(reinterpret_cast<void*>(holder),nullptr,result);}
    bool intact()const{return !memcmp(raw,palette,sizeof raw);}
    void hidden(){
        test(replay185::skin_palette.applied&&!pose_saved&&field<uintptr_t>(uintptr_t(render),0x14)==uintptr_t(result),
            "Separate presentation with original render result");
        test(field<float>(holder,0x1b0)==raw[21*12+7]&&
             field<float>(holder,0x1b8)==raw[15*12+11]-raw[18*12+11]&&
             field<float>(holder,0x1c0)==raw[18*12+3]-raw[15*12+3],"Native untouched head and shoulders");
        for(unsigned i=0;i<48;++i){
            if(i==21||rig89::human[i].parent==21){
                const auto m=palette+12*i;
                test(m[0]==.0001f&&m[5]==.0001f&&m[10]==.0001f&&m[3]==raw[21*12+3]&&
                     m[7]==raw[21*12+7]&&m[11]==raw[21*12+11],"Only the head and face collapse, once");
            }else test(!memcmp(palette+12*i,raw+12*i,48),"Torso, neck, weapons and lower body preserved");
        }
    }
};
static void visibility(Replay& w,const Event& foot){
    const auto h=NativeFixture100::ptr(w.ptr.holder),other=NativeFixture100::ptr(w.ptr.peer_holder);
    Human human(h,foot),peer(other,foot);
    const auto actor=w.a,formation=w.formation;
    field<uintptr_t>(actor,0x214)=formation;field<uintptr_t>(actor,0x21c)=0;
    field<uintptr_t>(formation,0x14)=w.env;field<unsigned>(formation,4)=foot.unit;
    field<unsigned>(formation,0x384)=2;field<uintptr_t>(formation,0x388)=uintptr_t(w.members);
    field<unsigned>(formation,0x2bc)=0;
    test(foot.actor==0,"Valid zero serial on land");
    w.watch(1,foot);w.hotkey(VK_F9);w.check_view(foot);
    human.evaluate();test(human.intact(),"Camera alone cannot hide an uncontrolled actor");
    w.watch(2,foot,true);w.check_view(foot);
    test(replay185::playing_actor(actor),"Recorded land owner matches the native roster");
    peer.evaluate();test(peer.intact(),"Overlapping soldier keeps their head");
    human.evaluate();human.hidden();human.evaluate();human.hidden();
    skin_ready_hook(reinterpret_cast<void*>(other),nullptr,human.result);
    test(human.intact()&&peer.intact(),"Native result reuse restores the previous presentation before sharing");
    human.evaluate();human.hidden();
    peer.evaluate();test(peer.intact(),"Unrelated renders leave the spectator palette alone");human.hidden();
    w.check_view(foot);human.hidden();
    w.hotkey(VK_F10);test(!w.apply()&&human.intact(),"Paused palette restored on exit");
    w.hotkey(VK_F9);w.check_view(foot);
    field<Byte>(actor,0xf0)=0;human.evaluate();test(human.intact(),"Death remains native");
    field<Byte>(actor,0xf0)=1;
    field<unsigned>(w.b,0x1c8)=foot.actor;human.evaluate();test(human.intact(),"Ambiguous serial rejected");
    field<unsigned>(w.b,0x1c8)=12;
    field<float>(h,0x30)+=2.f;human.evaluate();test(human.intact(),"Distant recorded eye never alters the body");
    human.align(foot);
    field<unsigned>(uintptr_t(human.tree),0)=1;
    human.evaluate();test(human.intact(),"Unknown named rig left intact");
    human.skeleton(rig89::human_alternate);
    field<unsigned>(uintptr_t(human.bones),6*8+4)=21;
    human.evaluate();test(human.intact(),"Misbound weapon rejected");
    field<unsigned>(uintptr_t(human.bones),6*8+4)=3;
    field<unsigned>(uintptr_t(human.asset),0x3c)=47;
    human.evaluate();test(human.intact(),"Reduced rig rejected");
    field<unsigned>(uintptr_t(human.asset),0x3c)=48;
    const auto active=field<uintptr_t>(w.mgr,0x8e0);
    field<uintptr_t>(w.mgr,0x8e0)=NativeFixture100::ptr(w.ptr.view);
    human.evaluate();test(human.intact(),"Replacement camera has no visibility authority");
    field<uintptr_t>(w.mgr,0x8e0)=active;
    field<float>(w.camera,8)+=2.f;
    human.evaluate();test(human.intact(),"Foreign camera pose left alone");
    field<float>(w.camera,8)=foot.target_x;
    AcquireSRWLockExclusive(&replay147::lock);
    human.evaluate();
    ReleaseSRWLockExclusive(&replay147::lock);
    test(human.intact(),"Busy playback skips visibility");
    human.evaluate();human.hidden();
    const auto old_binding=field<uintptr_t>(h,0x1e4);
    field<uintptr_t>(h,0x1e4)=uintptr_t(peer.binding);
    w.hotkey(VK_F10);test(!w.apply()&&human.palette[21*12]==.0001f,
        "Replaced render binding invalidates restoration");
    field<uintptr_t>(h,0x1e4)=old_binding;
    memcpy(human.palette,human.raw,sizeof human.palette);
    w.hotkey(VK_F9);w.check_view(foot);human.evaluate();human.hidden();
    memcpy(human.palette,human.raw,sizeof human.palette);
    human.palette[21*12+7]+=.02f;
    w.hotkey(VK_F10);
    test(!w.apply()&&human.palette[21*12+7]==human.raw[21*12+7]+.02f,"Fresh native palette wins over restoration");
    memcpy(human.palette,human.raw,sizeof human.palette);
    test(!w.apply(),"Released spectator stays overhead");
}
}
int main(){
    SetUnhandledExceptionFilter(&fault100);
    try{
        using namespace view_test185;
        const auto foot=land();
        Replay playback;
        playback.camera_cases(foot);
        playback.deck(foot);
        visibility(playback,foot);
        playback.transitions(foot);
        std::cout<<"PASS "<<checks<<" spectator camera checks\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
