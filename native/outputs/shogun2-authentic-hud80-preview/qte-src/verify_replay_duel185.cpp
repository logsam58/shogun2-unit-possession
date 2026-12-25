// Exercise the same providers as the live land combat test. Use separate
// identities in memory for the original encounter and its replay.
#define main previous_charge_fixture185
#include "verify_charge140.cpp"
#undef main
namespace check185 {
static void __cdecl sort(void*const*,void*const*,int,const float*){}
struct Block {
    std::vector<uint8_t> bytes;
    explicit Block(size_t n):bytes(n){}
    uint32_t ptr()const{return uint32_t(bytes.data());}
    operator uint32_t()const{return ptr();}
    template<class T>void set(unsigned n,T v){put140(ptr()+n,v);}
};
struct Fighter {
    Block unit{0x1000},actor{0x710};
};
using namespace duelrec185;
static unsigned mode{},steps{},next{},checks{},preparations{},votes{},updates{},last{},count{},aborts{};
static bool attack{},slow{},late{};
static std::vector<duelrec185::Event> tape;
static void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static unsigned __cdecl exchange(Op op,uintptr_t,duelrec185::Event* e,unsigned size){
    check(size==sizeof(duelrec185::Event),"Wrong ABI");
    if(op==Op::state)return mode;
    if(op==Op::stop){++aborts;return 1;}
    if(op==Op::add){
        e->tick=++steps;
        unsigned char b[exactreplay147::frame_size]{};duelrec185::Event stored{};
        check(encode(b,*e)&&decode(b,sizeof b,steps,stored),"Wire save and reload");
        tape.push_back(stored);return 1;
    }
    if(next>=tape.size()||tape[next].kind!=e->kind)return 0;
    if(op==Op::inspect){*e=tape[next];return 1;}
    if(op==Op::consume&&tape[next].tick==e->tick){++next;return 1;}
    return 0;
}
struct Arena {
    Block env{0x28300},common{0x300},context{0x300},witness{0x180};
    Fighter one{},two{};
    Arena(){
        env.set(8,common.ptr());common.set(0x9c,context.ptr());
        for(auto* d:{&one,&two}){
            const bool own=d==&one;
            d->actor.set(0,engine+0x15dfec8);d->actor.set(0xf0,uint8_t(1));
            d->actor.set(0x1c8,own?0u:1u);d->actor.set(0x28,env.ptr());
            d->actor.set(0x214,d->unit.ptr());d->unit.set(4,own?7u:8u);
            d->actor.set(0x44,own?0u:1u);d->actor.set(0x4c,1.f);
        }
        witness.set(4,env.ptr());witness.set(0x24,2u);
        witness.set(0x10,one.actor.ptr());witness.set(0x14,two.actor.ptr());
    }
    void use(){
        w140=witness.ptr();p140=one.actor.ptr();e140=two.actor.ptr();context172=context.ptr();
        released175=aux175=preparations=votes=updates=last=0;
    }
};
static NativeVerdict* __fastcall choose(void*,void*,NativeVerdict* out,void*const* begin,void*const* end,unsigned flags,unsigned extra){
    check(end==begin+2&&flags==0u&&!extra,"Wrong combat context");
    ++votes;
    *out={3,attack?p140:e140,attack?e140:p140};return out;
}
static unsigned __fastcall animate(void* self,void*){
    check(uint32_t(self)==w140,"Wrong witness");++preparations;
    if(waiting_for_alignment(w140)){
        put140(w140+0xd0,uint8_t(0));
    }else{
        NativeVerdict result{};
        check(replayfight185::selected(0x3e5f7c,context172,w140+0x10,w140+0x18,0u,0,result),"No recorded role");
        check(result.attacker_address==(attack?p140:e140)&&result.defender_address==(attack?e140:p140),"Wrong attack role");
        check(!replayfight185::selected(0x3e5f7c,context172,w140+0x10,w140+0x18,0u,0,result),"Duplicate native role");
        last=result.outcome;
        put140(w140+0x38,2u);put140(w140+0x30,p140);put140(w140+0x34,e140);
        put140(w140+0x98,0x2000u);put140(w140+0x80,result);
        if((slow&&preparations==1)||(late&&preparations==2+unsigned(slow))){put140(w140+0xd0,uint8_t(1));return 0;}
    }
    put140(w140+0xc,uint8_t(1));put140(p140+0x688,w140);put140(e140+0x688,w140);return 0;
}
static unsigned __fastcall progress(void*,void*){
    check(replayfight185::protects(p140,e140)&&!replayfight185::protects(p140,p140),"Pair scope");
    put140(w140+0xd1,uint8_t(1));++updates;return 0;
}
static void simulate(Arena& a,bool lethal){
    a.use();tape.clear();steps=next=aborts=0;
    replayfight185::active={};replayfight185::paired={};
    auto r=reader();NativeActor p{},e{};
    check(actor_identity(r,p140,w140,engine,p,true)&&actor_identity(r,e140,w140,engine,e,true),"Native participants");
    replayfight185::Observed initial;
    replayfight185::open(initial,a.env,w140,4,false);
    replayfight185::current=&initial;
    recorded_vote185=&initial.vote;
    SelectionInput input{};NativeVerdict vote{};
    check(selection_input(r,w140,engine,input)&&select_once(r,selection_ports.calls(),input,vote),"Selection");
    recorded_vote185=nullptr;
    WitnessKey key{};key.address=w140;key.generation=4;
    replayfight185::reserve(key,p,e);
    replayfight185::note(duelrec185::prepare);
    replayfight185::close(initial,0);
    for(unsigned i=0;i<7;++i){
        replayfight185::Observed step;
        replayfight185::open(step,a.env,w140,4,true);replayfight185::current=&step;
        if(slow&&!i)replayfight185::note(duelrec185::prepare);
        if(i==6){
            vote.outcome=lethal?5u:0u;
            replayfight185::resolving(vote);
            if(!late)replayfight185::note(duelrec185::update);
        }
        replayfight185::close(step,0,late&&i==6);
    }
    if(late){
        for(unsigned i=0;i<2;++i){
            replayfight185::Observed step;
            replayfight185::open(step,a.env,w140,4,true);replayfight185::current=&step;
            replayfight185::note(i?duelrec185::update:duelrec185::prepare);
            replayfight185::close(step,0,!i);
        }
    }
    replayfight185::current=nullptr;
    check(votes==1&&tape.size()==(late?10u:8u)&&tape.front().kind==Kind::duel185&&tape.front().actor==0,"Capture omitted event");
}
static void verify(bool own,bool lethal,bool delayed,bool finish_delay){
    late=finish_delay;
    attack=own;slow=delayed;
    Arena live;simulate(live,lethal);
    Arena replay;replay.use();
    check(replay.one.actor.ptr()!=live.one.actor.ptr(),"Aliased addresses");
    mode=(++count<<2)|watch;
    const auto generation=lifetimes.get(w140,true);
    Block other{0x120};
    other.set(4,replay.env.ptr());other.set(0x24,2u);other.set(0x10,p140);other.set(0x14,e140);
    auto& table=tape.front();
    const auto saved=table.actor;
    table.actor=474;
    unsigned result{};
    check(!replayfight185::playback(replay.env,count,w140,generation,false,result)&&!votes&&!next,"Wrong actor consumed");
    table.actor=saved;
    check(!replayfight185::playback(replay.env,count,w140,generation,true,result)&&!votes&&!next,"Wrong callback consumed");
    const auto original_flags=table.facing;
    table.facing|=duelrec185::at_sea;
    check(!replayfight185::playback(replay.env,count,w140,generation,false,result)&&!votes&&!next,"Boarding event consumed on land");
    table.facing=original_flags;
    replay.one.actor.set(0x21c,replay.two.unit.ptr());
    check(!replayfight185::playback(replay.env,count,w140,generation,false,result)&&!votes&&!next,"Ship participant admitted on land");
    replay.one.actor.set(0x21c,0u);
    for(unsigned i=0;i<tape.size();++i){
        if(i){
            check(replayfight185::conflict(other)&&replayfight185::conflict(other,p140)&&
                  replayfight185::conflict(other,e140)&&!replayfight185::conflict(w140,p140),"Foreign pair guard");
            check(contact_dispatch(other,false)==1,"Unrelated contact stole reservation");
            other.set(4,live.env.ptr());
            check(!replayfight185::conflict(other),"Wrong battlefield acquired reservation");
            other.set(4,replay.env.ptr());
        }
        const auto rc=dispatch(w140,generation,i!=0);
        check(!rc&&next==i+1&&!aborts,"Dispatch missed playback");
        if(i<7)check(!updates&&last==0&&released175==0&&aux175==0,"Timed contest advanced early");
    }
    check(!replayfight185::conflict(other)&&!replayfight185::held,"Reservation outlived native clip start");
    check(votes==1&&preparations==2+unsigned(slow)+unsigned(late)&&updates==1,"Wrong native call count");
    check(last==(lethal?5u:0u)&&released175==2&&aux175==1,"Wrong native outcome or release");
    check(!replayfight185::paired.b.witness&&!replayfight185::running&&!replayfight185::selector,"Stale replay ownership");
    check(!replayfight185::playback(replay.env,count,w140,generation,true,result),"Duplicate outcome");
    replayfight185::remove(w140,generation);
    lifetimes.removed(w140,generation);
    // A declined, unprepared pair may or may not have already consumed its
    // native selection. It must never start a new attack in the spectator.
    for(bool voted:{false,true}){
        Arena denied;denied.use();next=0;
        auto refusal=tape.front();
        refusal.kind=Kind::duel_target185;
        refusal.facing=uint16_t((refusal.facing&duelrec185::attacking)|
                                duelrec185::rejected|(voted?duelrec185::selected:0));
        tape.assign(1,refusal);
        const auto lifetime=lifetimes.get(w140,true);
        check(dispatch(w140,lifetime,false)==1&&next==1&&votes==unsigned(voted)&&!aborts&&
              !preparations&&!updates&&!replayfight185::held,"Declined attack ran or rerolled");
        lifetimes.removed(w140,lifetime);
    }
}
}
int main(){
    try{
        std::vector<unsigned char> fixture(0x1bc9000);
        engine=uint32_t(fixture.data());
        Status status{};state=&status;enabled=1;
        selection_ports.sort=&check185::sort;
        selection_ports.select=reinterpret_cast<NativeSelector>(&check185::choose);
        native_prepare=reinterpret_cast<NativeWitnessCall>(&check185::animate);
        native_update=reinterpret_cast<NativeWitnessCall>(&check185::progress);
        retarget_ports={native_prepare,reinterpret_cast<retarget::ReleaseActor>(&release175),
                       reinterpret_cast<retarget::ReleaseAux>(&auxiliary175),engine};
        replayfight185::exchange=&check185::exchange;
        for(bool attack:{false,true})for(bool hit:{false,true})for(bool delay:{false,true})
            for(bool finish_delay:{false,true})check185::verify(attack,hit,delay,finish_delay);
        std::cout<<"PASS saved battle QTE playback "<<check185::checks<<" checks, "<<check185::count<<" exchanges\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<" case "<<check185::count<<", event "<<check185::next<<'\n';return 1;}
}
