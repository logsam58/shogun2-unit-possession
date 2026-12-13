#define S2UP_CONTEXT181_EMBEDDED 1
#include "verify_context_backend181.cpp"

#include "../../native/deck/remote_input155.h"
// Simulate a client that accepts a second layout but stops providing
// gameplay actions. This models a failure, not a live Steam reproduction.
struct StalledInput : ContextSteam181 {
    unsigned starts{},stops{},manifests{},deferred{};
    bool init(bool manual) override {++starts;return ContextSteam181::init(manual);}
    bool shutdown() override {++stops;return ContextSteam181::shutdown();}
    bool manifest(const char* path) override {
        ++manifests;
        return ContextSteam181::manifest(path);
    }
    void activate(uint64_t handle,uint64_t set) override {
        if(deferred){--deferred;return;}
        ContextSteam181::activate(handle,set);
    }
    steam006::Digital digital(uint64_t handle,uint64_t id) override {
        return manifests>1?steam006::Digital{}:ContextSteam181::digital(handle,id);
    }
    steam006::Analog analog(uint64_t handle,uint64_t id) override {
        return manifests>1?steam006::Analog{}:ContextSteam181::analog(handle,id);
    }
};

struct ReplacedSet171 : StalledInput {
 unsigned reads{}, attempts{};bool changed{};
 uint64_t set(const char*n)override{++reads;return ContextSteam181::set(n)+(changed?100:0);}
 void activate(uint64_t h,uint64_t a)override{++attempts;if(!changed||a==113)FakeSteam::activate(h,a);}
 steam006::Digital digital(uint64_t h,uint64_t a)override{if(!current_set)return {};return ContextSteam181::digital(h,a);}
 steam006::Analog analog(uint64_t h,uint64_t a)override{if(!current_set)return {};return ContextSteam181::analog(h,a);}
 int origins(uint64_t h,uint64_t s,uint64_t a,int*out)override{return ContextSteam181::origins(h,s%100,a,out);}
 int aorigins(uint64_t h,uint64_t s,uint64_t a,int*out)override{return ContextSteam181::aorigins(h,s%100,a,out);}
};
static void recovery171(){
    ReplacedSet171 fake;SteamBackend backend;Frame f;
    assert(backend.select_context(Context::RTS)&&backend.initialize({&fake},"fixture",true));
    assert(backend.sample(1000000,true,f)&&fake.current_set==13);
    fake.changed=true;fake.current_set=0;fake.attempts=fake.reads=0;
    unsigned accepted=0;
    for(unsigned i=1;i<=1200;++i){
        assert(backend.select_context(Context::RTS));
        if(backend.sample(1000000+i*8000,true,f)){assert(fake.current_set==113);++accepted;}
    }
    assert(accepted>=1125&&fake.attempts<24&&fake.reads==1&&fake.manifests==1);
    assert(backend.close());
    std::cout<<"PASS 171 replaced RTS handle: "<<accepted<<"/1200 good, "<<fake.attempts<<" activation calls, one manifest\n";
}

#undef TEST
#include "../../native/deck/battle_ready181.h"
#include "../../native/deck/rts175.h"
#define wmain old_ui_entry
#include "verify_native_ui185.cpp"
#undef wmain
#include "../../native/deck/battle_panels223.h"
#include <map>
using namespace deck175;
struct Event {char kind;Vec2 value;float rotate{},zoom{},pitch{},dt{};bool modifier{};};
struct FakeHost:Host {
    Identity identity{1,2,3,4,5,6};bool alive{true},reject_pointer{},retire_after_press{},reject_release{},reject_commit{};
    std::vector<Event> events;
    bool current(const Identity& i)override{return alive&&identity==i;}
    void cancel_owned(const Identity& i)override{if(current(i))events.push_back({'C'});}
    bool pointer(Vec2 v)override{events.push_back({'P',v});return !reject_pointer;}
    bool select(bool down,bool modifier)override{events.push_back({down?'D':'U',{},0,0,0,0,modifier});if(down&&retire_after_press)alive=false;return down||!reject_release;}
    bool order(unsigned phase,bool,bool)override{events.push_back({phase==0?'B':phase==1?'V':'E'});return phase!=2||!reject_commit;}
    bool centered_drag(unsigned phase,float spread)override{events.push_back({phase==0?'L':phase==1?'W':'F',{spread,0}});return phase!=2||!reject_commit;}
    bool halt()override{events.push_back({'H'});return true;}
    bool camera(Vec2 pan,float rotate,float zoom,float pitch,float dt)override{events.push_back({'M',pan,rotate,zoom,pitch,dt});return true;}
    unsigned count(char kind)const{unsigned n=0;for(auto e:events)if(e.kind==kind)++n;return n;}
};
static ContextProof proof(FakeHost& h){return {h.identity,true,true,true,false,false};}
static void put223(uintptr_t at,uintptr_t value){memcpy(reinterpret_cast<void*>(at),&value,4);}

struct Movement : StalledInput {
 bool moving{};float point{};
 steam006::Analog analog(uint64_t handle,uint64_t id)override {
   auto result=StalledInput::analog(handle,id);
   if(moving && result.active && id%1000==100)result.y=0.8f;
   if(result.active && id%1000==103)result.x=point;
   return result;
 }
};
int wmain(int argc,wchar_t** argv){
 assert(argc==3);
 auto steam=LoadLibraryW(argv[1]);assert(steam);
 reinterpret_cast<void(__cdecl*)(int)>(GetProcAddress(steam,"FixtureMode192"))(1);
 assert(device192::select()&&!device192::streaming());
 auto engine=LoadLibraryExW(argv[2],nullptr,DONT_RESOLVE_DLL_REFERENCES);assert(engine);
 auto b=reinterpret_cast<uintptr_t>(engine);assert(native214::admit(b,1));
 {unsigned char manager[0x60]{},root[0x328]{},finish[0x328]{},pause[0x328]{};uintptr_t entries[2]{};
 auto mptr=reinterpret_cast<uintptr_t>(manager),r=reinterpret_cast<uintptr_t>(root),f=reinterpret_cast<uintptr_t>(finish),p=reinterpret_cast<uintptr_t>(pause);
 Patch185 mgr(b+0x1bc73e4,&mptr,4),ui(b+0x1bbe364,&r,4);
 auto setup=[&](unsigned char* widget,uintptr_t at,const char* name){put223(at,b+0x1704cdc);put223(at+0x18,b+0x1704d44);put223(at+0x88,unsigned(strlen(name)));put223(at+0x8c,unsigned(strlen(name)));put223(at+0x90,reinterpret_cast<uintptr_t>(name));put223(at+0x94,r);widget[0xf5]=1;};
 setup(finish,f,"finish_deployment");setup(pause,p,"battle_menu");
 entries[0]=f;put223(mptr+0x30,1);put223(mptr+0x34,reinterpret_cast<uintptr_t>(entries));put223(mptr+0x3c,1);put223(mptr+0x40,reinterpret_cast<uintptr_t>(entries));
std::map<uintptr_t,uintptr_t> m={{b+0x1bc8180,0x20000000},{0x20000000,b+0x170d284},{0x20000018,b+0x170d290},{0x2000010c,b+0x170d304},{0x20000110,0x21000000},{0x21000008,0x22000000},{0x220000b4,0x23000000},{0x23000014,3},{0x210281fc,0x24000000},{0x24000000,b+0x15d26fc},{0x240008e0,0x25000000},{0x240008cc,0x25000000},{0x25000000,b+0x15d1a74},{0x240008f8,0x26000000},{0x2102826c,0x27000000}};
 auto read=[&](uintptr_t a){auto i=m.find(a);return i==m.end()?uintptr_t(0):i->second;};

 recovery171();
 FakeHost host;Rts rts;Config cfg;cfg.community_rts=true;rts.configure(cfg);
 // Replay the old local close/open sequence with a failing second manifest.
 {
    Movement cold;SteamBackend campaign,battle;Frame frame;
    assert(campaign.select_context(Context::Campaign)&&campaign.initialize({&cold},"frontend.vdf",true));
    assert(campaign.sample(1000000,true,frame)&&campaign.close());
    assert(battle.select_context(Context::RTS)&&battle.initialize({&cold},"battle.vdf",true));
    for(unsigned i=0;i<1200;++i)assert(!battle.sample(1100000+i*10000,true,frame));
    assert(cold.manifests==2&&battle.close());
 }
 Movement api;SteamBackend backend;Frame initial;
 assert(backend.select_context(Context::Campaign)&&backend.initialize({&api},"frontend.vdf",true));
 assert(backend.sample(1000000,true,initial));
 remote155::Channel transport;
 using Result=remote155::Channel::Result;
 auto window=reinterpret_cast<HWND>(1);
 auto status=BackendState::Idle;
 uint64_t now=1000000; unsigned accepted=0;
 auto tick=[&](){
   auto pc=proof(host);pc.rts=deck181::battle_ready(b,read);
   pc.blocked=deck223::battle_modal(b,pc.rts&&deck181::in_deployment(b,read));
   assert(pc.rts&&m[0x23000014]==3);
   Frame sample;now+=10000;
   auto result=transport.receive(window,Context::RTS,[&]{return now;},sample,status);
   remote155::Channel::Request request;
   assert(transport.request(request)&&request.context==Context::RTS);
   assert(backend.select_context(request.context));
   Frame fresh;
   const bool good=backend.sample(now,true,fresh);
   assert(transport.publish(request,fresh,backend.state(),good));
   if(result!=Result::Ready){rts.reset(host);return;}
   ++accepted;rts.begin(pc,host,now);rts.sample(sample,pc,host,now);rts.finish(host,now);
 };
 // Steam can return data for valid handles before acknowledging the RTS set.
 api.deferred=4;
 for(int i=0;i<4;++i)tick();
 assert(!accepted&&api.current_set==12&&backend.state()==BackendState::WaitingBindings);
 api.r2=.9f;
 for(int i=0;i<5;++i)tick();
 api.r2=0;
 for(int i=0;i<5;++i)tick();
 assert(accepted&&api.current_set==13&&host.count('D')==0&&host.count('B')==0);
 api.buttons=bit(Button::RightPadTouch);
 for(int i=0;i<8;++i){api.point=0.08f*i;tick();}
 assert(host.count('P')>0);
 api.point=0;api.buttons=0;
 api.moving=true;
 for(int i=0;i<10;++i)tick();
 assert(host.count('M')>0);
 api.r2=0.9f;tick();api.r2=0;tick();tick();
 assert(host.count('D')==1&&host.count('U')==1);
 auto selections=host.count('D'),moves=host.count('M');entries[1]=p;put223(mptr+0x30,2);
 for(int i=0;i<30;++i){api.r2=i%2?.9f:0;tick();}
 assert(host.count('D')==selections&&host.count('M')==moves);
 assert(api.starts==1&&api.manifests==1&&!api.stops);
 assert(backend.close()&&api.stops==1);
 std::cout<<"PASS local phase 3: single reader, delayed activation, cursor, camera pan and one select/release before Start Battle; a separate pause blocked subsequent pan and selection.\n";
 }
 FreeLibrary(engine);return 0;
}
