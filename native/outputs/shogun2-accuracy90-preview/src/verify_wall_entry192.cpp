// Stock path follower, sort, front service, castle admission, actor attachment,
// movement mode and unlink. Only terrain, the graph result, external animation
// resources and event listeners are fixtures. No game process or window.
#define REPLAY_WALL185_ENTRY replay_suite185
#include "verify_replay_wall185.cpp"

namespace wall_test192 {
using namespace wall_test185;
using Q=void(__thiscall*)(void*);
using Join=void(__thiscall*)(void*,uintptr_t);
static unsigned solves,refusals;
static uintptr_t solver_origin;
static bool pending;

static uintptr_t ready;
static uintptr_t __fastcall solve(void*,void*,const void* request){
    ++solves;const auto r=uintptr_t(request);
    require(field<unsigned char>(r,0x34)==1&&field<unsigned char>(r,0x35)==1&&field<uintptr_t>(r,0x40)==0,"Permissions");
    if(refusals){--refusals;return 0;}
    if(solver_origin)require(field<float>(r,0x18)==field<float>(solver_origin,8),"Wrong neighboring portal");
    field<unsigned char>(ready,0x20)=pending?0:1;
    return ready;
}
static unsigned char modes[93*93*28]{};
static void __fastcall no_listener(void*,void*,uintptr_t){}
static uintptr_t __fastcall listener(void*,void*){
    static uintptr_t sink[]={0,uintptr_t(&no_listener),0,uintptr_t(&no_listener)};
    static uintptr_t table=uintptr_t(sink);
    return uintptr_t(&table);
}
static uintptr_t listen[]={0,uintptr_t(&listener)};
static void init(P& f){
    traversal_test181::providers(f);
    traversal_test181::setup_paths(f,reinterpret_cast<void*>(&solve));
    field<float>(base+0x1933488,0x5c)=1;
    // Empty, already-initialized scratch vectors in the private engine.
    field<int>(base,0x1a40594)=INT_MIN;
    field<int>(base,0x1a4c708)=INT_MIN;
    require(MH_Initialize()==MH_OK,"Hook initialize");
    create_siege_hooks97();
    require(MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Enable wall hooks");
}
struct Graph {
    Bytes bottom=Bytes(0x60),queue=Bytes(0x38),path=Bytes(0x100),edge=Bytes(0xa0),node=Bytes(0x28),target=Bytes(0x200),origin=Bytes(0x200);
    uintptr_t actor{},pipe{},q{},npc{},common{},battle{};
    Graph(traversal_test181::Rig& w){
        pending=false;solver_origin=0;refusals=0;
        actor=w.rider();pipe=P::ptr(w.pipe);q=P::ptr(queue);npc=P::ptr(w.mate);common=P::ptr(w.common);battle=w.battle();
        const auto b=P::ptr(bottom),t=field<uintptr_t>(pipe,0x2c);
        field<uintptr_t>(pipe,0x28)=b;
        field<uintptr_t>(b,0)=base+0x15de28c;field<uintptr_t>(b,4)=battle;
        field<float>(b,8)=8;field<float>(b,0xc)=20;field<float>(b,0x10)=10;
        field<float>(t,0xc)=28;
        field<uintptr_t>(pipe,0x3c)=q;field<float>(pipe,0x38)=1;
        reinterpret_cast<Join>(base+0x35a2f0)(queue.data(),pipe);
        ready=P::ptr(path);
        const auto e=P::ptr(edge),n=P::ptr(node),to=P::ptr(target),from=P::ptr(origin);
        field<uintptr_t>(ready,4)=battle;field<unsigned>(ready,8)=2;
        field<unsigned char>(ready,0x20)=1;field<unsigned char>(ready,0x21)=1;
        field<uintptr_t>(ready,0x6c)=n;field<unsigned char>(ready,0x76)=1;
        field<uintptr_t>(n,8)=e;
        field<uintptr_t>(e,0x10)=pipe;field<uintptr_t>(e,0x14)=from;field<uintptr_t>(e,0x18)=to;field<unsigned>(e,8)=4;
        for(auto x:{from,to}){field<uintptr_t>(x,0xc)=base+0x15e7fd0;field<unsigned char>(x,0x10)=1;}
        for(auto a:{actor,npc}){
            field<uintptr_t>(a,0x14)=base+0x15d038c; field<uintptr_t>(a,0x3c0)=battle;
            field<float>(a,0x48)=8;field<float>(a,0x4c)=20;field<float>(a,0x50)=a==actor?9.83f:9.97f;
            field<float>(a,0x58)=.32f;
            std::memcpy(reinterpret_cast<void*>(a+0x524),reinterpret_cast<void*>(a+0x48),12);
            field<unsigned char>(a,0x120)=1;
            field<unsigned char>(a,0xf0)=1;
            field<float>(a,0x1bc)=1;
            field<uintptr_t>(a,0xf8)=uintptr_t(listen);field<uintptr_t>(a,0x240)=uintptr_t(modes);
        }
        field<uintptr_t>(npc,0)=field<uintptr_t>(actor,0);
        field<uintptr_t>(npc,0x28)=battle;field<uintptr_t>(npc,0x214)=w.u();
        field<unsigned>(npc,0x1c8)=177;
        field<unsigned>(common,0x48)=1;
        field<unsigned>(actor,0x1f0)=8;field<unsigned>(npc,0x1f0)=8;
    }
    void press(){
        state->heartbeat=GetTickCount64();
        climb_request199.set(possession_lease.generation,GetTickCount64());
    }
    void start(){
        press();
        require(climb_prepare97(actor)&&attached(actor)&&!climb_align152,"No immediate wall entry");
    }
    void legacy(){
        require(legacy_start192(actor)&&climb_align152&&climb_entry153.started,"Legacy approach");
    }
    bool queued()const{
        return field<uintptr_t>(actor,0x184)==q&&field<uintptr_t>(actor,0x3dc)==pipe&&
               field<unsigned>(actor,0x3bc)==4&&!field<uintptr_t>(actor,0x18);
    }
    bool attached(uintptr_t a)const{
        return field<uintptr_t>(a,0x18)==pipe&&!field<uintptr_t>(a,0x184)&&
               field<unsigned>(a,0x1f0)>=68&&field<unsigned>(a,0x1f0)<=71;
    }
    void tick(){
        ++field<unsigned>(common,0x50);
        reinterpret_cast<Q>(base+0x3ab370)(reinterpret_cast<void*>(pipe));
    }
    void integrate(){
        // Apply only the displacements generated by the original pipe update.
        for(unsigned i=0;i<3;++i)
            field<float>(actor,0x48+i*4)+=field<float>(actor,0xd8+i*4);
    }
    void join(uintptr_t a){reinterpret_cast<Join>(base+0x39dcf0)(reinterpret_cast<void*>(pipe),a);}
    void process(){reinterpret_cast<Q>(base+0x3aaa00)(queue.data());}
};

struct Count {unsigned first{},player{},calls{},longest{};};
static Count trials(P& f,bool crowded){
    Count result{};
    for(unsigned kind:{11u,12u,13u,14u})for(unsigned seed=1;seed<=128;++seed){
        World w(f,false,kind);Graph g(w);
        if(crowded)g.join(g.npc);
        g.legacy();
        require(g.queued(),"Original follower did not reach queue");
        field<unsigned>(g.common,0x48)=seed;
        const auto x=field<float>(g.actor,0x50);
        unsigned n=0;
        do{++n;g.process();}while(!g.attached(g.actor)&&!g.attached(g.npc)&&n<120);
        require(g.attached(g.actor)!=g.attached(g.npc),"Expected a single admitted actor");
        require(field<float>(g.actor,0x50)==x,"Admission moved the soldier");
        result.calls+=n;result.longest=std::max(n,result.longest);
        if(g.attached(g.actor)){
            ++result.player;
            if(n==1)++result.first;
            if(crowded)require(field<uintptr_t>(g.q,4)==g.npc&&field<uintptr_t>(g.npc,0x184)==g.q,
                "Waiting actor lost its place");
        }
    }
    return result;
}
static void compare(P& f){
    // Same request and graph with the two priority hooks off and on.
    for(bool priority:{false,true}){
        for(auto site:{0x3973a0u,0x363f60u}){
            auto address=reinterpret_cast<void*>(base+site);
            require((priority?MH_EnableHook(address):MH_DisableHook(address))==MH_OK,"Priority toggle");
        }
        for(bool crowded:{false,true}){
            const auto result=trials(f,crowded);
            std::cout<<"priority="<<priority<<" closer_npc="<<crowded<<" attempts=512 first_update="<<result.first
                <<" player_first="<<result.player<<" service_calls="<<result.calls<<" longest="<<result.longest<<'\n';
            if(priority)require(result.first==512&&result.player==512&&result.longest==1,"Player left waiting");
            else require(result.first==(crowded?0u:64u)&&result.player==(crowded?0u:512u)&&
                         result.longest==45,"Original distance sort or castle chance changed");
        }
    }
}
static void follow(P& f,unsigned kind,unsigned role){
    World w(f,false,kind);Graph g(w);
    const auto a=g.actor,p=g.pipe;
    field<uintptr_t>(a,0)=base+role;
    auto third=w.mate;
    const auto other=P::ptr(third);
    field<float>(other,0x50)=9.91f;field<unsigned>(other,0x1c8)=244;
    g.join(g.npc);g.join(other);g.start();
    field<unsigned char>(g.npc,0x11f)=1;
    require(g.attached(a),"Missing native attachment");
    state->input=0;
    g.tick();g.integrate();
    require(g.attached(a)&&field<uintptr_t>(p,0x18)==a&&field<unsigned>(p,0x1c)==1&&
            field<uintptr_t>(g.q,4)==g.npc&&field<uintptr_t>(g.npc,0x18c)==other&&
            field<uintptr_t>(other,0x188)==g.npc&&!field<uintptr_t>(g.npc,0x188),
            "Native reorder lost or displaced waiters");
    const auto before=field<float>(a,0x20);
    for(int i=0;i<20;++i){
        state->heartbeat=GetTickCount64();
        require(climb_prepare97(a)&&!climb_align152&&wall_subject97(a),"Missing personal traversal");
        g.tick();g.integrate();
        require(std::abs(field<float>(a,0x20)-before)<.0001f&&!g.attached(g.npc),"Held player moved or overlapped at "+std::to_string(i)+" before "+std::to_string(before)+" after "+std::to_string(field<float>(a,0x20))+" npc "+std::to_string(g.attached(g.npc)));
    }
    state->input=FORWARD;
    for(unsigned i=0;i<240&&!g.attached(g.npc);++i){
        state->heartbeat=GetTickCount64();
        require(climb_prepare97(a)&&wall_subject97(a),"Native wall ownership");
        g.tick();g.integrate();
        if(i==0)require(field<float>(a,0x20)>before&&field<float>(a,0x4c)>20.f,"Forward did not climb");
    }
    require(g.attached(a)&&g.attached(g.npc)&&field<unsigned>(p,0x1c)==2&&
            field<uintptr_t>(g.q,4)==other&&field<uintptr_t>(other,0x184)==g.q&&
            !field<uintptr_t>(other,0x188)&&!field<uintptr_t>(other,0x18c),"Closest NPC did not follow");
}
static void cancel(P& f,unsigned kind,bool arrived){
    World w(f,false,kind);Graph g(w);
    const auto a=g.actor;
    g.join(g.npc);g.legacy();require(g.queued(),"Missing cancel turn");
    field<unsigned char>(a,0x11f)=arrived?1:0;
    g.press();
    require(!climb_prepare97(a)&&!climb_align152&&!keyboard_wall98&&!field<uintptr_t>(a,0x184)&&
            !field<uintptr_t>(a,0x188)&&!field<uintptr_t>(a,0x18c)&&!field<uintptr_t>(a,0x3dc)&&
            !field<unsigned>(a,0x3bc)&&field<uintptr_t>(g.q,4)==g.npc&&!field<uintptr_t>(g.npc,0x188),
            "Cancel left a waiter or took away NPC turn");
    for(unsigned i=0;i<120&&!g.attached(g.npc);++i)g.process();
    require(g.attached(g.npc)&&!field<uintptr_t>(a,0x18)&&!field<uintptr_t>(g.q,4),"Canceled player still climbed");
}
static void arrival(P& f,unsigned kind){
    World w(f,false,kind);Graph g(w);
    const auto a=g.actor;
    field<float>(a,0x50)=9;
    field<float>(a,0x52c)=9;
    pending=true;g.join(g.npc);g.legacy();
    require(!g.queued()&&field<unsigned>(a,0x3bc)==2,"Pending solve skipped");
    field<unsigned char>(ready,0x20)=1;
    reinterpret_cast<Q>(base+0x3df3f0)(reinterpret_cast<void*>(a));
    require(g.queued(),"Asynchronous route did not reach queue");
    g.process();
    require(g.queued()&&!g.attached(g.npc)&&field<unsigned char>(a,0xf5)&&
            field<float>(a,0x50)==9&&field<float>(a,0x174)==10,"Premature or missing approach");
    // Supply the ground position after walking to the original queue target.
    field<float>(a,0x50)=9.8f;
    g.process();
    require(g.attached(a)&&!g.attached(g.npc),"Did not enter on arrival");
}

// No local camera, mouse or Steam Input state. Use the regular received
// command and original member-transfer boundary for each seat.
static void ordered(traversal_test181::Rig& r,unsigned seat){
    Graph g(r);
    const auto primary=field<uintptr_t>(r.u(),0xb9c);
    const auto tick=[&](){
        ++field<unsigned>(g.common,0x50);
        unit_tick130(reinterpret_cast<void*>(r.u()),nullptr);
        require(field<uintptr_t>(r.u(),0xb9c)==primary&&field<uintptr_t>(g.npc,0x3b4)==primary&&
                !field<unsigned char>(r.u(),0xfac),"Shared entry moved the formation");
    };
    const auto press=[&](){
        r.select();network181::receive(seat,r.message(coop181::Kind::Climb));r.publish();tick();
    };
    r.pose(0,0,0);g.join(g.npc);press();
    require(!possessed&&g.attached(g.actor)&&network_approach181::personal(g.actor)&&
            field<uintptr_t>(g.q,4)==g.npc,"Ordered player did not board first");
    tick();r.pose(FORWARD,0,0);
    const auto before=climb_steps97;
    g.tick();g.integrate();
    require(climb_steps97==before+1&&field<float>(g.actor,0x4c)>20.f&&!g.attached(g.npc),
            "Missing ordered ascent");
    // Leave the mapped actor off the pipe before returning the temporary
    // subgroup to the fixture's stock release/retirement assertions.
    uintptr_t cell{},grid[10]{uintptr_t(&cell)},link[7]{};
    field<uintptr_t>(g.actor,0xac)=uintptr_t(link);
    field<uintptr_t>(g.common,0xa8)=uintptr_t(grid);
    field<float>(uintptr_t(grid),0x24)=1;
    const float landing[]{8,20,9};
    // The crest caller at 3e8c25 passes four stack arguments (RET 0x10).
    reinterpret_cast<NativeReset97>(base+0x3988e0)(reinterpret_cast<void*>(g.actor),landing,0,0,1);
    field<unsigned char>(g.actor,0xa1)=1;
    field<unsigned>(g.actor,0x1f0)=8;
    tick();
    require(!network_approach181::claimed(g.actor),"Detached peer retained its claim");
    reinterpret_cast<Q>(base+0x39f720)(reinterpret_cast<void*>(g.actor));
    field<uintptr_t>(g.actor,0xac)=field<uintptr_t>(g.common,0xa8)=0;
}
static void playback(P& f,unsigned kind){
    using namespace exactreplay147;
    World live(f,false,kind);
    Graph g(live);live.live(1);g.join(g.npc);g.legacy();g.process();
    require(!replay147::capture_failed&&g.attached(g.actor),"Recording failed to take first turn");
    auto trace=replay147::captured;
    unsigned starts=0;
    for(const auto& e:trace)if(e.kind==Kind::wall_route185&&e.facing==replay_wall185::Start){
        require(e.source==192,"Recording omitted wall priority");++starts;
    }
    require(starts==1,"Wrong start count");
    World watch(f,true,kind);
    Graph copy(watch);copy.join(copy.npc);watch.play(1,trace);
    require(!replay147::playback_failed&&copy.queued(),"Playback did not reproduce the route");
    copy.process();
    require(!replay147::playback_failed&&copy.attached(copy.actor)&&field<uintptr_t>(copy.q,4)==copy.npc,
            "Playback lost queue priority");
    // Older recordings have no priority marker and no immediate mode event.
    for(auto& event:trace)if(event.kind==Kind::wall_route185)event.source=0;
    trace.erase(std::remove_if(trace.begin(),trace.end(),[](const Event& e){return e.kind==Kind::wall_mode185;}),trace.end());
    World legacy(f,true,kind);
    Graph normal(legacy);normal.join(normal.npc);legacy.play(1,trace);
    require(!replay147::playback_failed&&normal.queued(),"Legacy route rejected");
    for(int i=0;i<120&&!normal.attached(normal.npc);++i)normal.process();
    require(normal.queued()&&normal.attached(normal.npc)&&!replay147::playback_failed,
            "Legacy recording used new priority");
}

// A second registered entrance 60 cm to the side. Only the left-hand
// entrance (g.pipe) returns a usable edge in this private graph.
struct Neighbor {
    Bytes pipe,top,bottom,definition,nodes;
    uintptr_t table[2],queue[3];
    Neighbor(World& w,Graph& g):pipe(w.pipe),top(w.top),bottom(g.bottom),definition(w.definition),nodes(w.nodes),
        table{P::ptr(pipe),g.pipe},queue{base+0x15de698,0,P::ptr(pipe)}{
        const auto p=table[0],ph=P::ptr(w.phase);
        field<unsigned>(ph,0x2fc)=field<unsigned>(ph,0x300)=2;
        field<uintptr_t>(ph,0x304)=uintptr_t(table);
        field<unsigned>(p,0x10)=67;
        field<uintptr_t>(p,0x28)=P::ptr(bottom);field<uintptr_t>(p,0x2c)=P::ptr(top);
        field<uintptr_t>(p,0x34)=P::ptr(definition);field<uintptr_t>(p,0x3c)=uintptr_t(queue);
        field<uintptr_t>(P::ptr(definition),0x18)=P::ptr(nodes);
        for(auto point:{P::ptr(top),P::ptr(bottom)})field<float>(point,8)=8.6f;
        for(unsigned i=0;i<4;++i)for(unsigned offset:{4u,0x14u,0x24u,0x30u})
            field<float>(P::ptr(nodes)+i*72,offset)=8.6f;
        field<float>(g.actor,0x48)=field<float>(g.actor,0x524)=8.6f;
    }
};
static void occupied(P& f,unsigned kind){
    World w(f,false,kind);Graph g(w);
    g.join(g.npc);
    for(unsigned i=0;i<120&&!g.attached(g.npc);++i)g.process();
    require(g.attached(g.npc),"No NPC climbing first");
    g.press();require(climb_prepare97(g.actor)&&climb_align152,"Hold for real climber");
    g.tick();
    require(!g.attached(g.actor)&&g.attached(g.npc),"Displaced actor already climbing");
    // Advance the NPC until the entrance clears, using original updates.
    for(int i=0;i<350&&!g.attached(g.actor);++i){
        state->heartbeat=GetTickCount64();
        require(climb_prepare97(g.actor),"Timed out behind an NPC already ascending at tick "+std::to_string(i));
        g.tick();
        for(unsigned j=0;j<3;++j)field<float>(g.npc,0x48+j*4)+=field<float>(g.npc,0xd8+j*4);
    }
    require(g.attached(g.actor)&&g.attached(g.npc)&&field<float>(g.npc,0x20)>.22f,
            "Occupied lane failed to clear safely");
}
static void ordinary(P& f,unsigned kind,unsigned scenario){
    World w(f,false,kind);Graph g(w);
    g.join(g.npc);g.legacy();
    if(scenario==0)state->release=1;
    if(scenario==1)++climb_entry153.generation;
    if(scenario==2)++field<unsigned>(g.actor,0x1c8);
    if(scenario==3)field<float>(g.actor,0x420)=2;
    if(scenario==4)field<unsigned>(g.pipe,0x10)=139;
    if(scenario==5)state->heartbeat=GetTickCount64()-800;
    for(int i=0;i<120&&!g.attached(g.npc);++i)g.process();
    require(g.queued()&&g.attached(g.npc),"Stale player received priority");
}

static void line(P& f,unsigned kind){
    World w(f,false,kind);Graph g(w);
    std::vector<Bytes> waiters(16,w.mate);
    // The player is last by distance, with several waiters already at
    // their mark. After the player enters, Shogun owns all 16 queue links.
    field<float>(g.actor,0x50)=9.56f;
    for(unsigned i=0;i<waiters.size();++i){
        auto npc=P::ptr(waiters[i]);
        field<unsigned>(npc,0x1c8)=300+i;
        field<float>(npc,0x50)=9.98f-.024f*float(i);
        field<unsigned char>(npc,0x11f)=i%2;
        g.join(npc);
    }
    g.start();g.tick();
    require(g.attached(g.actor)&&field<unsigned>(g.pipe,0x1c)==1,"Did not go first at full entry");
    auto next=field<uintptr_t>(g.q,4);
    uintptr_t prev=0;
    for(auto& npc:waiters){
        require(next==P::ptr(npc)&&field<uintptr_t>(next,0x188)==prev&&field<uintptr_t>(next,0x184)==g.q&&
                !field<uintptr_t>(next,0x18),"NPC queue did not survive player entry");
        prev=next;next=field<uintptr_t>(next,0x18c);
    }
    require(!next,"Unexpected extra waiter");
}
static void playback_neighbor(P& f,unsigned kind){
    World live(f,false,kind);Graph g(live);Neighbor side(live,g);
    live.live(1);g.join(g.npc);refusals=1;g.legacy();
    require(g.queued()&&climb_entry153.retried,"Did not record retry");
    live.live(2);
    field<float>(g.actor,0x48)=8.14f;g.process();
    const auto trace=replay147::captured;
    require(!replay147::capture_failed&&g.attached(g.actor)&&trace.size()>=7,"Recorded retry failed");
    World watch(f,true,kind);Graph copy(watch);Neighbor duplicate(watch,copy);
    copy.join(copy.npc);refusals=1;
    watch.play(1,trace);
    require(copy.queued()&&!replay147::playback_failed,"Replay changed the neighboring wall");
    watch.play(2,trace);
    field<float>(copy.actor,0x48)=8.14f;copy.process();
    require(!replay147::playback_failed&&copy.attached(copy.actor)&&field<uintptr_t>(copy.q,4)==copy.npc,
            "Replay lost priority between frames");
}

static void subgroup(P& f,unsigned kind,bool cancel){
    // F/A can precede the next unit tick. Seed 20 would admit an
    // ordinary NPC immediately while that one-member group is forming.
    World live(f,false,kind);Graph g(live);
    live.live(1);g.join(g.npc);proximity_records147[0].joined=true;
    g.press();
    require(climb_prepare97(g.actor)&&climb_align152&&!climb_entry153.started,"No group request");
    field<unsigned>(g.common,0x48)=20;
    g.process();
    require(field<uintptr_t>(g.q,4)==g.npc&&!g.attached(g.actor)&&!g.attached(g.npc),
            "Lost turn between request and group transfer");
    live.live(2);
    if(cancel)g.press();else proximity_records147[0].joined=false;
    require(climb_prepare97(g.actor)==!cancel,"Wrong delayed start result");
    g.process();
    require(g.attached(cancel?g.npc:g.actor)&&!g.attached(cancel?g.actor:g.npc)&&
            !replay147::capture_failed,"Wrong first player after subgroup creation or cancellation");
    const auto trace=replay147::captured;
    World watch(f,true,kind);Graph copy(watch);
    copy.join(copy.npc);watch.play(1,trace);
    field<unsigned>(copy.common,0x48)=20;
    copy.process();
    require(!copy.attached(copy.npc)&&!replay147::playback_failed,"Replay lost pre-transfer turn");
    watch.play(2,trace);copy.process();
    require(copy.attached(cancel?copy.npc:copy.actor)&&!copy.attached(cancel?copy.actor:copy.npc)&&
            !replay147::playback_failed,"Subgroup replay diverged");
}

static void lock_lane(P& f,unsigned kind){
    // Closer entrance at x=8.6, soldier looking directly at x=8.
    World w(f,false,kind);Graph g(w);Neighbor side(w,g);
    const auto a=g.actor;
    field<float>(a,0x50)=9;
    state->yaw=std::atan2(-.6f,1.f);
    const auto before=solves;
    g.join(g.npc);refusals=99;
    proximity_records147[0].joined=true;
    g.press();
    require(climb_prepare97(a)&&climb_align152&&climb_entry153.pipe==g.pipe,"Wrong facing lane");
    field<unsigned>(g.common,0x48)=20;
    g.process();
    require(!g.attached(g.npc),"NPC took turn during handoff");
    state->yaw=0;state->aiming=1;state->fire_request=1;
    for(unsigned i=0;i<4;++i){
        ++field<unsigned>(g.common,0x50);
        require(climb_prepare97(a)&&!state->aiming&&!state->fire_request,"Lost staged ownership");
    }
    proximity_records147[0].joined=false;
    require(climb_prepare97(a)&&g.attached(a)&&solves==before&&field<uintptr_t>(g.q,4)==g.npc,
            "Shifted to neighbor, lost waiter or called solver");
}
static void queue_takeover(P& f,unsigned kind){
    World w(f,false,kind);Graph g(w);
    g.join(g.npc);g.legacy();
    require(g.queued(),"Missing preexisting queue");
    // Simulate taking control of a soldier with his own native turn.
    climb_reset97();
    g.start();
    require(g.attached(g.actor)&&!field<uintptr_t>(g.actor,0x184)&&field<uintptr_t>(g.q,4)==g.npc&&
            !field<uintptr_t>(g.npc,0x188)&&!field<uintptr_t>(g.npc,0x18c),"Invalid waiter chain");
}
static void limits(P& f,unsigned kind){
    for(int scenario=0;scenario<7;++scenario){
        World w(f,false,kind);Graph g(w);
        const auto a=g.actor;
        unsigned gate[10]{};uintptr_t handle=uintptr_t(gate);
        if(scenario==0)field<float>(a,0x4c)=21.3f;
        if(scenario==1)field<unsigned char>(g.pipe,4)=0;
        if(scenario==2)field<uintptr_t>(P::ptr(g.bottom),0x14)=uintptr_t(&handle);
        if(scenario==3)field<uintptr_t>(a,0x210)=g.npc;
        if(scenario==4)field<unsigned char>(a,0xf0)=0;
        if(scenario==5)field<uintptr_t>(g.pipe,0x28)=0;
        if(scenario==6)state->yaw=3.14159265f;
        g.press();require(!climb_prepare97(a)&&!climb_align152&&!g.attached(a),"Unsafe entry");
    }
}
static void direct(P& f,unsigned kind){
    for(float z:{7.699f,7.70f,8.3f,9.55f,9.99f,10.f,10.2f,10.91f,11.2f,12.31f}){
        World w(f,false,kind);Graph g(w);
        const auto a=g.actor;
        field<float>(a,0x50)=z;g.join(g.npc);
        const auto before=solves;
        const bool in=z>=7.7f&&z<=12.3f;
        Wall97 choice{};
        require(wall_entry192::aimed(a,0,choice)==in,"Prompt reach mismatch at "+std::to_string(z));
        require(!wall_entry192::aimed(a,3.14159265f,choice),"Wall behind offered");
        g.press();require(climb_prepare97(a)==in,"Press reach mismatch");
        require(solves==before&&!climb_align152&&g.attached(a)==in&&field<uintptr_t>(g.q,4)==g.npc,"Detour, queue or residual approach");
        if(in){
            state->input=FORWARD;g.tick();g.integrate();
            require(field<float>(a,0x4c)>20&&!g.attached(g.npc),"Missing first climb step");
            for(int i=0;i<240&&!g.attached(g.npc);++i){state->heartbeat=GetTickCount64();g.tick();g.integrate();}
            require(g.attached(g.npc)&&g.attached(a),"Waiting soldier did not follow");
        }
    }
}
static void direct_replay(P& f,unsigned kind){
    World live(f,false,kind);Graph g(live);live.live(1);g.join(g.npc);g.press();
    require(climb_prepare97(g.actor)&&g.attached(g.actor)&&!replay147::capture_failed,"No direct recording");
    const auto trace=replay147::captured;
    World watch(f,true,kind);Graph copy(watch);copy.join(copy.npc);watch.play(1,trace);
    require(!replay147::playback_failed&&copy.attached(copy.actor)&&field<uintptr_t>(copy.q,4)==copy.npc,"No direct playback");
}
static void run(P& f){
    compare(f);
    for(unsigned kind:{11u,12u,13u,14u}){
        direct(f,kind);lock_lane(f,kind);queue_takeover(f,kind);limits(f,kind);
        occupied(f,kind);line(f,kind);
        for(auto role:{0x15dfec8u,0x15dbd68u,0x15dbfb4u})follow(f,kind,role);
        for(bool arrived:{false,true})cancel(f,kind,arrived);
        arrival(f,kind);
        for(unsigned scenario=0;scenario<6;++scenario)ordinary(f,kind,scenario);
    }
    for(unsigned seat:{0u,1u})traversal_test181::approach(f,seat,false,&ordered);
    std::cout<<"PASS facing, range, native attach and NPC next\n"<<std::flush;
    replay147::installed=true;
    for(unsigned kind:{11u,12u,13u,14u}){playback(f,kind);playback_neighbor(f,kind);direct_replay(f,kind);subgroup(f,kind,false);subgroup(f,kind,true);}
    replay147::installed=false;replay147::actor_scope={};
    std::cout<<"PASS direct replay and delayed group\n"<<std::flush;
}
}
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Engine profile");
        NativeFixture100 f(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        auto observer=AddVectoredExceptionHandler(1,&traversal_test181::provider_exception);
        require(observer!=nullptr,"Fixture fault monitor");
        unsigned char saved[2][16]{};
        const unsigned sites[]{0x3973a0,0x363f60};
        for(unsigned i=0;i<2;++i)std::memcpy(saved[i],reinterpret_cast<void*>(base+sites[i]),16);
        wall_test192::init(f);
        wall_test192::run(f);
        require(!traversal_test181::provider_faults,"Unexpected fixture fault");
        require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK&&MH_Uninitialize()==MH_OK,"Restore wall hooks");
        for(unsigned i=0;i<2;++i)
            require(!std::memcmp(saved[i],reinterpret_cast<void*>(base+sites[i]),16),"Priority hook restoration");
        if(climb_shared97)UnmapViewOfFile(climb_shared97);
        if(climb_mapping97)CloseHandle(climb_mapping97);
        RemoveVectoredExceptionHandler(observer);
        while(!blocks147.empty())free_words147(*blocks147.begin());
        std::cout<<"PASS "<<profile<<" direct wall entry, full queue, ascent, NPC follow-through, both seats, legacy replay and hook restoration. Private terrain.\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
