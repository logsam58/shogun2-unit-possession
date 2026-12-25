// Inert local images. Use native transfer and gift identity methods on both
// sides of an ordered input plan. The battle world, copy of each packet and
// a collector with no tactical operations are explicit fixture providers.
#define wmain prior_ui185
#include "verify_native_ui185.cpp"
#undef wmain
static bool owner_thread = true;
static DWORD WINAPI fixture_thread(HWND, LPDWORD) { return owner_thread ? GetCurrentThreadId() : 0; }
#define GetWindowThreadProcessId fixture_thread
#include "../../native/deck/commander76.h"
#undef GetWindowThreadProcessId
using commander76::field;
static uintptr_t base;
#include "../../native/outputs/shogun2-accuracy90-preview/src/network_authority181.h"

namespace {
using namespace commander76;
using Bytes = std::vector<unsigned char>;
template<class T> uintptr_t ptr(T& object) { return reinterpret_cast<uintptr_t>(object.data()); }
static bool negotiated, full, accepted;
static unsigned sender, copies, drains, retirements;
static Network181::Frame wire;
static unsigned __fastcall identity(uintptr_t handle, void*) { return field<unsigned>(handle-0x10, 4); }
static void __fastcall retire(uintptr_t ai, void*) {
    assert(scoped_ai == ai && borrowed181);
    active_controller181().prune(field<uintptr_t>(ai, 0x28));
    ++retirements;
}
static void __fastcall stock_drain(uintptr_t, void*, uintptr_t, uintptr_t) { ++drains; }
static bool send(uintptr_t env, const unsigned* words, unsigned count) {
    assert(owner_thread && count >= 2 && count <= 129 && local_slot181(env, sender));
    if (full || wire.count) return false;
    wire.count = count;
    std::memcpy(wire.words, words, 4*count);
    return true;
}
static void receive(uintptr_t env, uintptr_t) {
    if (!wire.count) return;
    accepted = apply181(env, sender, wire.words, wire.count);
    ++copies;
    wire.count = 0;
}
static unsigned run(bool observer) {
    constexpr unsigned A = 41, B = 72, C = 99;
    Bytes root(0x700), env(0x28300), common(0x100), phase(0x300), session(0x59900);
    Bytes left(0x60), right(0x60), army(0x300), ally(0x300), a(0x1000), b(0x1000), c(0x1000);
    Bytes one(0x700), two(0x700), first(0x200), second(0x200), retained(3*0x68), donated(0x68);
    const auto e = ptr(env), actors = ptr(session)+0x58ef4, guest = actors+0xf8;
    std::array<uintptr_t,2> sides{ptr(left),ptr(right)}, armies{ptr(army),ptr(ally)};
    std::array<uintptr_t,3> units{ptr(b),ptr(a),ptr(c)};
    std::array<unsigned,2> name{};
    std::array<uintptr_t,1> vtable{base+0x8c2c0};
    const auto r = ptr(root);
    Patch185 game_root(base+0x1bc8180, &r, sizeof r);
    field<uintptr_t>(r,0)=base+0x170d284;
    field<uintptr_t>(r,0x110)=e;
    field<uintptr_t>(e,8)=ptr(common);
    field<uintptr_t>(e,0x28248)=ptr(session);
    field<uintptr_t>(e,0x281e4)=ptr(name);
    field<uintptr_t>(ptr(common),0xb4)=ptr(phase);
    field<unsigned>(ptr(phase),0x14)=5;
    field<unsigned>(ptr(phase),0x88)=1;
    field<uintptr_t>(ptr(phase),0x8c)=ptr(sides);
    auto side=[&](uintptr_t group,uintptr_t ai,uintptr_t planner,unsigned start) {
        field<uintptr_t>(group,0xc)=ai;
        field<unsigned>(group,0x20)=1;
        field<uintptr_t>(group,0x24)=ptr(armies)+4*start;
        field<uintptr_t>(ai,0)=e;
        field<uintptr_t>(ai,0x24)=group;
        field<uintptr_t>(ai,0x28)=field<uintptr_t>(ai,0x34)=planner;
    };
    side(ptr(left),ptr(one),ptr(first),0);
    side(ptr(right),ptr(two),ptr(second),1);
    for(auto h:armies)field<unsigned char>(h,0x270)=1;
    field<unsigned>(ptr(army),0x114)=3;
    field<uintptr_t>(ptr(army),0x118)=ptr(units);
    field<unsigned>(ptr(ally),0x114)=1;
    field<uintptr_t>(ptr(ally),0x118)=ptr(units)+8;
    field<unsigned>(ptr(a),4)=A;
    field<unsigned>(ptr(b),4)=B;
    field<unsigned>(ptr(c),4)=C;
    for(auto u:units) {
        field<uintptr_t>(u,0x10)=ptr(vtable);
        field<uintptr_t>(u,0x14)=e;
        field<uintptr_t>(u,0x2a4)=ptr(army);
    }
    field<unsigned>(actors,0x7c0)=2;
    field<unsigned>(actors,8)=101;
    field<unsigned>(guest,8)=205;
    unsigned connection=observer?205u:101u;
    field<uintptr_t>(ptr(session),0x2be50)=uintptr_t(&connection);
    field<unsigned char>(actors,0xf5)=field<unsigned char>(guest,0xf5)=6;
    field<unsigned char>(guest,0xf4)=0x88;
    field<unsigned>(actors,0x98)=3;
    field<unsigned>(guest,0x98)=1;
    field<uintptr_t>(actors,0xa0)=ptr(retained);
    field<uintptr_t>(guest,0xa0)=ptr(donated);
    field<uintptr_t>(ptr(retained),0x60)=ptr(a);
    field<uintptr_t>(ptr(retained)+0x68,0x60)=ptr(b);
    field<uintptr_t>(ptr(retained)+0xd0,0x60)=ptr(c);
    field<uintptr_t>(ptr(donated),0x60)=ptr(c);
    auto gift=[&](bool active){
        field<unsigned>(actors,0x9c)=active?2:3;
        field<unsigned>(guest,0x9c)=active?1:0;
    };
    gift(true);
    const Battle battle{e,ptr(common),ptr(phase)};
    if (!observer) exchange.watch_rts(battle);
    else field<unsigned char>(e,0x281e9)=1;
    unsigned resolved{};
    assert(local_slot181(e,resolved) && resolved==unsigned(observer));
    connection=observer?101u:205u;
    assert(!local_slot181(e,resolved));
    connection=observer?205u:101u;
    unsigned digest=1, steps=0;
    negotiated=true;
    auto step=[&](unsigned expected){
        const auto previous=drains;
        native_command_batch(e,nullptr,1,0);
        assert(drains==previous+1 && !scoped_ai && !borrowed181);
        const unsigned actual=field<unsigned>(ptr(a),0xea8)+2*field<unsigned>(ptr(b),0xea8)+
            4*field<unsigned>(ptr(c),0xea8);
        assert(actual==expected);
        for(auto u:units)assert(field<unsigned>(u,0xea8)==field<unsigned char>(u,0xc01));
        for(auto h:armies)assert(field<unsigned char>(h,0x270)==1);
        digest=digest*16777619u^actual;
        ++steps;
    };
    auto order=[&](unsigned who,std::initializer_list<unsigned> list,unsigned expected,bool valid=true){
        assert(!wire.count);
        sender=who;
        for(auto word:list)wire.words[wire.count++]=word;
        step(expected);
        assert(accepted==valid);
    };
    constexpr auto toggle=Network181::Toggle, recall=Network181::Recall;
    step(0);
    if (!observer) {
        assert(exchange.state().available && !exchange.state().army);
        owner_thread=false;
        exchange.request(army_sector,exchange.state().generation);
        assert(!wire.count && exchange.pending(exchange.wanted()));
        owner_thread=true;
        full=true;flush181();assert(retry181 && !wire.count);
        full=false;flush181();
        assert(!retry181 && wire.count==3 && wire.words[0]==toggle && wire.words[1]==A && wire.words[2]==B);
        assert(!field<unsigned>(ptr(a),0xea8));
        step(3);
        assert(accepted && exchange.state().army);
    } else order(0,{toggle,A,B},3);
    order(0,{toggle,A,C},3,false);
    order(1,{toggle,A},3,false);
    order(1,{toggle,C,C},3,false);
    order(0,{toggle,B,A},3,false);
    order(0,{Network181::ToggleUnit,A,B},3,false);
    order(1,{toggle,C},7);
    if (!observer) {
        exchange.enter({e,ptr(common),ptr(phase),ptr(a),A});
        step(7);assert(exchange.state().formation);
        exchange.take_for_order();
        assert(wire.count==2 && wire.words[0]==recall && wire.words[1]==A);
        step(6);
        exchange.leave_possession();
        assert(!exchange.state().formation);
    } else { step(7); order(0,{recall,A},6); }
    gift(false);step(2);
    order(1,{toggle,C},2,false);
    negotiated=false;step(0);
    order(0,{toggle,A},0,false);
    negotiated=true;
    field<unsigned char>(guest,0xf4)=0x10;
    field<unsigned>(ptr(army),0x114)=2;
    field<unsigned>(ptr(left),0x20)=2;
    field<uintptr_t>(ptr(c),0x2a4)=ptr(ally);
    gift(true);
    order(0,{toggle,A,B},3);
    order(1,{toggle,C},7);
    assert(network181.admit(ptr(one)) && !network181.admit(ptr(two)));
    order(1,{recall,C},3);
    field<unsigned>(ptr(left),0x20)=1;
    field<unsigned>(ptr(phase),0x88)=2;
    order(1,{toggle,C},7);
    assert(network181.admit(ptr(one)) && network181.admit(ptr(two)));
    assert(network181.admit(ptr(one))!=network181.admit(ptr(two)));
    field<uintptr_t>(ptr(right),0xc)=0;
    step(3);
    order(1,{toggle,C},3,false);
    field<uintptr_t>(ptr(right),0xc)=ptr(two);
    step(3);
    std::array<uintptr_t,4> script{};
    field<uintptr_t>(ptr(one),0x65c)=ptr(script);
    step(0);
    order(0,{toggle,A},0,false);
    field<uintptr_t>(ptr(one),0x65c)=0;
    order(0,{toggle,A},1);
    field<unsigned>(ptr(a),0xea8)=2;
    field<unsigned char>(ptr(a),0xc01)=0;
    native_command_batch(e,nullptr,1,0);
    assert(field<unsigned>(ptr(a),0xea8)==2 && !outstanding181);
    exchange.leave();
    network181.reset();
    assert(!wire.count);
    std::cout<<"PASS Commander181 "<<(observer?"observer":"sender")<<", "<<steps<<" frames, digest "<<digest<<"\n";
    return digest;
}
} // namespace

int wmain(int argc,wchar_t** argv) {
    static_assert(sizeof(uintptr_t)==4);
    assert(argc==3);
    using namespace commander76;
    for(int n=1;n<argc;++n){
        const auto dll=LoadLibraryExW(argv[n],nullptr,DONT_RESOLVE_DLL_REFERENCES);
        assert(dll);
        engine=base=reinterpret_cast<uintptr_t>(dll);
        assert(deck185::native_admitted(base));
        for(const auto& sig:signatures)
            assert(std::memcmp(reinterpret_cast<const void*>(base+sig.rva),sig.bytes,sig.size)==0);
        {
            const auto id=jump185(base+0x8c2c0,reinterpret_cast<void*>(&identity));
            const auto collect=jump185(base+0x51f670,reinterpret_cast<void*>(&retire));
            Patch185 id_provider(base+0x8c2c0,id.data(),5);
            Patch185 collector_provider(base+0x51f670,collect.data(),5);
            command_batch=reinterpret_cast<CommandBatch>(&stock_drain);
            input_window=[](){return reinterpret_cast<HWND>(1);};
            online181=[](uintptr_t){return negotiated;};
            holder181=network_authority181::holder;
            local_slot181=[](uintptr_t battle,unsigned& slot){
                unsigned connection{};
                return network_authority181::local_slot(battle,slot)&&
                    network_authority181::transport_slot(battle,connection)&&slot==connection;
            };
            send181=&send;
            battle_tick181=&receive;
            installed=1;
            const auto owner=run(false);
            const auto mirror=run(true);
            assert(owner==mirror && copies && retirements);
            installed=0;
        }
        assert(FreeLibrary(dll));
    }
    std::cout<<"PASS Commander181 native transfer and slot checks on both images, fixture delivery and collector\n";
    return 0;
}
