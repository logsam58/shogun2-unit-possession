// A hidden message-only fixture supplies the existing writer's thread ID.
// No game window, input injection, device registration or disk recording.
#define DELIVERY181_ENTRY unused_delivery191_trace
#include "verify_network_delivery181.cpp"
#include <thread>

namespace observations191 {
using namespace delivery181;
namespace diag=phase191::diagnostic;
using phase191::Request;
using phase191::Gate;
using phase191::Digest;
using diag::recorder;
static constexpr unsigned signature=7612;
struct View {
    diag::Store* p{};
    explicit View(Gate gate){
        wchar_t name[96]{};
        swprintf_s(name,L"Local\\Shogun2Testing191-%lu",GetCurrentProcessId());
        HANDLE map=OpenFileMappingW(FILE_MAP_READ,FALSE,name);
        require(map!=nullptr,"missing shared memory");
        p=static_cast<diag::Store*>(MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(diag::Store)));
        CloseHandle(map);
        require(p && p->header.signature==diag::magic && p->header.schema==phase191::version &&
                p->header.decision==unsigned(gate) && p->header.frequency &&
                p->header.pid==GetCurrentProcessId() && p->header.opened,"header");
    }
    unsigned count(diag::Type type) const {
        unsigned n{};
        for(LONG i=0;i<p->header.stage_count;++i) n+=p->log[i].type==unsigned(type);
        return n;
    }
    void dump(const char* path) const {
        // All exports from this executable are indelibly marked synthetic.
        auto copy=std::make_unique<diag::Store>();
        std::memcpy(copy.get(),p,sizeof *p);copy->header.reserved[0]=1;
        auto file=CreateFileA(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        require(file!=INVALID_HANDLE_VALUE,"fixture destination must be new");
        DWORD n{};
        const bool saved=WriteFile(file,copy.get(),sizeof *p,&n,nullptr)!=0;
        CloseHandle(file);
        require(saved && n==sizeof *p,"short fixture output");
    }
    ~View(){if(p)UnmapViewOfFile(p);}
};
static Bytes roundtrip(unsigned local){
    Campaign a(local!=0);
    const auto b=a.battle;
    auto& trace=recorder;
    network181::reset();
    commander76::installed=1;network181::connected=1;network181::qte_signature=signature;
    const auto fp=coop181::mix(coop181::mix(build,commander76::update_operations?1u:0u),signature);
    a.fingerprint=fp;
    field<unsigned>(a.roster(),0x7c0)=2;
    field<uintptr_t>(b.session,0x596d0)=b.environment;
    field<uintptr_t>(b.common,0xb4)=b.common+0x100;
    field<unsigned>(b.common+0x100,0x14)=6;
    Bytes system(0x80),scheduler(0x1b00),queue(QUEUE_CAPACITY+8);
    field<uintptr_t>(b.session,0x2be50)=P::ptr(system);
    field<unsigned>(P::ptr(system),0)=connection(local);
    field<uintptr_t>(P::ptr(system),0x6c)=P::ptr(scheduler);
    field<uintptr_t>(P::ptr(scheduler),0x30)=b.session;
    for(auto offset:{0x18dc,0x18e0,0x1a80})field<unsigned>(P::ptr(scheduler),offset)=
        offset==0x18dc?14:offset==0x18e0?12:2;
    field<uintptr_t>(b.environment,0x28048)=P::ptr(queue);
    unsigned slot{},phase{};
    require(witness191::land(b,slot,phase) && slot==local && phase==6,"positive land guard");
    for(auto field_to_clear:{b.session+0x596d0,b.environment+0x28248,b.common+0xb4,a.roster()+0x9c}){
        auto& value=field<unsigned>(field_to_clear,0);
        const auto prev=value;
        value=0;
        require(!witness191::land(b,slot,phase),"foreign or empty battle");
        value=prev;
    }
    field<unsigned char>(b.environment,0x28254)=1;
    require(!witness191::land(b,slot,phase),"replay");
    field<unsigned char>(b.environment,0x28254)=0;
    field<unsigned>(P::ptr(a.held),0x64)=1;
    require(!witness191::land(b,slot,phase),"ship");
    field<unsigned>(P::ptr(a.held),0x64)=0;
    field<unsigned>(a.roster(),0x7c0)=3;
    require(!witness191::land(b,slot,phase),"third player");
    field<unsigned>(a.roster(),0x7c0)=2;
    auto h=hello(0,3,1,1),g=hello(1,3,1,1);
    h.build=g.build=fp;
    a.receive(1,3,{encode(0,{h},true),encode(1,{g},true)},Campaign::tick);
    require(!trace.sample() && !a.world,"trace on before match");
    h.cohort=g.cohort=a.actual.digest;
    h.serial=g.serial=2;h.tick=g.tick=2;
    a.receive(2,3,{encode(0,{h},true),encode(1,{g},true)},Campaign::tick);
    require(bool(a.world),"handshake failed");
    auto start=action(h,Kind::Begin,3,1),run=action(h,Kind::Pose,4,4);
    run.data[0]=FORWARD|RUN;run.data[1]=run.data[2]=0;run.data[3]=coop181::TimedTravel;
    a.receive(3,3,{encode(0,{start,run},true)},Campaign::tick);
    require(a.world.players[0].controls==(FORWARD|RUN),"missing movement");
    require(bool(trace.sample())==trace.on(),"incorrect reader state");
    // Deliberately independent events. The first never reaches the queue.
    trace.mark(diag::Raw,{diag::Halt,1});
    trace.poll(true,{FORWARD|RUN,2});
    trace.mark(diag::Raw,{diag::Forward,1});
    trace.mark(diag::Window,{diag::Forward,1});
    unsigned char keys[256]{};
    keys[0x11]=128;
    trace.keyboard(keys,diag::timestamp());
    trace.keyboard(keys,diag::timestamp());
    deck174::Frame pad{};
    pad.sequence=12;pad.left_stick.x=-.4f;pad.left_trigger=1.f;
    trace.pad(pad,unsigned(deck174::Context::RTS),diag::timestamp());
    trace.poll(false,{});
    motion_record191(P::ptr(a.human),diag::Intent);
    motion_record191(P::ptr(a.human),diag::Integrated);
    auto& sender=network181::sender;
    sender={};sender.nonce=local?g.nonce:h.nonce;sender.battle=b;
    sender.epoch=network181::epoch;sender.slot=local;sender.serial=local?2:4;
    auto& used=field<unsigned>(P::ptr(queue)+4,QUEUE_CAPACITY);
    unsigned words[]{coop181::version,3};
    used=coop181::wire_bytes-512;
    const auto view=network181::read();
    require(!network181::send(view,Kind::Hello,words,2) && used==coop181::wire_bytes-512,"backpressure");
    used=0;
    require(network181::send(view,Kind::Hello,words,2),"window append");
    witness191::window(view);
    Action sent{};
    require(coop181::parse(queue.data()+4,used,sent),"written BCQ");
    auto reached=encode(local,{sent},true);
    a.receive(4,3,{reached},Campaign::tick);
    require(a.actual.peers[local].last==sent.serial,"ordered echo");
    Bytes answer(queue.begin()+4,queue.begin()+4+used);
    for(auto value:{a.actual.digest,a.actual.tick,a.world.tick,a.world.players[0].controls,
                    a.world.players[0].lease.generation,a.actual.peers[0].last,a.actual.peers[1].last})
        phase191::put(answer,value);
    network181::reset();
    require(!trace.sample(),"scope survived battle");
    trace.mark(diag::Raw,{diag::Leave,1});
    return answer;
}
static void test(const char* engine,const char* path,unsigned first){
    std::string profile(64,'a');
    require(recorder.open(Request::Off,engine,profile)==Gate::Original && !recorder.on(),"off");
    require(diag::binding('W')==diag::Forward && diag::binding('X')==0 &&
            !diag::binding(VK_RETURN),"unexpected binding");
    input_window=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    require(input_window!=nullptr,"test message queue");
#ifdef S2UP_TESTING191
    // This only sets the fixture process environment.
    require(SetEnvironmentVariableW(L"S2UP_PHASE191",L"request ") &&
            recorder.configure(engine,profile)==Gate::Original && !recorder.on(),"invalid opt-in");
#endif
    const auto control=roundtrip(first);
    const auto gate=first?Gate::ObserveOnly:Gate::NoCarrier;
#ifdef S2UP_TESTING191
    require(SetEnvironmentVariableW(L"S2UP_PHASE191",first?L"observe":L"request") &&
            recorder.configure(engine,profile)==gate && recorder.on(),"configured trace");
    SetEnvironmentVariableW(L"S2UP_PHASE191",nullptr);
#else
    require(recorder.open(first?Request::Observe:Request::Experiment,engine,profile)==gate &&
            recorder.on(),"unsafe request or missing trace");
#endif
    View view191(gate);
    auto* m=view191.p;
    require(roundtrip(first)==control,"observation changed the BCQ or native tick");
    require(m->header.input_count==5 && !m->header.overruns && !m->header.faults &&
            view191.count(diag::Begin)==1 && view191.count(diag::End)==1 &&
            view191.count(diag::Reader)==2 && view191.count(diag::Unpacked)==1 &&
            view191.count(diag::Append)==1 && view191.count(diag::Accepted)==3 &&
            view191.count(diag::Backpressure)==1 && view191.count(diag::Record)==5 &&
            view191.count(diag::Travel)==2 && view191.count(diag::Focus)==2 &&
            view191.count(diag::Integrated)==1 && view191.count(diag::Intent)==1,"missing stages");
    Digest queued{},read{},unpacked{},whole{};
    for(LONG i=0;i<m->header.stage_count;++i){
        const auto& e=m->log[i];
        require(e.sequence==i+1 && e.qpc>=m->header.opened && e.seat==first,"invalid stamp");
        if(e.type==diag::Append)queued=e.digest;
        if(e.type==diag::Record && e.data[4]==coop181::descriptor && e.tick==4)read=e.digest;
        if(e.type==diag::Unpacked)unpacked=e.digest;
        if(e.type==diag::Packet && e.tick==4)whole=e.digest;
        if(e.type==diag::Reader)require(e.data[4]==14 && e.data[5]==12 && e.data[6]==2,"lead");
    }
    require(queued!=Digest{} && queued==read && whole!=Digest{} && whole==unpacked,"digest attribution");
    if(path)view191.dump(path);
    roundtrip(first^1u);
    require(m->header.input_count==10 && m->ledger[5].seat!=first &&
            m->ledger[5].epoch!=m->ledger[0].epoch,"second battle overlap");
    recorder.announce({17,33,0,1,11});
    std::vector<std::thread> writers;
    const auto jobs=10000u;
    for(unsigned i=0;i<4;++i)writers.emplace_back([i,jobs]{
        for(unsigned j=0;j<jobs;++j)recorder.mark(diag::Raw,{diag::Back,1,i,j});
    });
    for(auto& job:writers)job.join();
    require(m->header.input_count==LONG(10+jobs*4) && m->header.overruns==LONG(10+jobs*4-diag::inputs),
            "silent loss");
    for(unsigned i=0;i<diag::inputs;++i)require(m->ledger[i].sequence==LONG(i+1),"torn ticket");
    recorder.end();
    DestroyWindow(input_window);input_window=nullptr;
    network181::connected=0;route::route_active=0;commander76::installed=0;
    std::cout<<"PASS off / "<<(first?"observation":"refused request")<<", 2 seats, 2 battles, exact writer and reader, "
             <<"orphan input, focus, overload, 40000 contended reservations, "
             <<m->header.overruns<<" explicit overflows.\n";
}
}
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        const std::string profile=argc>1?argv[1]:"stock";
        require(profile=="stock" || profile=="reviewed","profile");
        const auto expected=profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha;
        NativeFixture100 fixture(expected,true);
        delivery181::providers(fixture);
        observations191::test(expected,argc==4?argv[2]:nullptr,argc==4&&std::string(argv[3])=="1"?1u:0u);
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
