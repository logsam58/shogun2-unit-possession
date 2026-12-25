// Offline, two independent battle contexts sharing one hash-admitted x86
// engine image. The only transport provider is delivery of an intact envelope
// and the sender's connection. Neither game startup nor Steam is involved.
#define main unused_command_fixture181
#include "verify_native_commands100.cpp"
#undef main
#include "../../../common/coop_protocol181.h"
#include "network_command_provenance.h"
#include "phase_fixture191.h"
#include "phase_full_step191.h"

namespace delivery181 {
using coop181::Action;
using coop181::Kind;
using Bytes=std::vector<unsigned char>;
using Actions=std::vector<Action>;
using P=NativeFixture100;
namespace route=coop_native_route;
constexpr unsigned build=0x0100181u;
constexpr unsigned halt=0x10203302; // Fixture registry key, original HALT receiver.
constexpr unsigned marker_actor=91;
static unsigned buffers{},halts{},actions{},refused{},malformed{},unattributed{};
static unsigned descriptors[8*7]{};
static uintptr_t __cdecl registry(){return base+0x18d9000;}
static void __fastcall profile_start(void*,void*,const void*,const void*){}
static void __fastcall profile_end(void*,void*){}
static void __fastcall notified(void*,void*){}
static unsigned __fastcall unit_number(void* object,void*){return field<unsigned>(uintptr_t(object)-0x10,4);}

static void providers(P& fixture){
    DWORD previous{},ignored{};
    require(VirtualProtect(fixture.image,0x1580000,PAGE_EXECUTE_READWRITE,&previous)!=0,
            "Provide private descriptor registry and profiler");
    fixture.jump(0x29c120,reinterpret_cast<void*>(&registry));
    fixture.jump(0xb96990,reinterpret_cast<void*>(&profile_start));
    fixture.jump(0xed830,reinterpret_cast<void*>(&profile_end));
    fixture.jump(0x14f2b0,reinterpret_cast<void*>(&unit_number));
    require(VirtualProtect(fixture.image,0x1580000,previous,&ignored)!=0,"Restore fixture code protection");
    FlushInstructionCache(GetCurrentProcess(),fixture.image,0x1580000);
    field<uintptr_t>(registry(),0)=reinterpret_cast<uintptr_t>(descriptors);
    field<unsigned>(registry(),4)=8;
    field<unsigned>(registry(),8)=0;
    auto* entry=descriptors+7*(halt%8);
    entry[0]=halt;
    entry[5]=base+0x2a7400;
    // The private key is deliberately absent, even when it hashes into
    // the same bucket. It must be skipped without losing a following HALT.
    require(halt!=coop181::descriptor,"Private descriptor collision");
    route::route_active=1;
}

static bool same(const Action& a,const Action& b){
    if(a.count!=b.count)return false;
    for(unsigned i=0;i<coop181::header_words+a.count;++i)if(a.word(i)!=b.word(i))return false;
    return true;
}
static unsigned connection(unsigned slot){return 1001+slot*701;}

struct Envelope {
    unsigned sender{};
    Bytes raw=Bytes(0x180c);
    bool tagged=true;
};

// Native context constructor, scalar and actor writers, command finalizer,
// outgoing copy and both original wire formats. No hand-built frame bytes.
static Envelope encode(unsigned slot,const Actions& list,bool a1,bool bad_type=false){
    Bytes queue(QUEUE_CAPACITY+4),session(0x59800),actor(0x200);
    auto& used=field<unsigned>(P::ptr(queue),QUEUE_CAPACITY);
    for(const auto& action:list){
        require(action.valid()&&used+action.size()+12<=coop181::wire_bytes,"Fixture action size or shape");
        const auto start=used;
        alignas(16) unsigned char packet[QUEUE_CAPACITY+4]{};
        unsigned bytes{};
        require(network181::encode(action,packet,bytes)&&
                append_packet(queue.data(),used,packet,bytes,coop181::descriptor),"Production action writer rejected input");
        Action parsed{};
        require(used-start==action.size()&&coop181::parse(queue.data()+start,used-start,parsed)&&same(parsed,action),
                "Native writer did not round-trip a production action");
    }
    if(bad_type){
        require(!list.empty(),"Malformed control requires a private command");
        queue[used-5]=8; // Break the last scalar only. Native frame boundaries stay intact.
    }
    const auto stock_offset=used;
    alignas(16) unsigned char context[16]{};
    field<unsigned>(P::ptr(actor),0x1c8)=marker_actor;
    reinterpret_cast<ContextConstructor>(base+0x1cc200)(context,queue.data(),halt,0);
    reinterpret_cast<actor_orders::WriteActor>(base+0x285b30)(context,actor.data());
    reinterpret_cast<NativeCleanup>(base+0x1d0d40)(context);
    require(used==stock_offset+12&&valid_packet(queue.data()+stock_offset,12,halt),"Malformed native HALT");
    const auto address=P::ptr(session);
    reinterpret_cast<route::Copy>(base+0xeca5f0)(session.data()+0x53eec,queue.data());
    field<unsigned char>(address,0x58ef0)=a1?1:0;
    field<uintptr_t>(address,0x2be4c)=address+0x28e34;
    using Pack=unsigned char*(__thiscall*)(void*,unsigned);
    const auto wire=reinterpret_cast<Pack>(base+0xf32030)(session.data(),0);
    require(wire==session.data()+0x28e34&&wire[0]==(a1?0xa1:0xa2)&&
            field<unsigned>(address+0x28e34,0x1800)==8*(used+3)&&!field<unsigned>(address,0x58eec)&&
            !std::memcmp(wire+3,queue.data(),used),"Native sender changed the envelope");
    Envelope result;
    result.sender=connection(slot);
    std::memcpy(result.raw.data(),wire,result.raw.size());
    return result;
}

struct Peer {
    // Each client owns its own native battle, session, actor registry,
    // provenance ledger and protocol state. Only envelope bytes are shared.
    Bytes session=Bytes(0x60000),env=Bytes(0x28300),common=Bytes(0x200),actor=Bytes(0x700);
    uintptr_t actor_table[0x140/4]{},actor_index[8]{},actor_registry[0x54/4]{};
    coop_route::Battle battle{P::ptr(env),P::ptr(session),P::ptr(common)};
    std::unique_ptr<coop_route::Ledger> ledger=std::make_unique<coop_route::Ledger>();
    coop181::Group group{};
    unsigned fingerprint=build;
    bool clone{};
    uintptr_t roster()const{return battle.session+route::roster_offset;}

    Peer(unsigned mask,bool copied):clone(copied){
        field<uintptr_t>(battle.environment,8)=battle.common;
        field<uintptr_t>(battle.environment,route::session_offset)=battle.session;
        field<unsigned>(roster(),0x7c0)=coop181::seats;
        for(unsigned slot=0;slot<coop181::seats;++slot)if((mask>>slot)&1){
            field<unsigned>(roster()+slot*0xf8,8)=connection(slot);
            field<unsigned char>(roster()+slot*0xf8,0xf5)=6;
        }
        actor_table[0x13c/4]=reinterpret_cast<uintptr_t>(&notified);
        const auto soldier=P::ptr(actor);
        field<uintptr_t>(soldier,0)=reinterpret_cast<uintptr_t>(actor_table);
        field<uintptr_t>(soldier,0x28)=battle.environment;
        field<unsigned>(soldier,0x1c8)=marker_actor;
        field<uintptr_t>(soldier,0x564)=soldier;
        actor_index[(marker_actor%4)*2]=marker_actor;
        actor_index[(marker_actor%4)*2+1]=soldier;
        actor_registry[0x48/4]=reinterpret_cast<uintptr_t>(actor_index);
        actor_registry[0x4c/4]=4;
        field<uintptr_t>(battle.common,0xe0)=reinterpret_cast<uintptr_t>(actor_registry);
    }

    void unpack(const Envelope& envelope,unsigned ordinal){
        alignas(16) unsigned char tagged[0x1810]{};
        using Tag=void*(__thiscall*)(void*,const unsigned*,const void*);
        reinterpret_cast<Tag>(base+0xec3c60)(tagged,&envelope.sender,envelope.raw.data());
        require(!std::memcmp(tagged+4,envelope.raw.data(),envelope.raw.size()),"Native connection tag changed wire bytes");
        struct Reader {const void* data;unsigned position;unsigned char invalid;} reader{tagged+4,0,0};
        using Read=void*(__thiscall*)(Reader*,unsigned char*);
        unsigned char prefix{};
        reinterpret_cast<Read>(base+0xecdd10)(&reader,&prefix);
        require(!reader.invalid&&reader.position==8&&(prefix==0xa1||prefix==0xa2),"Native envelope prefix");
        auto* destination=session.data()+route::provider_batch_offset;
        // The caller site is a fixture input. No arbitrary caller can mint
        // a connection tag even when the bytes match a valid earlier frame.
        const auto caller=envelope.tagged?base+(prefix==0xa1?0xf10a8a:0xf10ac3):0;
        const auto pending=route::prepare_unpack(caller,&reader,destination);
        require(pending.valid==envelope.tagged&&(!pending.valid||
                (pending.connection==envelope.sender&&pending.ordinal==ordinal)),"Wrong native sender or batch ordinal");
        reinterpret_cast<route::Unpack>(base+route::unpack_rva)(&reader,destination);
        require(!reader.invalid&&reader.position==field<unsigned>(reinterpret_cast<uintptr_t>(tagged+4),0x1800),
                "Native unpack left unread input");
        route::complete_unpack(pending);
    }

    void stock(const unsigned char* bytes,unsigned count){
        alignas(16) unsigned char queue[QUEUE_CAPACITY+8]{};
        require(reinterpret_cast<route::Copy>(base+route::copy_rva)(queue,bytes)==queue&&
                field<unsigned>(reinterpret_cast<uintptr_t>(queue),0x5004)==count&&
                !std::memcmp(queue+4,bytes,count),"Native dispatch copy changed the commands");
        const unsigned before=field<unsigned>(battle.common,0x54);
        field<uintptr_t>(P::ptr(actor),0x56c)=0;
        field<unsigned char>(P::ptr(actor),0x5f8)=0;
        using Dispatch=void(__thiscall*)(void*,void*);
        reinterpret_cast<Dispatch>(base+0x3043c0)(queue,common.data());
        require(field<uintptr_t>(P::ptr(actor),0x56c)==base+0x15dd698&&
                field<unsigned>(battle.common,0x54)==before+1,
                "Unknown private descriptor swallowed or replayed a subsequent stock HALT");
        ++halts;
    }

    using Tick=void(*)(Peer&,uintptr_t);
    Actions receive(unsigned tick,unsigned mask,const std::vector<Envelope>& batch,Tick on_tick=nullptr){
        require(!batch.empty()&&batch.size()<=coop_route::buffers_per_batch,"Fixture batch size");
        const auto root=field<uintptr_t>(base,0x1bc8180);
        field<uintptr_t>(root,0x110)=battle.environment;
        field<unsigned>(battle.environment,0x282bc)=tick;
        require(route::current_battle()==battle,"Foreign battle in fixture");
        route::ledger=*ledger;
        const auto native=battle.session+route::provider_batch_offset+4;
        const auto local=battle.environment+0x18;
        route::ledger.erase(battle,native);
        field<unsigned>(native,route::batch_count_offset)=0;
        for(unsigned i=0;i<batch.size();++i)unpack(batch[i],i);
        const auto count=field<unsigned>(native,route::batch_count_offset);
        require(count==batch.size(),"Wrong native batch count");
        if(clone){
            reinterpret_cast<route::Copy>(base+route::clone_rva)(
                reinterpret_cast<void*>(local),reinterpret_cast<const void*>(native));
            require(field<unsigned>(local,route::batch_count_offset)==count,"Wrong native copy count");
            const bool copied=route::ledger.copy(battle,local,native,count);
            if(std::all_of(batch.begin(),batch.end(),[](const Envelope& e){return e.tagged;}))
                require(copied,"Lost source on native clone");
        }
        group.advance(tick,mask,fingerprint);
        Actions accepted;
        const auto source=clone?local:native;
        if(on_tick)on_tick(*this,source-4);
        for(unsigned i=0;i<count;++i){
            const auto address=source+i*coop_route::batch_stride;
            auto* data=reinterpret_cast<unsigned char*>(address);
            const auto size=field<unsigned>(address,QUEUE_CAPACITY);
            require(size<=coop181::wire_bytes&&size+3<=batch[i].raw.size()&&
                    !std::memcmp(data,batch[i].raw.data()+3,size),"Native delivery changed the payload");
            const auto slot=route::slot_at_tick(battle,source,i,data,size);
            if(slot==coop181::missing)++unattributed;
            else require(batch[i].tagged&&connection(slot)==batch[i].sender,"Attributed to a different connection");
            const auto before=accepted.size();
            if(!coop181::visit(data,size,[&](const Action& event){
                if(group.accept(slot,event)){accepted.push_back(event);++actions;}
                else ++refused;
            })){
                require(accepted.size()==before,"Malformed buffer committed an earlier action");
                ++malformed;
            }
            // A changed byte, wrong battle, or already consumed source cannot
            // authorize another decision, including via the native copy.
            if(slot!=coop181::missing){
                data[size-1]^=1;
                const auto changed=route::slot_at_tick(battle,source,i,data,size);
                data[size-1]^=1;
                require(changed==coop181::missing,"Modified native queue retained its source");
                coop_route::Source trace{};
                require(route::ledger.take(battle,source,i,data,size,trace)&&trace.connection==batch[i].sender&&
                        trace.ordinal==i,"A tick lookup consumed the diagnostics token");
                require(route::slot_at_tick(battle,native,i,reinterpret_cast<const unsigned char*>(native+i*coop_route::batch_stride),
                        size)==coop181::missing,"Consumed tag survived through another view");
            }
            stock(data,size);
            ++buffers;
        }
        *ledger=route::ledger;
        return accepted;
    }
};

// In addition to the protocol matrix, exercise the production coordinator
// and its native holder check. The two clients deliberately have unrelated
// object addresses. A guest receives a gift halfway through the battle.
struct Campaign:Peer {
    Bytes human=Bytes(0x800),formation=Bytes(0x1800),held=Bytes(0x68),config=Bytes(0x100);
    uintptr_t vtable[1]{base+0x14f2b0};
    coop_route::Battle previous{};
    coop181::Group actual{};
    network181::TravelGroup189 travel{};
    coop181::World world{};
    unsigned client_build=build;
    unsigned connections[coop181::seats]{};
    explicit Campaign(bool copied):Peer(3,copied){
        const auto soldier=P::ptr(human),u=P::ptr(formation);
        field<uintptr_t>(soldier,0)=base+0x15dfec8;
        field<unsigned>(soldier,0x1c8)=700;
        field<uintptr_t>(soldier,0x214)=u;
        field<uintptr_t>(soldier,0x20c)=P::ptr(config);
        field<uintptr_t>(soldier,0x28)=battle.environment;
        field<unsigned char>(soldier,0xf0)=1;
        field<uintptr_t>(u,0x10)=uintptr_t(vtable);
        field<uintptr_t>(u,0x14)=battle.environment;
        field<unsigned>(u,4)=100;
        actor_index[0]=700;actor_index[1]=soldier;
        field<uintptr_t>(P::ptr(held),0x60)=u;
        for(unsigned i:{0u,1u}){
            field<unsigned>(roster()+i*0xf8,0x98)=1;
            field<uintptr_t>(roster()+i*0xf8,0xa0)=P::ptr(held);
        }
        field<unsigned>(roster(),0x9c)=1;
    }
    static void tick(Peer& client,uintptr_t packets){
        auto& peer=static_cast<Campaign&>(client);
        network181::session=peer.previous;
        network181::travel189=peer.travel;
        network181::group=peer.actual;
        network181::active=peer.world;
        network181::fingerprint=peer.client_build;
        std::memcpy(network181::connections,peer.connections,sizeof peer.connections);
        network181::tick(peer.battle.environment,packets);
        peer.previous=network181::session;
        peer.travel=network181::travel189;
        peer.actual=network181::group;
        peer.world=network181::read().world;
        std::memcpy(peer.connections,network181::connections,sizeof peer.connections);
    }
};

static Action hello(unsigned slot,unsigned mask,unsigned serial,unsigned tick,unsigned digest=0){
    Action a{};
    a.build=build;a.slot=slot;a.nonce=501+slot;a.cohort=digest;a.serial=serial;a.tick=tick;
    a.kind=Kind::Hello;a.count=2;a.data[0]=coop181::version;a.data[1]=mask;
    return a;
}

static Action action(const Action& handshake,Kind kind,unsigned serial,unsigned count){
    auto a=handshake;
    a.kind=kind;a.serial=serial;a.count=count;
    if(kind!=Kind::Commander){a.actor=700+a.slot;a.unit=100+a.slot;a.lease=11;}
    for(unsigned i=0;i<count;++i)a.data[i]=(kind==Kind::Begin)?0:coop181::mix(i+serial,a.slot+1);
    return a;
}

static void expect(const Actions& got,const Actions& wanted){
    require(got.size()==wanted.size(),"Production group accepted "+std::to_string(got.size())+
            " actions, expected "+std::to_string(wanted.size()));
    for(unsigned i=0;i<got.size();++i)require(same(got[i],wanted[i]),"Wrong action order or payload");
}

static void scenario(unsigned first,unsigned second){
    const unsigned mask=(1u<<first)|(1u<<second);
    Peer direct(mask,false),copy(mask,true);
    const auto both=[&](unsigned tick,const std::vector<Envelope>& batch,const Actions& wanted){
        expect(direct.receive(tick,mask,batch),wanted);
        expect(copy.receive(tick,mask,batch),wanted);
        require(direct.group.digest==copy.group.digest&&direct.group.ready()==copy.group.ready(),
                "Independent peer handshake state diverged");
    };
    auto left=hello(first,mask,1,10),right=hello(second,mask,1,10);
    both(10,{encode(first,{left},true),encode(second,{right},false)},{left,right});
    const auto cohort=direct.group.digest;
    require(cohort&&!direct.group.ready(),"First advertisements enabled actions without acknowledgements");
    left=hello(first,mask,2,11,cohort);
    right=hello(second,mask,2,11,cohort);
    both(11,{encode(second,{right},true),encode(first,{left},false)},{right,left});
    require(direct.group.ready(),"Reciprocal acknowledgements did not enable the session");

    const auto begin=action(left,Kind::Begin,3,1),other=action(right,Kind::Begin,3,1);
    auto untagged=encode(first,{begin},true);
    untagged.tagged=false;
    both(12,{untagged},{});
    both(12,{encode(second,{begin},false)},{}); // Payload slot cannot override the connection.
    auto unknown=encode(first,{begin},true);
    unknown.sender=0xdeadbeef;
    both(12,{unknown},{});
    for(auto* peer:{&direct,&copy})field<unsigned>(peer->roster()+second*0xf8,8)=connection(first);
    both(12,{encode(first,{begin},true)},{}); // Duplicate active connection IDs.
    for(auto* peer:{&direct,&copy})field<unsigned>(peer->roster()+second*0xf8,8)=connection(second);
    const auto pose=action(left,Kind::Pose,4,4);
    both(12,{encode(first,{begin,pose},false,true)},{});
    require(!direct.group.peers[first].live.actor&&!copy.group.peers[first].live.actor,
            "Malformed second frame left a partial lease");
    both(12,{encode(first,{begin,pose},true),encode(second,{other},false)},{begin,pose,other});
    auto sprint=action(left,Kind::Pose,9,4);
    sprint.data[0]=FORWARD|RUN;sprint.data[1]=sprint.data[2]=0;sprint.data[3]=coop181::HeldCharge;
    const Actions sequence{action(left,Kind::Shot,5,8),action(left,Kind::Pick,6,2),
        action(left,Kind::Press,7,5),action(left,Kind::Cheer,8,0),sprint,
        action(left,Kind::Volley,10,1),action(left,Kind::Commander,11,coop181::max_words)};
    const auto ordered=encode(first,sequence,false);
    both(13,{ordered},sequence);
    both(13,{ordered},{}); // An identical repeated native receipt is a replay.
    auto wrong_build=action(left,Kind::Release,12,0);
    wrong_build.build^=1;
    auto wrong_lease=action(left,Kind::Release,12,0);
    ++wrong_lease.lease;
    both(14,{encode(first,{wrong_build,wrong_lease},true)},{});
    const auto release=action(left,Kind::Release,13,0),release_other=action(right,Kind::Release,4,0);
    both(15,{encode(second,{release_other},true),encode(first,{release},false)},{release_other,release});
    require(!direct.group.peers[first].live.actor&&!direct.group.peers[second].live.actor&&
            !copy.group.peers[first].live.actor&&!copy.group.peers[second].live.actor,
            "A released lease survived on one peer");
    both(16,{encode(first,{action(left,Kind::Shot,14,8)},true)},{});
    // A different local engine/mod fingerprint cannot complete the handshake.
    direct.group={};copy.group={};
    copy.fingerprint=build+1;
    left=hello(first,mask,1,20);right=hello(second,mask,1,20);right.build=copy.fingerprint;
    const std::vector<Envelope> mixed{encode(first,{left},true),encode(second,{right},false)};
    expect(direct.receive(20,mask,mixed),{left});
    expect(copy.receive(20,mask,mixed),{right});
    require(!direct.group.ready()&&!copy.group.ready(),"Mixed builds became ready");
    both(21,{encode(first,{begin},true)},{});
}

static void campaign(){
    Campaign a(false),b(true);
    commander76::installed=1;
    network181::connected=1;
    const auto fingerprint=coop181::mix(build,commander76::update_operations?1u:0u);
    a.fingerprint=b.fingerprint=fingerprint;
    const auto deliver=[&](unsigned now,const std::vector<Envelope>& batch){
        a.receive(now,3,batch,Campaign::tick);
        b.receive(now,3,batch,Campaign::tick);
        require(a.actual.digest==b.actual.digest&&a.actual.ready()==b.actual.ready(),"Coordinator handshake diverged");
    };
    auto host=hello(0,3,1,1),guest=hello(1,3,1,1);
    host.build=guest.build=fingerprint;
    deliver(1,{encode(0,{host},true),encode(1,{guest},false)});
    require(!a.world&&!b.world&&a.actual.digest,"Missing or premature coordinator agreement");
    host.cohort=guest.cohort=a.actual.digest;
    host.serial=guest.serial=2;
    deliver(2,{encode(1,{guest},false),encode(0,{host},true)});
    require(a.world&&b.world,"Production coordinator did not complete the common handshake");
    const auto begin=action(host,Kind::Begin,3,1);
    auto pose=action(host,Kind::Pose,4,4);
    pose.data[0]=FORWARD|RUN;pose.data[1]=pose.data[2]=0;pose.data[3]=coop181::Aim;
    deliver(3,{encode(0,{begin,pose},true)});
    for(auto* peer:{&a,&b}){
        const auto& row=peer->world.players[0];
        require(row.person==P::ptr(peer->human)&&row.controls==FORWARD&&row.flags==coop181::Aim&&row.pose_tick==3,
                "Tagged begin and pose did not reach the current holder");
        field<unsigned>(peer->roster()+0xf8,0x9c)=1; // Contested while ownership changes.
    }
    pose.serial=5;
    deliver(4,{encode(0,{pose},true)});
    for(auto* peer:{&a,&b}){
        require(!peer->world.find(700,100),"Contested gift retained a live simulation lease");
        field<unsigned>(peer->roster(),0x9c)=0;
    }
    auto donated=action(guest,Kind::Begin,3,1);
    donated.actor=700;donated.unit=100;
    deliver(5,{encode(1,{donated},false)});
    require(a.world.players[1].person==P::ptr(a.human)&&b.world.players[1].person==P::ptr(b.human),
            "Settled gift failed at the production command tick");
    a.client_build=b.client_build=build+1;
    deliver(6,{encode(1,{donated},true)});
    require(!a.world&&!b.world&&!a.actual.ready(),"A stale build reopened possession after a fingerprint change");
    network181::reset();
    network181::connected=0;
    commander76::installed=0;
}

// Copy each complete native transaction through the two-phase interface.
// The typed stream still reaches the normal provider exactly once per FULL
// step. Empty intervals must never create a movement, QTE or lease refresh.
static void phase_delivery191(bool reviewed) {
    using phase191::Pair;
    using phase191::Receipt;
    using trial191::ok;
    trial191::Peers peers(reviewed?2u:1u);
    route::route_active=1;
    Campaign a(false),b(true);
    commander76::installed=1;
    network181::connected=1;
    const auto fingerprint=coop181::mix(build,commander76::update_operations?1u:0u);
    a.fingerprint=b.fingerprint=fingerprint;
    unsigned serial[2]{};
    phase191::FullStep writer[2];
    unsigned phases{}, halts_before=halts;
    auto round=[&](unsigned now,std::vector<Envelope> batch) {
        const auto at=phase191::period_us*(2*now-1);
        for (const auto& frame:batch) {
            unsigned seat=frame.sender==connection(0)?0u:1u;
            require(frame.sender==connection(seat),"Unknown fixture source");
            auto n=phase191::get(frame.raw.data()+0x1800);
            require(!(n%8) && n<=8*0x1800 && n>24,"Invalid BCQ length");
            Bytes bcq(frame.raw.begin()+3,frame.raw.begin()+n/8);
            auto& sender=seat?peers.second:peers.first;
            ok(sender.queue(at,{++serial[seat],bcq}));
        }
        for (unsigned half=0;half<2;++half) {
            peers.step(at+phase191::period_us*half,[&](unsigned side,const Pair& set,Receipt& r) {
                auto& client=side?b:a;
                require(set.phase()==phases+1 && set.full()==(half!=0),"phase clock");
                std::vector<Envelope> ordered;
                const bool good=writer[side].apply(set,[&](const phase191::Ordered& list) {
                    for (const auto& entry:list){
                        const auto& item=entry.item;
                        const auto it=std::find_if(batch.begin(),batch.end(),[&](const auto& packet){
                            return packet.sender==connection(entry.seat);
                        });
                        if(it==batch.end() || !it->tagged ||
                           phase191::get(it->raw.data()+0x1800)!=8*(item.records.size()+3) ||
                           !std::equal(item.records.begin(),item.records.end(),it->raw.begin()+3))return false;
                        Envelope frame=*it;
                        std::copy(item.records.begin(),item.records.end(),frame.raw.begin()+3);
                        ordered.push_back(std::move(frame));
                    }
                    return true;
                },[&](const phase191::Ordered&) {
                    if(ordered.size()!=batch.size())return false;
                    // Native receive remains authoritative over the actor lease
                    // and gift. A rejected item cannot remove a following HALT.
                    client.receive(now,3,ordered,Campaign::tick);
                    return true;
                });
                require(good,"phase changed native records, including final stock HALT");
                require(client.actual.tick==set.native_ticks(),"cohort used a half-tick");
                Bytes sample;
                writer[side].append_state(sample);
                for (auto value:{client.actual.tick,client.actual.digest,client.world.tick,
                                 client.actual.peers[0].last,client.actual.peers[1].last,
                                 client.world.players[0].lease.generation,client.world.players[1].lease.generation,
                                 client.world.players[0].controls,client.world.players[1].controls,
                                 client.travel.by_seat[0].count,client.travel.by_seat[1].count})
                    phase191::put(sample,value);
                r=trial191::receipt(set,phase191::sha(sample));
                return true;
            },(now&1)!=0);
            ++phases;
        }
    };
    auto host=hello(0,3,1,1), guest=hello(1,3,1,1);
    host.build=guest.build=fingerprint;
    round(1,{encode(0,{host},true),encode(1,{guest},true)});
    require(!a.world && !b.world && a.actual.digest,"premature pairing");
    host.cohort=guest.cohort=a.actual.digest;
    host.serial=guest.serial=2;
    round(2,{encode(1,{guest},true),encode(0,{host},true)});
    require(a.world && b.world,"no handshake");
    auto begin=action(host,Kind::Begin,3,1);
    auto move=action(host,Kind::Pose,4,4);
    move.data[0]=FORWARD|RUN; move.data[1]=move.data[2]=0;
    move.data[3]=coop181::TimedTravel;
    auto stop=move; stop.serial=5; stop.data[0]=0;
    round(3,{encode(0,{begin,move,stop},true)});
    for (auto* peer:{&a,&b}) {
        require(peer->world.players[0].controls==(FORWARD|RUN),"lost same-tick tap");
        field<unsigned>(peer->roster(),0x9c)=0;
        field<unsigned>(peer->roster()+0xf8,0x9c)=1;
    }
    move.serial=6;
    auto gift=action(guest,Kind::Begin,3,1);gift.actor=700;gift.unit=100;
    round(4,{encode(1,{gift},true),encode(0,{move},true)});
    require(!a.world.players[0].person && a.world.players[1].person==P::ptr(a.human) &&
            !b.world.players[0].person && b.world.players[1].person==P::ptr(b.human),
            "gift or revocation failed at full step");
    auto release=action(guest,Kind::Release,4,0);release.actor=700;release.unit=100;
    round(5,{encode(1,{release},true)});
    require(!a.world.players[1].person && !b.world.players[1].person && halts-halts_before==16,
            "release or stock drain count");
    peers.close();
    route::route_active=0;
    network181::reset(); network181::connected=0; commander76::installed=0;
    std::cout<<"191: 10 opportunities, 5 full reader ticks per client, 16 original actor HALTs. ";
}

static void run(P& fixture,const std::string& profile){
    providers(fixture);
    unsigned permutations=0;
    for(unsigned first=0;first<coop181::seats;++first){
        for(unsigned second=0;second<coop181::seats;++second){
            if(first==second)continue;
            scenario(first,second);
            ++permutations;
        }
    }
    campaign();
    field<uintptr_t>(P::ptr(fixture.root),0x110)=P::ptr(fixture.env);
    route::route_active=0;
    require(halts==buffers&&malformed==permutations*2&&unattributed==permutations*6,
            "Lost control cases or stock commands");
    std::cout<<"PASS "<<profile<<" two independent peers, "<<permutations<<" ordered seat pairs, "
             <<buffers<<" native buffers, "<<halts<<" stock HALTs, "<<actions<<" accepted protocol actions, "
             <<refused<<" rejected actions, "<<malformed<<" malformed batches, "<<unattributed
             <<" missing, unknown or ambiguous source tags. Production handshake, gift and build rollback passed.\n";
}
} // namespace delivery181

#ifndef DELIVERY181_ENTRY
#define DELIVERY181_ENTRY main
#endif
int DELIVERY181_ENTRY(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try{
        require(argc==1||argc==2,"Specify stock or reviewed");
        const std::string profile=argc==2?argv[1]:"stock";
        require(profile=="stock"||profile=="reviewed","Invalid profile");
        NativeFixture100 fixture(profile=="stock"?EXPECTED_HASH:engine170::bugfix_sha,true);
        delivery181::run(fixture,profile);
        delivery181::phase_delivery191(profile=="reviewed");
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

