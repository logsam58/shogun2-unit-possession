// Production solo wall hooks in separate recording and replay worlds.
// The virtual portal, request builder, route, cancellation, geometry and
// pipe advancement are original. Terrain and asynchronous solve are providers.
#define TRAVERSAL181_ENTRY unused_traversal181
#include "verify_network_traversal181.cpp"

#include "verify_legacy_route192.h"
namespace wall_test185 {
using namespace exactreplay147;
using P=NativeFixture100;
using Bytes=network_fixture181::Bytes;
struct World:traversal_test181::Rig {
    Bytes top=Bytes(0x60),scene=Bytes(0x400),ground=Bytes(0x100);
    unsigned recorder[32]{};
    uintptr_t slots[1]{P::ptr(squad)},member[1]{rider()};
    World(P& f,bool watch,unsigned kind):Rig(f,false,1){
        network181::reset();
        InterlockedExchange(&network_actor_lease,0);
        climb_reset97();
        proximity_records147[0]={};
        possession_lease.release();
        traversal_test181::wall_geometry(*this);
        const auto a=rider(),e=battle(),s=P::ptr(squad),sim=P::ptr(common),p=P::ptr(pipe);
        field<uintptr_t>(e,0x28248)=0;
        field<unsigned char>(e,0x28254)=watch?1:0;
        field<uintptr_t>(e,0x2825c)=uintptr_t(recorder);
        field<unsigned>(p,0x10)=0;
        field<unsigned>(p,0x40)=kind;
        field<uintptr_t>(p,0x2c)=P::ptr(top);
        field<uintptr_t>(P::ptr(top),0)=base+0x15de28c;
        field<uintptr_t>(P::ptr(top),4)=e;
        field<float>(P::ptr(top),8)=8;field<float>(P::ptr(top),0x10)=14;
        field<uintptr_t>(P::ptr(phase),0)=e;
        field<uintptr_t>(sim,0xb8)=P::ptr(f.point_manager);
        field<uintptr_t>(P::ptr(f.point_manager),0)=e;
        field<uintptr_t>(P::ptr(f.point_manager),4)=P::ptr(ground);
        field<uintptr_t>(sim,0)=P::ptr(scene);
        field<uintptr_t>(P::ptr(scene),8)=P::ptr(scene)+0x100;
        field<uintptr_t>(P::ptr(scene)+0x100,0xbc)=P::ptr(scene)+0x300;
        field<float>(sim,0x7c)=field<float>(sim,0x80)=-100000;
        field<float>(sim,0x84)=field<float>(sim,0x88)=100000;
        field<unsigned>(u(),0xb70)=1;field<uintptr_t>(u(),0xb74)=uintptr_t(slots);
        field<uintptr_t>(s,0)=base+0x15bb21c;field<uintptr_t>(s,4)=e;
        field<uintptr_t>(s,0x510)=u();field<unsigned>(s,8)=2;
        field<unsigned>(s,0x18)=1;field<uintptr_t>(s,0x1c)=uintptr_t(member);
        field<uintptr_t>(a,0x3b4)=s;field<uintptr_t>(P::ptr(mate),0x3b4)=0;
        field<uintptr_t>(a,0x24c)=a;field<uintptr_t>(a,0x2ec)=e;
        field<float>(a,0x48)=8;field<float>(a,0x4c)=20;field<float>(a,0x50)=9;
        field<unsigned>(a,0x1f0)=8;
        state->mode=watch?IDLE:POSSESSED;
        state->stop=state->release=state->aiming=state->weapon_phase=0;
        state->heartbeat=GetTickCount64();state->yaw=0;
        state->input=watch?BACKWARD:FORWARD;
        possessed=watch?0:a;unit=watch?0:u();environment=watch?0:e;
        if(watch)return;
        f.units[0]=u();
        field<uintptr_t>(P::ptr(f.holder),8)=a;
        field<uintptr_t>(P::ptr(f.peer_holder),8)=P::ptr(mate);
        field<uintptr_t>(P::ptr(f.view),0x6c)=e;
        field<uintptr_t>(P::ptr(f.camera),0x188)=a;
        field<uintptr_t>(P::ptr(f.manager),0x8e0)=P::ptr(f.camera);
        field<uintptr_t>(P::ptr(f.manager),0x8fc)=a;
        require(followed(a,true),"Missing local wall lease");
        state->lease_generation=possession_lease.generation;
        state->actor_id=person_id;state->unit_id=field<unsigned>(u(),4);
        proximity_records147[0]={e,P::ptr(phase),u(),a,P::ptr(config),0,s,field<unsigned>(u(),4),
                                 person_id,possession_lease.generation,0,false};
        require(proximity_independent200(a),"Missing live independent group");
    }
    void live(unsigned index){
        field<unsigned>(battle(),0x282bc)=index-1;recorder[0x14/4]=index-1;
        field<unsigned>(P::ptr(common),0x50)=index;
        replay147::observe_tick181(battle(),nullptr);
        field<unsigned>(battle(),0x282bc)=index;
        state->heartbeat=GetTickCount64();
        replay147::actor_scope={rider(),replay147::clock_actor(rider(),false)};
        require(replay147::actor_scope.occurrence==1&&replay185::capturing(battle()),"No live wall clock");
    }
    void play(unsigned index,const std::vector<Event>& trace){
        replay147::Batch batch{};
        for(auto event:trace)if(event.tick==index){
            unsigned char wire[frame_size]{};Event decoded{};
            require(encode(wire,event)&&decode(wire,sizeof wire,index,decoded)&&batch.push(decoded),
                    "Wall frame did not round-trip");
        }
        field<unsigned>(battle(),0x282bc)=index;field<unsigned>(P::ptr(common),0x50)=index;
        replay147::actor_scope={};
        replay147::set_playback(battle(),index,batch,true);
        require(!replay147::playback_failed,"Unconsumed prior wall action");
        if(replay147::actor_in_playback(rider())){
            const auto occurrence=replay147::clock_actor(rider(),true);
            replay_gait148(reinterpret_cast<void*>(rider()),occurrence,Boundary::before_motion);
        }
    }
    void attach(){
        const auto a=rider();
        field<uintptr_t>(a,0x18)=P::ptr(pipe);
        field<unsigned>(a,0x1f0)=68;field<unsigned char>(a,0xa1)=0;
        float point[4]{};
        reinterpret_cast<PipePoint97>(base+0x39a2e0)(definition.data(),point,.2f);
        for(unsigned i=0;i<3;++i){
            field<float>(a,0x48+i*4)=point[i];field<float>(a,0xd8+i*4)=0;
        }
        field<float>(a,0x20)=field<float>(a,0x24)=.2f;
        require(wall_subject97(a),"Missing attached subject");
    }
    traversal_test181::Progress step(){
        const auto a=rider(),p=P::ptr(pipe);
        auto motion=reinterpret_cast<void*>(a+0x14);
        const auto before=climb_steps97;
        pipe_advance_hook97(motion,nullptr,p,.35f);
        const auto progress=field<float>(a,0x20);
        pipe_advance_hook97(motion,nullptr,p,.15f);
        require(climb_steps97==before+1&&progress==field<float>(a,0x20),"Duplicate spent another step");
        const auto mode=pipe_mode_hook97(reinterpret_cast<void*>(a),nullptr,p);
        return {progress,field<float>(a,0xd8),field<float>(a,0xdc),field<float>(a,0xe0),mode};
    }
};
static void route(P& f,unsigned kind,bool replace){
    World live(f,false,kind);
    const auto before=traversal_test181::approaches;
    live.live(1);
    proximity_records147[0].joined=true;
    require(legacy_start192(live.rider())&&climb_align152&&!climb_entry153.started,"Staging failed");
    live.live(2);
    proximity_records147[0].joined=false;
    Wall97 legacy{};
    require(read_wall97(live.rider(),climb_entry153.pipe,legacy)&&legacy_approach192(live.rider(),legacy)&&climb_entry153.started&&traversal_test181::approaches==before+1,
            "Personal native route was not started");
    const auto speed=field<float>(live.rider(),0x438);
    live.live(3);
    if(replace)field<unsigned>(live.rider(),0x420)^=1;
    else climb_request199.set(possession_lease.generation,GetTickCount64());
    require(!climb_prepare97(live.rider())&&!climb_align152,"Route did not end");
    const auto trace=replay147::captured;
    require(!replay147::capture_failed&&trace.size()==6&&trace[1].kind==Kind::wall_route185&&
            trace[1].facing==2&&trace[3].facing==1&&trace[5].facing==(replace?3:0),"Incorrect route chronology");
    World watch(f,true,kind);
    watch.play(1,trace);
    require(climb_independent200(watch.rider())&&!climb_independent200(P::ptr(watch.mate)),
            "Staged route lost personal task protection");
    watch.play(2,trace);
    require(!replay147::playback_failed&&traversal_test181::approaches==before+2&&
            field<float>(watch.rider(),0x438)==speed&&!field<unsigned char>(watch.u(),0xfac),
            "Portal navigation policy or speed diverged");
    if(replace)field<unsigned>(watch.rider(),0x420)^=1;
    const auto goal=field<unsigned>(watch.rider(),0x420);
    watch.play(3,trace);
    require(!replay147::playback_failed&&!climb_independent200(watch.rider())&&
            (replace?field<unsigned>(watch.rider(),0x420)==goal:!field<unsigned>(watch.rider(),0x3bc)),
            "Route cancellation changed an unrelated goal or left the actor locked");
    watch.play(4,trace);
    {
        World stale(f,true,kind);
        field<float>(P::ptr(stale.nodes),0x40)=2;
        stale.play(1,trace);
        require(replay147::playback_failed&&!field<unsigned>(stale.rider(),0x3bc),"Wrong resource accepted");
    }
    {
        World stale(f,true,kind);
        stale.play(1,trace);
        field<unsigned>(P::ptr(stale.squad),8)=3;
        stale.play(2,trace);
        require(replay147::playback_failed&&!field<unsigned>(stale.rider(),0x3bc),"Regular squad claimed a route");
    }
}
static void traverse(P& f,unsigned kind){
    World live(f,false,kind);
    std::vector<traversal_test181::Progress> steps;
    unsigned tick=0;
    for(unsigned control:{unsigned(FORWARD),0u,unsigned(BACKWARD),0u,unsigned(FORWARD|BACKWARD)}){
        live.attach();live.live(++tick);
        state->input=control;
        require(climb_prepare97(live.rider())&&climb_owned97(live.rider(),P::ptr(live.pipe)),"Live wall unavailable");
        steps.push_back(live.step());
    }
    const auto trace=replay147::captured;
    require(!replay147::capture_failed&&trace.size()==20,"Missing wall step, repeat, mode or owner");
    World watch(f,true,kind);
    const auto count=climb_steps97;
    tick=0;
    for(const auto& expected:steps){
        watch.attach();watch.play(++tick,trace);
        const auto observed=watch.step();
        require(!replay147::playback_failed&&observed.p==expected.p&&observed.mode==expected.mode&&
                observed.x==expected.x&&observed.y==expected.y&&observed.z==expected.z,
                "Recorded step or direction diverged");
    }
    watch.play(6,trace);
    require(climb_steps97==count+5,"Wrong number of replay steps");
    World wrong(f,true,kind);
    wrong.attach();wrong.play(1,trace);
    field<float>(wrong.rider(),0x20)=.4f;
    pipe_advance_hook97(reinterpret_cast<void*>(wrong.rider()+0x14),nullptr,P::ptr(wrong.pipe),0);
    require(replay147::playback_failed&&climb_steps97==count+5,"Mismatched wall progress was overwritten");
}
}
#ifndef REPLAY_WALL185_ENTRY
#define REPLAY_WALL185_ENTRY main
#endif
int REPLAY_WALL185_ENTRY(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Unknown engine profile");
        NativeFixture100 f(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        traversal_test181::providers(f);
        traversal_test181::setup_paths(f);
        AddVectoredExceptionHandler(1,&traversal_test181::provider_exception);
        replay147::installed=true;
        for(unsigned kind:{11u,12u,13u,14u}){
            wall_test185::route(f,kind,false);
            wall_test185::route(f,kind,true);
            wall_test185::traverse(f,kind);
        }
        require(!traversal_test181::provider_faults,"Unexpected native fault");
        while(!blocks147.empty())free_words147(*blocks147.begin());
        std::cout<<"PASS "<<profile<<" siege replay. Four wall kinds, 8 staged and scoped routes, "
                   "cancel or replace, 20 advances, duplicates, holds and direction changes, "
                   "20 stale or invalid cases. Terrain and asynchronous path solve are providers.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
