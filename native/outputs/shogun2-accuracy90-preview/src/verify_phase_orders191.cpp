// Real x86 multiple-selection writer, serializer helpers, finalizer,
// dispatch, selection reconstruction and callbacks. The UI order object,
// descriptor registry, registries, storage and group-routing sinks are
// providers in NativeFixture100's private relocated image. No game process.
#define DELIVERY181_ENTRY phase_delivery_entry191
#include "verify_network_delivery181.cpp"

namespace orders191 {
using design=phase191::Pair;
using trial191::ok;
using phase191::U32;
using phase191::Bytes;
using P=NativeFixture100;
enum Kind : U32 { Move=1, Halt, Attack };
constexpr unsigned tokens[]{0,0x52a1,0x52a2,0x52a3};
constexpr unsigned getters[]{0,0x192e0d0,0x192da04,0x192d300};
constexpr unsigned writers[]{0,0x1c99f0,0x10d1090,0x1c9930};
constexpr unsigned readers[]{0,0x2a8be0,0x2a8b30,0x2a8070};
constexpr unsigned sizes[]{0,69,32,46};
struct Order {
    unsigned kind{},seat{},members{},append{},target_id{};
    float x{},z{};
};
static unsigned n_alloc{},n_routes{},n_events{},n_writes{};
static uintptr_t arena[384][8]{};
static void* __cdecl alloc(unsigned count) {
    require(count>0 && count<=8 && n_alloc<384,"invalid selection allocation");
    return arena[n_alloc++];
}
static void __cdecl release_block(void*) {}
static unsigned* __cdecl descriptor(unsigned id) {
    auto* entry=delivery181::descriptors+(id%8)*7;
    require(entry[0]==id,"unregistered native command");
    return entry+1;
}
static void __fastcall event(void*,void*,const void*) { ++n_events; }
struct OrderBody {
    uintptr_t* table{};
    Order spec{};
};
static bool __fastcall serialize(OrderBody* body,void*,void* context) {
    const auto& request=body->spec;
    const auto scalar=reinterpret_cast<actor_orders::WriteScalar>(base+0x3428c0);
    const auto field_value=[&](unsigned tag,unsigned n,unsigned width=4) {
        scalar(context,tag,&n,width);
    };
    for (auto value:{0u,request.members,0u,0u}) field_value(4,value);
    for (unsigned member=0;member<request.members;++member)
        field_value(0x27,1+request.seat+2*member);
    if (request.kind==Move) {
        actor_orders::Point position{request.x,0,request.z,0,0};
        using PointWriter=void*(__cdecl*)(void*,const void*);
        reinterpret_cast<PointWriter>(base+0x285990)(context,&position);
        field_value(1,0,1); field_value(4,0); field_value(4,4); field_value(1,request.append,1);
    } else if (request.kind==Attack) {
        field_value(0x27,request.target_id);
        reinterpret_cast<actor_orders::WriteActor>(base+0x285b30)(context,nullptr);
        field_value(1,0,1);field_value(1,request.append,1);
    }
    ++n_writes;
    return true;
}
static Bytes issue(const Order& request) {
    Bytes queue(QUEUE_CAPACITY+8);
    uintptr_t table[]{uintptr_t(&serialize)};
    OrderBody object{table,request};
    using Writer=bool(__thiscall*)(void*,void*);
    require(reinterpret_cast<Writer>(base+writers[request.kind])(queue.data(),&object),"native issue");
    const auto size=field<unsigned>(P::ptr(queue),0x5004);
    require(size==sizes[request.kind]+(request.members-1)*5 &&
            valid_packet(queue.data()+4,size,tokens[request.kind]),"BCQ header or finalizer");
    return Bytes(queue.begin()+4,queue.begin()+4+size);
}
struct Battle : delivery181::Peer {
    Bytes units[6]{Bytes(0x1800),Bytes(0x1800),Bytes(0x1800),Bytes(0x1800),Bytes(0x1800),Bytes(0x1800)};
    Bytes emitters=Bytes(0x1100),lookup=Bytes(0x100),simulation=Bytes(0x110);
    Bytes held[2]{Bytes(0x68*2),Bytes(0x68*2)};
    unsigned table[32]{};
    uintptr_t listeners[3]{0,0,uintptr_t(&event)};
    uintptr_t identities[1]{base+0x14f2b0};
    Bytes history;
    phase191::FullStep writer;
    unsigned drained{};
    explicit Battle(bool copies):Peer(3,copies) {
        auto env_id=battle.environment;
        field<uintptr_t>(env_id,0x98)=P::ptr(emitters);
        for (auto offset:{0xaf4,0xd54,0xb94}) field<uintptr_t>(P::ptr(emitters),offset)=uintptr_t(listeners);
        field<uintptr_t>(env_id,0xe0)=P::ptr(lookup);
        field<uintptr_t>(battle.common,0xb4)=P::ptr(simulation);
        field<unsigned>(P::ptr(simulation),0x14)=5;
        field<uintptr_t>(P::ptr(lookup),0xd8)=uintptr_t(table);
        field<unsigned>(P::ptr(lookup),0xdc)=16;
        field<unsigned>(P::ptr(lookup),0xe0)=~0u;
        std::fill(std::begin(table),std::end(table),~0u);
        field<unsigned>(roster(),0x7c0)=2;
        for(unsigned seat=0;seat<2;++seat) {
            auto player=roster()+seat*0xf8;
            field<unsigned>(player,0x98)=field<unsigned>(player,0x9c)=2;
            field<uintptr_t>(player,0xa0)=P::ptr(held[seat]);
        }
        for (unsigned i=0;i<6;++i) {
            const auto ptr=P::ptr(units[i]), id=i<4?1+i:97+i;
            field<uintptr_t>(ptr,0x10)=uintptr_t(identities);
            field<uintptr_t>(ptr,0x14)=env_id;
            field<unsigned>(ptr,4)=id;
            field<unsigned>(ptr,0xb60)=1;
            field<unsigned>(ptr,0x384)=1;
            field<uintptr_t>(ptr,0xcc4)=env_id;
            table[(id%16)*2]=id; table[(id%16)*2+1]=ptr;
            if (i<4) field<uintptr_t>(P::ptr(held[i%2]),0x68*(i/2)+0x60)=ptr;
        }
    }
    void select() {
        field<uintptr_t>(field<uintptr_t>(base,0x1bc8180),0x110)=battle.environment;
    }
    bool authorized(unsigned slot,unsigned count) {
        select();
        if (slot>1 || count<1 || count>2) return false;
        for (unsigned i=0;i<count;++i) {
            unsigned holder=~0u;
            if (!network_authority181::holder(battle.environment,P::ptr(units[slot+2*i]),holder) ||
                holder!=slot) return false;
        }
        return true;
    }
};
static Battle* current{};
static Order expected{};
static const Order* chain{};
static unsigned remaining{};
static void check_route(uintptr_t selection,uintptr_t battle_id,unsigned kind) {
    require(chain && remaining,"extra native group callback");
    expected=*chain++;--remaining;
    const auto& wanted=expected;
    require(kind==wanted.kind && battle_id==current->battle.environment,"wrong handler");
    require(field<unsigned>(selection,0x14)==wanted.members,"lost selected units");
    auto list=field<uintptr_t>(selection,0x18);
    for (unsigned i=0;i<wanted.members;++i)
        require(field<uintptr_t>(list,i*4)==P::ptr(current->units[wanted.seat+i*2]),"wrong selection order");
    ++n_routes;
}
static void __fastcall move_sink(uintptr_t s,void*,uintptr_t b,const actor_orders::Point* dest,
                                  unsigned option,unsigned mode,unsigned append) {
    check_route(s,b,Move);
    require(dest->x==expected.x && dest->z==expected.z && !dest->surface && !option &&
            mode==4 && (append&255)==expected.append,"changed move destination, mode or append");
}
static void __fastcall halt_sink(uintptr_t s,void*,uintptr_t b) { check_route(s,b,Halt); }
static void __fastcall attack_sink(uintptr_t s,void*,uintptr_t b,uintptr_t enemy,uintptr_t actor,
                                    unsigned first,unsigned append) {
    check_route(s,b,Attack);
    require(enemy==P::ptr(current->units[4+expected.seat]) && !actor && !(first&255) &&
            (append&255)==expected.append,"changed pursuit target or mode");
}
static void setup(P& image) {
    delivery181::providers(image);
    possession_lease.release(); possessed=0; state->mode=IDLE;
    InterlockedExchange(&network_actor_lease,0);
    DWORD protection{},ignored{};
    require(VirtualProtect(image.image,0x1580000,PAGE_EXECUTE_READWRITE,&protection)!=0,"private fixtures");
    image.jump(0x207490,reinterpret_cast<void*>(&descriptor));
    image.jump(0x8c2b0,reinterpret_cast<void*>(&alloc));
    image.jump(0xf04d0,reinterpret_cast<void*>(&release_block));
    image.jump(0x45ea20,reinterpret_cast<void*>(&move_sink));
    image.jump(0x45e180,reinterpret_cast<void*>(&halt_sink));
    image.jump(0x45b660,reinterpret_cast<void*>(&attack_sink));
    require(VirtualProtect(image.image,0x1580000,protection,&ignored)!=0,"private protections");
    FlushInstructionCache(GetCurrentProcess(),image.image,0x1580000);
    for (auto kind:{Move,Halt,Attack}) {
        field<unsigned>(base,getters[kind])=tokens[kind];
        auto* entry=delivery181::descriptors+(tokens[kind]%8)*7;
        entry[0]=tokens[kind]; entry[4]=0; entry[5]=base+readers[kind];
    }
}
static void dispatch(Battle& b,const Order* requests,unsigned count,const Bytes& data) {
    // No F9, actor lease or mod Hello is involved in the native control.
    require(!possession_lease.active && !network_actor_active(),"overhead scope");
    require(!current && !chain && count && count<=64 && data.size()<=coop181::wire_bytes,
            "invalid native dispatch group");
    b.select(); current=&b; chain=requests; remaining=count;
    Bytes buffer(QUEUE_CAPACITY+8);
    std::copy(data.begin(),data.end(),buffer.begin()+4);
    field<unsigned>(P::ptr(buffer),0x5004)=unsigned(data.size());
    n_alloc=0;
    const auto old=n_routes;
    using Read=void(__thiscall*)(void*,void*);
    reinterpret_cast<Read>(base+0x3043c0)(buffer.data(),b.env.data());
    require(!remaining && n_routes==old+count && n_events==n_routes,"unconsumed native selection");
    chain=nullptr;
    b.drained+=count;
    b.history.insert(b.history.end(),data.begin(),data.end());
    current=nullptr;
}

static void dispatch(Battle& b,const Order& spec,const Bytes& data) {
    dispatch(b,&spec,1,data);
}
// Keep every BCQ and transaction intact. Adjacent records from one issuer
// may use one dispatch, with no reordering across seats or interleaving.
template<class Get,class Observe>
static void groups(Battle& b,const phase191::Ordered& all,Get get,Observe observe) {
    for(size_t start=0;start<all.size();){
        const auto seat=all[start].seat;
        std::vector<Order> list;
        Bytes bytes;
        size_t end=start;
        while(end<all.size() && all[end].seat==seat){
            const auto& job=all[end++].item;
            list.push_back(get(seat,job.serial));
            bytes.insert(bytes.end(),job.records.begin(),job.records.end());
        }
        dispatch(b,list.data(),unsigned(list.size()),bytes);
        for(size_t j=start;j<end;++j)
            observe(seat,all[j].item.serial,b.drained-unsigned(end-j)+1);
        start=end;
    }
}
static void run(bool reviewed) {
    Battle first(false),second(true),control(false);
    Battle* battle[2]{&first,&second};
    trial191::Peers pair(reviewed?2u:1u);
    std::vector<Order> specs[2];
    std::vector<Bytes> records[2];
    unsigned steps=0;
    for (unsigned loop=0;loop<4;++loop) {
        for (unsigned half=0;half<2;++half) {
            auto at=phase191::period_us*(++steps);
            for (auto seat:{0u,1u}) {
                auto& input=seat?pair.second:pair.first;
                for (unsigned k=1;k<4;++k) {
                    const auto kind=1+(k+half+loop+seat)%3;
                    Order o{kind,seat,1+loop%2,kind!=Halt?loop/2:0,101+seat,
                            seat?15.f:-22.f,half?40.f:-20.f};
                    const auto data=issue(o);
                    require(control.authorized(seat,o.members),"unheld native control");
                    dispatch(control,o,data);
                    records[seat].push_back(data);
                    specs[seat].push_back(o);
                    ok(input.queue(at,{unsigned(specs[seat].size()),data}));
                }
            }
            pair.deliver(at);
            pair.write(at,[&](unsigned side,const design& set) {
                for (const auto& source:set.by_seat) for (auto& job:source.orders) {
                    const auto seat=source.seat, index=job.serial-1;
                    if (index>=specs[seat].size() || job.records!=records[seat][index] ||
                        !battle[side]->authorized(seat,specs[seat][index].members)) return false;
                }
                return true;
            },[&](unsigned side,const design& set,phase191::Receipt& result) {
                auto& b=*battle[side];
                if(!b.writer.apply(set,[&](const phase191::Ordered& all) {
                    for (const auto& order:all) {
                        const auto seat=order.seat,index=order.item.serial-1;
                        if(index>=specs[seat].size() || order.item.records!=records[seat][index] ||
                           !b.authorized(seat,specs[seat][index].members))return false;
                    }
                    return true;
                },[&](const phase191::Ordered& all) {
                    groups(b,all,[&](unsigned i,unsigned n){return specs[i][n-1];},
                           [](unsigned,unsigned,unsigned){});
                    return true;
                }))return false;
                Bytes state_bytes=b.history;
                b.writer.append_state(state_bytes);
                phase191::put(state_bytes,b.drained);
                result=trial191::receipt(set,phase191::sha(state_bytes));
                return true;
            },loop%2!=0);
            if (half) require(first.history==control.history && first.history==second.history,
                              "native byte order changed");
            else require(first.drained==loop*12 && second.drained==loop*12,"midpoint wrote game state");
        }
    }
    pair.close();
    require(first.drained==48 && n_writes==48 && n_routes==144 && n_events==144,
            "lost pre-possession order");
    // Remove just the second unit while the grouped request is in flight.
    require(first.authorized(0,2),"fixture permissions");
    trial191::Peers challenge;
    ok(challenge.first.queue(2,{1,records[0][6]}));
    challenge.deliver(phase191::period_us);
    field<unsigned>(first.roster(),0x9c)=1;
    phase191::Digest v{};
    auto result=challenge.first.prepare(phase191::period_us,[&](const design&){
        return first.authorized(0,2);
    },v);
    require(result==phase191::Result::Stopped && challenge.first.reason()==phase191::Reason::Authority &&
            first.authorized(0,1) && n_routes==144,"partial unauthorized group");
    std::cout<<"PASS 48 pre-F9 orders x 3 native decodes, 16 each MOVE HALT ATTACK_UNIT. "
             <<"Two seats, two worlds, 24 two-unit selections, append and replace, revoked group refused. "
             <<"All BCQ bytes and route arguments matched through selection. Group sinks supplied.\n";
}
}
#ifndef PHASE_ORDERS191_ENTRY
#define PHASE_ORDERS191_ENTRY main
#endif
int PHASE_ORDERS191_ENTRY(int argc,char** argv) {
    SetUnhandledExceptionFilter(&fault100);
    try {
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock" || profile=="reviewed","stock or reviewed");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        orders191::setup(fixture);
        orders191::run(profile=="reviewed");
        return 0;
    } catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
