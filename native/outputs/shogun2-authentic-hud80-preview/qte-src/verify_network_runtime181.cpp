// Evaluate the production Commander-independent contact, meter, frame input,
// mirrored answer, retarget, update and removal path without opening a game.
// Only the camera, connection, selector and original animation are providers.
#define main previous_charge_fixture181
#include "verify_charge140.cpp"
#undef main

namespace check181 {
static coop181::World world{};
static coop181::Response sent{};
static unsigned shown{},replays{},outcome{},checks{},completed{};
static bool delayed{},available=true,accepting=true;
static void expect(bool ok,const char* detail){
    ++checks;
    if(!ok)throw std::runtime_error(detail);
}
static bool __cdecl snapshot(coop181::World* next){*next=world;return available;}
static bool __cdecl send(const coop181::Response* next){if(!accepting)return false;sent=*next;return true;}
static void __cdecl display(unsigned lease,unsigned active){shown=active?lease:0;}
static int __fastcall calculate(void*,void*,void*,void*,void*,uint32_t){return 2;}
static int __fastcall defence(void*,void*,void*,void*){return 5;}
static int __fastcall armour(void*,void*,void*,void*,int){return 3;}
static int __fastcall facing(void*,void*){return 1;}
static void __cdecl sort(void*const*,void*const*,int,const float*){}
static NativeVerdict* __fastcall choose(void*,void*,NativeVerdict* out,void*const*,void*const*,uint32_t,uint32_t){
    ++selects140;
    effective::Calculator calc{engine+0x15c5688,1,0};
    effective::ActorContext a{engine+0x15e7304,p140},b{engine+0x15e7304,e140};
    effective::PairContext pair{engine+0x15e73f4,world.common,p140,e140};
    score_hook(&calc,nullptr,&a,&b,&pair,0);
    *out=verdict140;return out;
}
static uint32_t __fastcall avoid(void*,void*,void*){return 0x37;}
static uint32_t __fastcall progress(void* self,void*){
    auto test=[](unsigned a,unsigned b){return avoid_pair_hook((void*)a,nullptr,(void*)b);};
    uint8_t playing{};
    if(!reader().get(w140+0xd1,playing))return 1;
    const auto result=playing?0x37u:0u;
    expect(test(p140,e140)==result && test(e140,p140)==result,"Approach or playback avoidance changed");
    expect(test(e140,e140)==0x37,"Protected unrelated contact");
    put140(e140+0x688,0u);
    expect(test(p140,e140)==0x37,"Protected stale backlink");
    put140(e140+0x688,w140);
    return update140(self,nullptr);
}
static uint32_t __fastcall animate(void* self,void*){
    if(waiting_for_alignment(w140)){
        put140(w140+0xd0,uint8_t(0));put140(w140+0xc,uint8_t(1));
        put140(p140+0x688,w140);put140(e140+0x688,w140);
        return 0;
    }
    NativeVerdict v{};
    if(!coop_melee181::replay(0x3e5f7c,context172,w140+0x10,w140+0x18,0,0,v))return 1;
    ++replays;
    if(v.attacker_address!=verdict140.attacker_address || v.defender_address!=verdict140.defender_address)return 1;
    if(replays==1 && v.outcome!=0)return 1;
    if(replays==2 && (released175!=2 || aux175!=1))return 1;
    for(auto actor:{p140,e140})expect(target_hook(self,nullptr,actor,0,0,0,0,0,0,0,0,0,0,0,0)==0x99,
                                            "Local camera blocked a shared target");
    outcome=v.outcome;
    put140(w140+0x38,2u);put140(w140+0x30,p140);put140(w140+0x34,e140);
    put140(w140+0x98,0x2000u);put140(w140+0x80,v);
    if(delayed && replays==1){put140(w140+0xd0,uint8_t(1));return 0;}
    put140(w140+0xc,uint8_t(1));put140(p140+0x688,w140);put140(e140+0x688,w140);
    return 0;
}
} // namespace check181
int main(){void* memory=nullptr;try{
 memory=VirtualAlloc(nullptr,0x1bc9000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);require(memory,"Engine fixture allocation");engine=uint32_t(memory);
 std::vector<uint8_t> root(0x600),env(0x28300),common(0x300),context(0x100),manager(0x900),camera(0x200),human(0x700),horse(0x700),enemy(0x700),pu(0x1800),eu(0x1800),w(0x110),links(4);
 auto ptr=[](auto& x){return uint32_t(x.data());};
 put140(engine+0x1bc8180,ptr(root));put140(ptr(root)+0x110,ptr(env));put140(ptr(env)+0x281fc,ptr(manager));put140(ptr(manager)+0x8e0,ptr(camera));put140(ptr(camera)+0x188,ptr(human));
 put140(ptr(env)+8,ptr(common));put140(ptr(common)+0x9c,ptr(context));
 put140(ptr(pu)+4,7u);put140(ptr(eu)+4,8u);
 for(auto a:{ptr(human),ptr(horse),ptr(enemy)}){
  put140(a,engine+(a==ptr(horse)?0x15e8524:0x15dfec8));put140(a+0xf0,uint8_t(1));put140(a+0x1c8,a==ptr(human)?11u:a==ptr(horse)?12u:13u);
  put140(a+0x214,a==ptr(enemy)?ptr(eu):ptr(pu));put140(a+0x28,ptr(env));put140(a+0x44,a==ptr(enemy)?1u:0u);put140(a+0x4c,1.f);
 }
 put140(ptr(horse)+0x6cc,1u);put140(ptr(horse)+0x6d0,ptr(links));put140(ptr(links),ptr(human));
 observation::PossessionPrefix lease{};lease.magic=0x31504353;lease.version=46;lease.pid=GetCurrentProcessId();lease.ready=1;lease.mode=2;lease.actor_id=11;lease.unit_id=7;lease.lease_generation=1;lease.heartbeat=GetTickCount64();possession=&lease;
 Status status{};state=&status;enabled=1;LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);frequency=double(freq.QuadPart);
 native_prepare=reinterpret_cast<NativeWitnessCall>(&prepare140);native_update=reinterpret_cast<NativeWitnessCall>(&update140);native_target=reinterpret_cast<NativeTarget>(&target140);selection_ports.select=reinterpret_cast<NativeSelector>(&selector140);
 session=new Session(reader(),selection_ports.calls(),{},engine,{0,5,true},true,true,true,true,true);
 using check181::expect;
 using check181::world;
 coop_melee181::link.read=&check181::snapshot;
 coop_melee181::link.submit=&check181::send;
 coop_melee181::link.display=&check181::display;
 put140(ptr(env)+0x28248,1u);
 context172=ptr(context);
 selection_ports.select=reinterpret_cast<NativeSelector>(&check181::choose);
 selection_ports.sort=&check181::sort;
 native_score=reinterpret_cast<effective::Score>(&check181::calculate);
 native_mitigation={reinterpret_cast<effective::Defence>(&check181::defence),
                    reinterpret_cast<effective::Armour>(&check181::armour),
                    reinterpret_cast<effective::Facing>(&check181::facing)};
 native_prepare=reinterpret_cast<NativeWitnessCall>(&check181::animate);
 native_update=reinterpret_cast<NativeWitnessCall>(&check181::progress);
 native_avoid_pair=reinterpret_cast<NativeAvoidPair>(&check181::avoid);
 std::vector<uint8_t> phase175(0x2800),own_army175(0x300),enemy_army175(0x300);
 put140(ptr(common)+0xb4,ptr(phase175));put140(ptr(phase175)+0x14,5u);
 constexpr float step175=.005f;
 put140(engine+0x15b2448,step175);put140(engine+0x15ac9c8,1.f);put140(engine+0x15c2764,1.f);
 auto membership=[&](uint32_t unit,uint32_t army){
    put140(unit+0x2a4,army);put140(army+0x114,1u);put140(army+0x118,army+0x200);put140(army+0x200,unit);
    put140(unit+0xcf8,unit+0xd00);put140(unit+0xcfc,unit+0xd00);
 };
 membership(ptr(pu),ptr(own_army175));membership(ptr(eu),ptr(enemy_army175));
 native_remove=reinterpret_cast<NativeWitnessRemove>(&remove175);
 retarget_ports={native_prepare,reinterpret_cast<retarget::ReleaseActor>(&release175),
    reinterpret_cast<retarget::ReleaseAux>(&auxiliary175),engine};
 p140=ptr(human);e140=ptr(enemy);w140=ptr(w);
 unsigned ticks=0;
 auto step=[&](bool updating,unsigned advance=1u){
    lease.heartbeat=GetTickCount64();ticks+=advance;world.tick=ticks;
    put140(ptr(common)+0x50,ticks);
    return updating?update_hook(w.data(),nullptr):prepare_hook(w.data(),nullptr);
 };
 auto view=[&](){
    publish();
    transport::Payload data{};
    expect(transport::read(publication,data),"Missing meter transport");
    return data;
 };
 auto setup=[&](bool attacking_role,bool two,bool alignment,bool manual){
    check181::available=true;check181::delayed=alignment;
    check181::outcome=check181::replays=check181::shown=0;check181::sent={};
    selects140=updates140=released175=aux175=0;
    lease.actor_id=11;lease.unit_id=7;++lease.lease_generation;lease.mode=2;
    world={};world.battle=ptr(env);world.common=ptr(common);world.cohort=112233;world.mask=5;
    auto& a=world.players[0];a.lease={11,7,lease.lease_generation,0,ticks};
    a.person=a.locomotion=p140;a.formation=ptr(pu);
    if(manual){a.target_body=e140;a.target=13;a.target_unit=8;a.target_serial=lease.lease_generation;a.target_tick=ticks;}
    if(two){auto& b=world.players[2];b.lease={13,8,100+lease.lease_generation,0,ticks};
        b.person=b.locomotion=e140;b.formation=ptr(eu);}
    std::fill(w.begin(),w.end(),uint8_t(0));
    put140(p140+0x688,0u);put140(e140+0x688,0u);put140(p140+0x2e8,uint8_t(0));
    put140(p140+0x250,0u);put140(p140+0x1d0,0u);put140(p140+0x119,uint8_t(0));
    put140(w140,engine+0x15e1000);put140(w140+4,ptr(env));put140(w140+0x24,2u);
    put140(w140+0x10,p140);put140(w140+0x14,e140);
    lifetimes.get(w140,true);
    verdict140={attacking_role?1u:3u,attacking_role?p140:e140,attacking_role?e140:p140};
 };
 auto finish=[&](){
    remove_hook(nullptr,nullptr,w.data());
    expect(!coop_melee181::live && !session->occupied() && !state->faults,"Leaked native reservation");
    expect(!view().prompt.active && !check181::shown,"Stale visible prompt after removal");
 };
 for(bool attack:{false,true})for(bool two:{false,true})for(bool alignment:{false,true})
 for(bool manual:{false,true})for(unsigned mode=0;mode<7;++mode){
    setup(attack,two,alignment,manual);
    if(mode==1)lease.mode=1; // Overhead observer owns no participant.
    expect(!step(false),"Rejected production preparation");
    if(alignment){
        expect(!view().prompt.active,"Published before native alignment");
        expect(!step(true),"Lost native alignment");
    }
    auto& c=coop_melee181::contacts[0];
    expect(c.ordered && c.ordered->duel.first.required() && c.ordered->duel.second.required()==two,
           "Missing shared role");
    auto& duel=c.ordered->duel;
    expect(selects140==1 && check181::replays==1 && !check181::outcome,"Rerolled or skipped neutral preparation");
    expect(attacking(duel.first.score.action)==attack,"Role drift");
    expect(view().prompt.active==(mode!=1),"Unexpected local camera ownership");
    if(mode==2 || mode==3){
        if(mode==2)++world.players[0].lease.generation;
        if(mode==3)check181::available=false;
        expect(step(true)==1 && !released175 && !aux175,"Reused a lost seat");
        finish();continue;
    }
    if(mode==4){
        expect(!step(true,unsigned(std::ceil((std::max(duel.first.limit(),two?duel.second.limit():0.)+
                     duel181::transit+.01)/step175))),"Timeout failed");
    }else{
        const bool ok=mode!=5&&mode!=6;
        auto input=[&](duel181::Side& side,bool success){
            auto& a=world.players[side.seat];
            auto delta=unsigned(std::round(side.score.ideal/step175));
            if(delta>ticks-duel.start_tick)expect(!step(true,delta-(ticks-duel.start_tick)),"Lost prompt");
            const bool left=attacking(side.score.action);
            const auto exact=unsigned(std::llround(side.score.ideal*1e6));
            if(mode==1 || side.seat!=0){
                // Replay the remote input, never a verdict.
                a.response={side.token,side.pair.opponent,side.pair.opponent_unit,
                    unsigned((left==success)?Button::Left:Button::Right),exact};
            }else{
                auto data=view();
                expect(check181::shown==a.lease.generation && transport::valid(data),"Invalid frame payload");
                const auto now=wall();Snapshot shown{};
                expect(transport::presentation(data,now,shown) && in_success_zone(shown),"Frame skipped the ideal time");
                Frame93 frame{shown,data.anchor.battle,data.lease,now};Click click{};
                bool l=left==success;
                PromptInput184 poll(l||mode==6,!l||mode==6,true,false,false,true);
                expect(poll.sample(data,frame,now,click),"Presented input rejected");
                auto stale=click;stale.serial++;
                expect(!coop_melee181::press(data,stale),"Obsolete frame scored");
                expect(coop_melee181::press(data,click) && !coop_melee181::press(data,click),"Input duplicated or lost");
                auto& sent=check181::sent;
                expect(sent.actor==11 && sent.unit==7 && sent.cohort==world.cohort && sent.lease==a.lease.generation,"Wrong answer owner");
                a.response=sent.input;
            }
            a.response_serial=10;
        };
        // The second player's answer can be delivered before the local one.
        if(two && duel.second.score.ideal<=duel.first.score.ideal)input(duel.second,false);
        input(duel.first,ok);
        if(two && duel.second.score.ideal>duel.first.score.ideal)input(duel.second,false);
        expect(!step(true,6),"Native replay failed");
    }
    const bool hit=two?(attack && mode<4):attack!=(mode>=4);
    expect(check181::replays==2 && check181::outcome==(hit?5u:0u) && selects140==1 &&
           released175==2 && aux175==1,"Native replay result or count mismatch");
    expect(!step(true) && updates140==1 && selects140==1,"Reopened finished exchange");
    put140(w140+0xd1,uint8_t(1));
    if(two)world.players[0]={};
    expect(!step(true) && updates140==2 && check181::replays==2,"Interrupted completed animation on exit");
    ++check181::completed;
    finish();
    const auto id=lease.lease_generation;
    expect(coop_melee181::admission_by_seat[0].allowed(world.cohort,id,ticks),"Successful animation incurred retry delay");
 }
 // A failed start reserves both seats for the ordinary solo recovery interval.
 setup(true,true,false,false);
 expect(!step(false),"Failed to prepare recovery case");
 const auto failed=ticks;finish();
 const auto delay=unsigned(std::ceil(.75/double(step175)));
 for(auto slot:{0,2}){
    auto& admitted=coop_melee181::admission_by_seat[slot];
    const auto lease_id=world.players[slot].lease.generation;
    expect(!admitted.allowed(world.cohort,lease_id,failed+delay-1) &&
           admitted.allowed(world.cohort,lease_id,failed+delay),"Failed start cooldown differs from solo");
 }
 std::cout<<"Shared combat runtime passed "<<check181::checks<<" checks across 112 exchanges, "
          <<check181::completed<<" completed native decisions\n";
 // Exercise the real 100 ms battle step, a slow native frame, and input
 // still in flight well past the local renderer's ordinary 120 ms freeze.
 const auto prior_checks=check181::checks;
 put140(engine+0x15b2448,.1f);
 for(bool attack:{false,true})for(unsigned mode=0;mode<3;++mode){
    const bool wrong=mode==1,lost=mode==2;
    const auto transit_ticks=attack?12u:10u;
    setup(attack,false,false,false);
    auto& a=world.players[0];a.delivery_ticks=transit_ticks;
    expect(!step(false),"Delayed preparation rejected");
    auto& duel=coop_melee181::contacts[0].ordered->duel;
    const auto ideal=duel.first.score.ideal;
    const auto offset=unsigned(ideal/duel.interval);
    expect(!step(true,offset),"No projected prompt");
    const auto before=view();
    expect(!step(true,0),"Repeated tick lost the prompt");
    auto data=view();
    expect(data.anchor.wall==before.anchor.wall,"Repeated callback rewound the reticle");
    const auto submitted=std::max(data.published_wall,data.anchor.wall+ideal-data.anchor.simulation);
    Snapshot shown{};
    expect(transport::presentation(data,submitted,shown)&&in_success_zone(shown),"Ideal frame not shown");
    const double now=submitted+.070;
    const overlay106::Key key{a.lease.generation,a.lease.actor,a.lease.unit};
    overlay106::Ack ack{key,attack?9u:11u,44,1,submitted};
    PresentedImages113 images;
    images.remember(44,key,data.anchor.battle,shown);
    Frame93 frame{};Click click{};
    const bool left=attack!=wrong;
    PromptInput184 poll(left,!left,true,false,false,true);
    expect(!poll.sample(data,frame,now,click,true),"Missing image accepted");
    expect(images.newest(ack,key,data,now,frame),"Missing slow native acknowledgment");
    expect(!poll.sample(data,frame,now,click) && !poll.sample(data,frame,submitted+.11,click,true),
           "Stale or unconfirmed image accepted");
    expect(poll.sample(data,frame,now,click,true),"Fresh acknowledged slow frame rejected");
    const auto verified=view();
    ++lease.sequence; // A concurrent possession publication is in progress.
    const auto busy=view();
    expect(busy.prompt.active && busy.published_wall==verified.published_wall &&
           check181::shown==a.lease.generation && !coop_melee181::press(data,click),
           "Torn ownership either hid the prompt or admitted input");
    auto changed=world;++changed.players[0].lease.generation;
    expect(!coop_melee181::busy_frame(changed,verified,verified.published_wall+.001) &&
           !coop_melee181::busy_frame(world,verified,verified.published_wall+.02),
           "Busy owner held a stale or foreign prompt");
    ++lease.sequence;
    auto stale=click;++stale.shown93.opponent;
    expect(!coop_melee181::press(data,stale),"Foreign frame accepted");
    stale=click;stale.shown93.response_elapsed=duel.first.limit()+.001;
    expect(!coop_melee181::press(data,stale),"Post-deadline image accepted");
    check181::accepting=false;
    expect(!coop_melee181::press(data,click) && !coop_melee181::meters[0].submitted,"Rejected send pinned input");
    check181::accepting=true;
    expect(coop_melee181::press(data,click) && !coop_melee181::press(data,click),"Input duplicated or lost");
    const auto at=check181::sent.input.elapsed_us;
    expect(at==unsigned(std::llround(shown.response_elapsed*1e6)),"Wrong image submitted");
    auto pinned=[&](){
        const auto current=view();Snapshot visible{};
        expect(coop_melee181::meters[0].submitted && current.anchor.horizon==current.anchor.simulation &&
               transport::presentation(current,current.published_wall+.15,visible) &&
               visible.response_elapsed==shown.response_elapsed && visible.result==Result::Pending &&
               check181::replays==1,"Marker moved or verdict advanced while in flight");
    };
    pinned();
    expect(!step(true,4),"Delayed tick failed");pinned();
    if(lost){
        const auto expired=unsigned(std::ceil(duel.first.limit()/duel.interval));
        expect(!step(true,expired-offset-4),"Dropped packet lost its witness");pinned();
        expect(!step(true,unsigned(std::ceil(duel.first.delivery/duel.interval))),"Timeout could not retire");
    }else{
        a.response=check181::sent.input;a.response_serial=10;
        expect(!step(true,transit_ticks-4),"Delayed response rejected");
    }
    const auto result=lost?Result::Timeout:wrong?Result::WrongButton:Result::Success;
    expect(view().prompt.result==result && !coop_melee181::meters[0].submitted && check181::replays==2 &&
           check181::outcome==((attack==(result==Result::Success))?5u:0u),"Held image hid authoritative result");
    finish();
 }
 std::cout<<"PASS "<<check181::checks-prior_checks<<" checks across six 10 Hz native delayed exchanges\n";
 delete session;VirtualFree(memory,0,MEM_RELEASE);return 0;
 }catch(const std::exception& e){
    std::cerr<<e.what()<<" checks="<<check181::checks<<" completed="<<check181::completed
        <<" selector="<<selects140<<" replays="<<check181::replays<<" outcome="<<check181::outcome
        <<" releases="<<released175<<" live="<<coop_melee181::live<<"\n";
    if(memory)VirtualFree(memory,0,MEM_RELEASE);return 1;
 }
}
