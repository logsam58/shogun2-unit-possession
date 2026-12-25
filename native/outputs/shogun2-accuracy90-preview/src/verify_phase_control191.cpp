// Local x86 process fixture for exercising the actual proposal and vote
// exchange with a native selection receiver or the possession integrator.
// The two seats in the motion test use separate isolated actor arenas.
// No scene, path solver, physical input, renderer or network is provided.
#define PHASE_ORDERS191_ENTRY unused_orders191
#include "verify_phase_orders191.cpp"
#define PHASE_SHARED_FIXTURE191
#define MOTION181_ENTRY unused_motion191
#include "verify_network_motion181.cpp"
#include "phase_link191.h"

namespace motion_test181 { float origin_z191{},origin_y191{}; }
namespace control191 {
using namespace phase191;
using trial191::expect;
using trial191::ok;
using Context=motion_test181::Context;
using Sample=motion_test181::Sample;
using Action=coop181::Action;
using Report=std::vector<link191::Observation>;
using P=NativeFixture100;
enum class Mode : U32 { Rts, Foot, Horse, Single };
static U32 controls(U32 serial) {
    const U32 sprint=FORWARD|RUN;
    const U32 schedule[]{FORWARD,0,sprint,sprint,sprint,BACKWARD,BACKWARD,0,
                         sprint,sprint,0,0,0,sprint,sprint,BACKWARD,BACKWARD,BACKWARD,BACKWARD,0};
    return schedule[(serial-1)%20];
}
static void encode(Bytes& data,const Action& action) {
    Byte next[QUEUE_CAPACITY+4]{};
    unsigned n{};
    expect(network181::encode(action,next,n),"native pose encoding");
    data.insert(data.end(),next,next+n);
}
struct Person {
    Context actor;
    motion_test181::MainSquad squad;
    U32 cohort{},previous{};
    explicit Person(bool horse,U32 seat):actor(horse,seat),squad(actor),cohort(actor.group.digest) {
        squad.arrange(true,.625f,.5f,1,false);
        // Centre the 402 second track inside the original fixture arena.
        field<float>(actor.body(),0x50)=-600.f;
    }
    Item item(U32 index)const{
        const U32 serial=3+index+(index+18)/20+index/32;
        auto pose=[&](U32 number,U32 bits){
            Action a{};
            a.slot=actor.slot;a.nonce=10+actor.slot;a.cohort=cohort;a.serial=number;
            a.build=network_fixture181::profile_id;a.kind=coop181::Kind::Pose;a.tick=9+index;
            a.actor=actor.person_id;a.unit=network_fixture181::unit_id;a.lease=19;
            a.count=4;a.data[0]=bits;a.data[3]=coop181::TimedTravel;
            return a;
        };
        Item request{index,{}};
        if(index%32==0){
            Action hello{};
            hello.kind=coop181::Kind::Hello;hello.slot=actor.slot;hello.nonce=10+actor.slot;
            hello.cohort=cohort;hello.build=network_fixture181::profile_id;
            hello.serial=serial-1;hello.count=2;
            hello.tick=9+index;hello.data[0]=coop181::version;hello.data[1]=3;
            encode(request.records,hello);
        }
        encode(request.records,pose(serial,controls(index)));
        if(index%20==1)encode(request.records,pose(serial+1,0)); // same-tick short tap
        return request;
    }
    bool authorized() {
        actor.select();
        unsigned holder{};
        return network_authority181::holder(P::ptr(actor.env),P::ptr(actor.formation),holder) &&
               holder==actor.slot && actor.active.players[actor.slot].locomotion==actor.body();
    }
    Sample advance(const Item& job,const Item& observer,bool local) {
        actor.select();
        const auto seat=actor.slot;
        const auto other=seat^1u;
        const auto tick=++actor.tick;
        field<unsigned>(P::ptr(actor.env),0x282bc)=tick;
        field<unsigned>(P::ptr(actor.common),0x50)=tick;
        network181::group.advance(tick,3,network_fixture181::profile_id);
        network181::clear_stale();
        // Both 32-tick Hellos come from the agreed BCQ. Only the controlled
        // actor is present in this particular arena.
        expect(coop181::visit(observer.records.data(),U32(observer.records.size()),[&](const Action& h){
            if(h.kind==coop181::Kind::Hello){
                network181::receive(other,h);
                expect(network181::group.peers[other].last==h.serial,"observer heartbeat");
            }
        }),"observer parse");
        expect(coop181::visit(job.records.data(),U32(job.records.size()),[&](const Action& a){
            network181::receive(seat,a);
            expect(network181::group.peers[seat].last==a.serial,"pose not admitted");
        }),"pose parse");
        network181::travel189.advance(network181::active);
        actor.publish();
        expect(actor.active.players[seat].controls==controls(job.serial),"travel did not consume exactly once");
        return actor.integrate_current191(local);
    }
    bool apply(const Item& job,const Item& observer,bool camera,Bytes& bytes,Report& changes) {
        if(job.serial!=actor.tick-9 || !authorized())return false;
        const auto i=actor.slot;
        const auto body=actor.body();
        const auto a0=field<float>(body,0x8c),b0=field<float>(body,0x94);
        motion_test181::origin_z191=field<float>(body,0x50);
        motion_test181::origin_y191=field<float>(body,0x4c);
        const auto stage=job.serial%20;
        // The final idle has a separate five-tick reverse control. A grade
        // can leave a small forward speed after three braking steps.
        const bool hold_longer=stage==0 && actor.mounted;
        const bool counter=stage==1 || stage==3 || stage==6 || stage==8 || stage==11 ||
                           stage==16 || hold_longer;
        Sample continued{};
        if(counter){
            // The control gets a distinct native arena and a real pose of
            // its own. A fresh Begin has no pose and must not be integrated.
            // Seed only the kinematic scalars from the start of this step.
            const auto prior=network_motion181::exchange_contact185(i);
            Context held(actor.mounted,i);
            motion_test181::MainSquad control_squad(held);
            control_squad.arrange(true,.625f,.5f,1,false);
            for(unsigned off:{0x48,0x4c,0x50,0x70,0x74,0x8c,0x94,0x1ac})
                field<unsigned>(held.body(),off)=field<unsigned>(body,off);
            field<unsigned short>(held.body(),0x64)=field<unsigned short>(body,0x64);
            continued=held.integrate(previous,0,0,!camera);
            if(hold_longer)expect(previous==BACKWARD && continued.vz<-.01f,"fifth reverse step");
            network_motion181::exchange_contact185(i,prior);
        }
        const auto observed=advance(job,observer,camera);
        const auto stamp=link191::qpc();
        expect(observed.z>-999.f && observed.z<999.f,"course bounds");
        const auto z=observed.vz;
        const bool distinct=observed.vx!=continued.vx || z!=continued.vz;
        const bool start=(stage==1 || stage==3) && z>continued.vz && z>b0;
        const bool reverse=(stage==6 || stage==16) && b0>0 && z<-.01f && z<continued.vz;
        const bool brake=(stage==8 || stage==11) && observed.vx*observed.vx+z*z<a0*a0+b0*b0 &&
                         observed.vx*observed.vx+z*z<continued.vx*continued.vx+continued.vz*continued.vz;
        const auto bits=[](float value){U32 raw;std::memcpy(&raw,&value,4);return raw;};
        changes.push_back({i,job.serial,counter?U32(distinct && (start||reverse||brake)):2u,stamp,
                           bits(b0),bits(continued.vz),bits(z)});
        previous=controls(job.serial);
        put(bytes,i);put(bytes,actor.tick);put(bytes,previous);
        put(bytes,actor.group.peers[i].last);put(bytes,actor.active.players[i].lease.generation);
        put(bytes,actor.travel.by_seat[i].count);
        for(unsigned offset:{0x48,0x4c,0x50,0x8c,0x94,0x1ac})put(bytes,field<unsigned>(body,offset));
        put(bytes,field<unsigned short>(body,0x64));put(bytes,changes.back().changed);
        return true;
    }
};
struct World {
    Mode mode;
    U32 local;
    bool reverse;
    FullStep writer;
    std::unique_ptr<orders191::Battle> army;
    std::unique_ptr<Person> actor[2];
    U32 batches{};
    World(Mode m,U32 seat,bool swapped):mode(m),local(seat),reverse(swapped){
        if(mode==Mode::Rts || mode==Mode::Single)army=std::make_unique<orders191::Battle>(seat==1);
        else for(U32 i=0;i<2;++i)actor[i]=std::make_unique<Person>(mode==Mode::Horse,i);
    }
    orders191::Order order(U32 i,U32 ordinal)const{
        const auto kind=1+(ordinal-1+((i^U32(reverse))?2:0))%3;
        // Reproduce the research kit's *single*, replacing order with the
        // original x86 serializer. The grouped, appending run remains separate.
        if(mode==Mode::Single)return {kind,i,1,0,101+i,i?640.f:-640.f,700.f};
        return {kind,i,1+ordinal%2,kind==orders191::Halt?0:ordinal/3%2,101+i,
                i?15.f:-22.f,(ordinal%2)?40.f:-20.f};
    }
    Item make(U32 i,U32 n)const{
        if(army)return {n,orders191::issue(order(i,n))};
        return actor[i]->item(n);
    }
    bool grant(U32 i,const Item& item) {
        // Never dispatch caller-provided data until regenerating and matching
        // the entire known-safe fixture command, including trailing flags.
        if(i>1 || !item.serial || item.serial>100000 || item.records!=make(i,item.serial).records)
            return false;
        if(army)return army->authorized(i,order(i,item.serial).members);
        return actor[i]->authorized();
    }
    bool validate(const Pair& pair) {
        for(const auto& entry:writer.pending())if(!grant(entry.seat,entry.item))return false;
        for(const auto& group:pair.by_seat)for(const auto& job:group.orders)
            if(!grant(group.seat,job))return false;
        return true;
    }
    bool apply(const Pair& pair,Receipt& out,Report& log) {
        Bytes data;
        if(!writer.apply(pair,[&](const Ordered& all){
            for(const auto& it:all)if(!grant(it.seat,it.item))return false;
            if(!army && pair.full()){
                if(all.size()!=2 || all[0].seat==all[1].seat)return false;
                for(const auto& it:all)if(it.item.serial!=batches+1)return false;
            }
            return true;
        },[&](const Ordered& all){
            ++batches;
            if(army){
                orders191::groups(*army,all,[&](U32 i,U32 n){return order(i,n);},
                    [&](U32 i,U32 n,U32 drained){
                        log.push_back({i,n,3,link191::qpc()}); // native group dispatch returned
                        put(data,drained);
                    });
            }else for(const auto& entry:all){
                const auto i=entry.seat;
                motion_test181::slope=(batches/32%3==1)?.03f:(batches/32%3==2)?-.025f:0.f;
                const auto& observer=all[all[0].seat==i?1:0].item;
                if(!actor[i]->apply(entry.item,observer,local==i,data,log))return false;
            }
            return true;
        }))return false;
        if(army)army->history.clear();
        put(data,batches);
        writer.append_state(data);
        out=trial191::receipt(pair,sha(data));
        return batches==pair.native_ticks();
    }
};
static Offer offer(U32 seat,Mode mode,bool reverse,const char* engine) {
    // Real engine and test executable fingerprints. Remaining IDs are
    // explicitly fixture-only and cannot attest to a game, map or save.
    auto m=trial191::offer(seat);
    m.id[Engine]=link191::digest(engine);
    wchar_t path[MAX_PATH]{};
    const auto n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    expect(n && n<MAX_PATH,"fixture executable");
    m.id[Adapter]=link191::digest(hash_file(path));
    m.id[Policy]=trial191::id(1910+2*U32(mode)+U32(reverse));
    return m;
}
static void smoke(Mode mode,const char* engine){
    auto a=offer(0,mode,false,engine),b=offer(1,mode,false,engine);
    expect(offline_gate(link191::read_offer(link191::offer_bytes(a)),b)==Gate::Offline,"positive offers");
    b.id[Policy][0]^=1;
    expect(offline_gate(a,b)==Gate::Disagreement,"policy mismatch");
    World first(mode,0,false),second(mode,1,false);
    World* world[]={&first,&second};
    trial191::Peers peers;
    U32 events=0,hits=0;
    for(U32 step=1;step<=144;++step){
        for(U32 half=0;half<2;++half){
            const auto due=peers.first.due();
            for(U32 seat=0;seat<2;++seat)if((seat+step)%2==half){
                auto& side=seat?peers.second:peers.first;
                ok(side.queue(due-501,world[seat]->make(seat,step)));
            }
            peers.deliver(due);
            try {
            peers.write(due+40000,[&](U32 seat,const Pair& pair){
                return world[seat]->validate(pair);
            },[&](U32 seat,const Pair& pair,Receipt& r){
                Report list;
                try{
                    if(!world[seat]->apply(pair,r,list))return false;
                }catch(const std::exception& e){
                    std::cerr<<"fixture world "<<seat<<", phase "<<pair.phase()<<" "<<e.what()<<'\n';throw;
                }
                for(const auto& entry:list){
                    ++events;
                    if(entry.changed==1)++hits;
                }
                return true;
            },step%2==0);
            } catch(...){
                std::cerr<<"mode "<<U32(mode)<<" step "<<step<<" half "<<half<<" reasons "
                         <<U32(peers.first.reason())<<" "<<U32(peers.second.reason())<<'\n';throw;
            }
        }
    }
    peers.close();
    expect(events==576 && first.batches==144 && second.batches==144,"missing orders");
    std::cout<<" Mode "<<U32(mode)<<", "<<events<<" deliveries, "<<hits<<" movement witnesses.";
}
}
int main(int argc,char** argv){
    SetUnhandledExceptionFilter(&fault100);
    try {
        using namespace control191;
        const std::string profile_name=argc>1?argv[1]:"stock";
        expect(profile_name=="stock" || profile_name=="reviewed","stock or reviewed");
        const char* engine=profile_name=="stock"?EXPECTED_HASH:engine170::bugfix_sha;
        NativeFixture100 image(engine,true);
        orders191::setup(image);
        expect(network_motion181::step_seconds190()==.1f,"normal world duration");
        motion_test181::fixtures(image);
        field<float>(base,0x15b2448)=.1f;
        field<float>(base,0x15b2454)=10.f;
        field<float>(base,0x15de874)=-.1f;
        if(argc==7 && std::string(argv[2])=="--endpoint"){
            const U32 seat=std::stoul(argv[3]),mode=std::stoul(argv[4]),reverse=std::stoul(argv[5]);
            expect(seat<2 && mode<=3 && reverse<=1 && (std::string(argv[6])=="wall" ||
                   std::string(argv[6])=="virtual"),"mode");
            World scenario(Mode(mode),seat,reverse!=0);
            link191::serve(scenario,offer(seat,Mode(mode),reverse!=0,engine),std::string(argv[6])=="wall");
        }else{
            expect(argc<=2,"invalid parameters");
            for(const auto mode:{Mode::Rts,Mode::Foot,Mode::Horse,Mode::Single})smoke(mode,engine);
            std::cout<<" PASS paired x86 smoke, 1152 opportunities and 576 full commits per side.\n";
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
