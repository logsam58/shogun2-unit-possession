#define PREPARED_FIXTURE_ENTRY legacy_prepared_fixture_main
#include "verify_prepared_bridge.cpp"
#undef PREPARED_FIXTURE_ENTRY
#include "strict_melee_gate.h"
static bool write_world(void* c,uint32_t address,const void* value,size_t n){auto& w=*static_cast<World*>(c);if(address<World::start||address-World::start+n>w.bytes.size())return false;memcpy(w.bytes.data()+address-World::start,value,n);return true;}
static unsigned released213;
static void release_world213(void*,uint32_t witness,uint32_t actor){check(witness==World::witness&&actor==World::witness+0xe000,"Wrong excluded actor release");++released213;}
// Same strictly prepared bridge and attack port as the playable session.
// Synthetic providers record every native selection, preparation and answer.
struct PlayerExchange172:PreparedWorld {
    bool pressed{},routed{},lost{},replace{},enemy_first{};
    unsigned takes{},starts{},peeks{},excluded{},token{41};
    qte::NativeActor requested{};
    static constexpr uint32_t extra=witness+0xe000;
    void initialize(bool attacks,uint32_t result){
        PreparedWorld::initialize(attacks,result);
        put(enemy+0x28,environment);
        check(qte::combat_identity(reader(),enemy,engine,requested),"Missing target identity");
        peeks=takes=starts=excluded=0;replace=routed=lost=enemy_first=false;
    }
    static uint32_t target(void* p,const qte::Owner& owner,uint32_t expected,qte::NativeActor& actor){
        auto& w=*static_cast<PlayerExchange172*>(p);
        check(owner.lease==9&&owner.actor.address==player,"Wrong attack lease");
        if(!expected){
            ++w.peeks;
            if(!w.pressed)return 0;
            actor=w.requested;return w.token;
        }
        ++w.takes;
        if(!w.pressed||w.token!=expected||!qte::same_actor(actor,w.requested))return 0;
        w.pressed=false;
        return expected;
    }
    static void release(void* p,uint32_t address,uint32_t actor){
        auto& w=*static_cast<PlayerExchange172*>(p);
        check(address==witness&&actor>=extra&&actor<extra+0x1800&&(actor-extra)%0x800==0,
            "Wrong crowd reservation released");
        const unsigned bit=1u<<((actor-extra)/0x800);
        check(!(w.excluded&bit),"Crowd reservation released twice");
        w.excluded|=bit;
    }
    static bool retain(void* p,uint32_t address,const qte::NativeActor& first,const qte::NativeActor& second){
        auto& w=*static_cast<PlayerExchange172*>(p);
        check(!w.rolls&&!w.sorts&&first.address==(w.enemy_first?enemy:player)&&
            second.address==(w.enemy_first?player:enemy),"Pair order changed before native selection");
        return qte::strictmelee::retain_selected(w.reader(),write_world,p,engine,address,first,second,release);
    }
    static bool checked_sort(void* p,uint32_t begin,uint32_t end,uint32_t count,const float* center){
        auto& w=*static_cast<PlayerExchange172*>(p);
        check(w.get<uint32_t>(begin)==(w.enemy_first?enemy:player)&&
            w.get<uint32_t>(begin+4)==(w.enemy_first?player:enemy)&&
            center[0]==1.f&&center[1]==2.f&&center[2]==3.f,
            "Native sort lost the original order or recomputed pair center");
        return World::sort(p,begin,end,count,center);
    }
    qte::SelectionCalls selection(){return {this,checked_sort,World::select};}
    static bool routing172(void* p,uint32_t unit,bool& value){
        auto& w=*static_cast<PlayerExchange172*>(p);
        if(w.replace&&unit==unit2)++w.token;
        value=w.routed&&unit==unit2;return true;
    }
    static uint32_t play(void* p,uint32_t address,const qte::NativeActor& own,
        const qte::NativeActor& foe,const qte::NativeVerdict& desired,const qte::NativePlan* plans){
        auto& w=*static_cast<PlayerExchange172*>(p);
        check(w.routed&&!plans&&!w.bridge->occupied()&&!w.bridge->snapshot().active,
            "Only routing should enter the stock preparation port");
        check(own.address==player&&foe.address==enemy&&desired.attacker_address==player&&
            desired.defender_address==enemy&&desired.outcome==5,
            "Changed native attacker, defender or outcome");
        if(w.lost)return 1;
        ++w.starts;
        return PreparedWorld::prepare(p,address);
    }
    qte::BridgeCalls playable(){
        auto c=ports();c.context=this;c.attack_target=target;c.stock_prepare=play;c.routing=routing172;
        c.retain_selected_pair=retain;
        return c;
    }
};
static void verify_manual175(){
    using namespace qte;
    PlayerExchange172 w;
    for(unsigned outcome=0;outcome<=5;++outcome){
        w.initialize(true,outcome);w.pressed=false;
        NativeBridge idle(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
        w.bridge=&idle;
        check(!idle.prepare(World::witness,1,w.owner())&&idle.occupied()&&w.prepares==1&&
            w.rolls==1&&w.peeks==1&&!w.takes&&!w.starts,"Native attack required an opening tap");
        auto natural=idle.snapshot();
        check(natural.active&&natural.action==Action::Attack&&natural.result==Result::Pending&&
            !w.committed.outcome&&!idle.update(World::witness,1)&&!w.updates,
            "Ordinary outgoing exchange bypassed attack timing");
        idle.frame(w.owner(),natural.ideal,false,true,natural.serial,true,false);
        check(idle.snapshot().result==Result::Success&&!idle.prepare(World::witness,1,w.owner())&&
            !idle.occupied()&&w.resumes==1&&w.rolls==1&&!w.takes&&w.committed.outcome==5,
            "First timed press did not resolve a natural attack");
        idle.removed(World::witness,1);
        for(unsigned answer=0;answer<3;++answer){
            w.initialize(true,outcome);w.pressed=true;
            NativeBridge b(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
            w.bridge=&b;const auto own=w.owner();
            b.frame(own,0,false,true,0,true,false); // Held selecting tap.
            check(!b.prepare(World::witness,1,own)&&b.occupied()&&w.peeks==1&&w.takes==1&&!w.pressed&&
                !w.starts&&w.rolls==1&&w.prepares==1&&!w.resumes&&w.committed.outcome==0,
                "Manual attack did not register the selected pair once and wait");
            auto prompt=b.snapshot();
            check(prompt.active&&prompt.action==Action::Attack&&prompt.result==Result::Pending&&
                !b.update(World::witness,1)&&!w.updates,"Unanswered attack advanced before the meter");
            b.frame(own,0,false,true,prompt.serial,true,false);
            check(b.snapshot().result==Result::Pending&&!b.prepare(World::witness,1,own)&&
                !w.resumes&&w.prepares==1,"Selecting press answered the new prompt");
            b.frame(own,0,false,true,0,false,false); // Release before first visible frame.
            b.frame(own,answer==2?10.:answer==1?prompt.ideal:0.,false,true,prompt.serial,answer!=2,false);
            check(b.snapshot().result==(answer==2?Result::Timeout:answer==1?Result::Success:Result::Early),
                "Timed attack result did not follow the player's next input");
            check(!b.prepare(World::witness,1,own)&&!b.occupied()&&w.rolls==1&&w.takes==1&&
                w.resumes==1&&w.prepares==2&&!w.starts&&!b.replay_errors()&&
                w.committed.attacker_address==World::player&&w.committed.defender_address==World::enemy&&
                w.committed.outcome==(answer==1?5u:0u),"Attack response replayed the wrong target or outcome");
            check(b.update(World::witness,1)==0xbeef006f&&w.updates==1,"Answered attack held native playback");
            b.removed(World::witness,1);
            w.initialize(true,outcome);
            check(!b.prepare(World::witness,2,w.owner())&&w.prepares==1&&b.occupied()&&
                !w.pressed&&!w.takes&&b.snapshot().action==Action::Attack&&b.snapshot().result==Result::Pending,
                "The next native attack reused the previous tap or lost its meter");
            b.removed(World::witness,2);
        }
        for(bool success:{false,true}){
            w.initialize(false,outcome);w.pressed=true;
            NativeBridge b(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
            w.bridge=&b;const auto own=w.owner();
            check(b.prepare(World::witness,1,own)==0&&b.occupied()&&w.peeks==1&&!w.takes&&w.pressed&&!w.starts,
                "Incoming defense was canceled or spent the primary tap");
            w.pressed=false; // The adapter clears on a published non-Off commitment.
            const auto prompt=b.snapshot();
            check(prompt.active&&prompt.action==Action::Defend&&w.committed.outcome==0&&w.rolls==1,
                "Incoming attack bypassed timing");
            b.frame(own,success?prompt.ideal:0,false,true,prompt.serial,false,true);
            check(!b.prepare(World::witness,1,own)&&w.resumes==1&&w.rolls==1&&
                w.committed.outcome==(success?0u:5u),"Defense timing no longer controls the native result");
        }
    }
    w.initialize(true,5);w.pressed=true;w.invalid=1;
    NativeBridge retry(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
    w.bridge=&retry;
    check(retry.prepare(World::witness,1,w.owner())==1&&!retry.replay_errors()&&!retry.occupied()&&
        !w.pressed&&w.takes==1&&!w.resumes,"Invalid registration started a prompt or reused a tap");
    w.initialize(true,5);w.pressed=true;
    check(!retry.prepare(World::witness,2,w.owner())&&!retry.replay_errors()&&retry.occupied()&&
        w.prepares==1&&retry.snapshot().action==Action::Attack,"First valid attack after withdrawal failed");
    retry.removed(World::witness,2);
    w.initialize(true,5);w.routed=true;w.pressed=w.lost=true;
    NativeBridge route(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
    w.bridge=&route;
    check(route.prepare(World::witness,1,w.owner())==1&&!route.replay_errors()&&!route.occupied(),
        "Withdrawn routing pair stopped the combat service");
    w.initialize(true,5);w.routed=true;w.pressed=false;
    check(!route.prepare(World::witness,2,w.owner(),false)&&!route.occupied()&&w.starts==1&&
        w.committed.outcome==5&&w.rolls==1,"Routing priority changed");
    std::cout<<"PASS 175: targeted attack success, early and timeout, incoming defense success and failure across all six original outcomes, one selection, natural attacks without an opening tap, native routing.\n";
}
static void verify_target174(){
    using namespace qte;
    PlayerExchange172 w;
    for(unsigned count=3;count<=5;++count)for(bool attacks:{false,true})for(bool enemy_first:{false,true}){
        w.initialize(attacks,4);w.pressed=true;w.enemy_first=enemy_first;
        // Both original pair orders with nearer bystanders in the same unit.
        w.put(World::witness+0x24,count);
        w.put(World::witness+0x10,enemy_first?World::enemy:World::player);
        for(unsigned i=0;i<count-2;++i){
            const auto actor=w.extra+0x800*i;
            memcpy(w.bytes.data()+actor-World::start,w.bytes.data()+World::enemy-World::start,0x700);
            w.put(actor+0x1c8,90u+i);w.put(actor+0x48,.1f);
            w.put(World::witness+0x14+i*4,actor);
        }
        w.put(World::witness+0x10+(count-1)*4,enemy_first?World::player:World::enemy);
        NativeBridge b(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);w.bridge=&b;
        check(!b.prepare(World::witness,1,w.owner())&&w.excluded==(1u<<(count-2))-1&&
            w.get<uint32_t>(World::witness+0x14)==(enemy_first?World::player:World::enemy)&&w.sorts==1&&w.rolls==1&&
            !w.starts&&w.takes==unsigned(attacks)&&b.occupied()&&w.committed.outcome==0&&
            b.snapshot().action==(attacks?Action::Attack:Action::Defend),
            "Crowd lost the target, native role or exact reservation cleanup");
        auto prompt=b.snapshot();
        b.frame(w.owner(),prompt.ideal,false,true,prompt.serial,attacks,!attacks);
        check(!b.prepare(World::witness,1,w.owner())&&w.rolls==1&&w.resumes==1&&
            w.committed.outcome==(attacks?5u:0u)&&w.committed.attacker_address==(attacks?World::player:World::enemy)&&
            w.committed.defender_address==(attacks?World::enemy:World::player),"Answer switched the crowd target");
    }
    for(bool duplicate:{false,true}){
        w.initialize(true,5);w.pressed=true;w.enemy_first=true;
        w.put(World::witness+0x24,3u);w.put(World::witness+0x10,World::enemy);
        w.put(World::witness+0x14,duplicate?World::enemy:w.extra);w.put(World::witness+0x18,World::player);
        w.put(w.extra+0x688,World::witness+0x100u);
        NativeBridge b(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);w.bridge=&b;
        check(b.prepare(World::witness,1,w.owner())==1&&w.pressed&&!w.excluded&&!w.sorts&&!w.rolls&&
            !w.takes&&!w.starts&&w.get<uint32_t>(World::witness+0x24)==3&&
            w.get<uint32_t>(World::witness+0x14)==(duplicate?World::enemy:w.extra),
            "Duplicate or busy crowd member caused a release, mutation or attack");
    }
    for(unsigned mismatch=0;mismatch<8;++mismatch)for(bool routed:{false,true}){
        w.initialize(!routed,2);w.pressed=true;w.routed=routed;
        const auto correct=w.requested;
        switch(mismatch){
        case 0:w.requested.address=w.extra;break;
        case 1:++w.requested.serial;break;
        case 2:++w.requested.unit;break;
        case 3:++w.requested.unit_serial;break;
        case 4:++w.requested.side;break;
        case 5:w.requested.kind=Horse;break;
        case 6:w.put(World::enemy+0x28,World::environment+4);break;
        case 7:w.replace=true;break;
        }
        NativeBridge b(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);w.bridge=&b;
        check(b.prepare(World::witness,1,w.owner(),!routed)==1&&w.pressed&&w.takes==unsigned(mismatch==7)&&
            !w.starts&&!w.prepares&&!b.occupied()&&!b.replay_errors(),"Wrong, stale or replacement target consumed");
        w.requested=correct;w.replace=false;w.put(World::enemy+0x28,World::environment);
        check(!b.prepare(World::witness,2,w.owner(),!routed)&&!w.pressed&&w.starts==unsigned(routed)&&
            b.occupied()!=routed&&(routed||b.snapshot().action==Action::Attack)&&
            w.committed.defender_address==World::enemy&&w.committed.outcome==(routed?5u:0u),
            "Unrelated witness prevented the next exact match");
    }
    w.initialize(false,5);w.pressed=true;w.requested.address=w.extra;
    NativeBridge defense(w.reader(),w.selection(),w.playable(),World::engine,{0,5,true},true,true,true);
    w.bridge=&defense;
    check(!defense.prepare(World::witness,1,w.owner())&&defense.snapshot().action==Action::Defend&&
        defense.occupied()&&!w.takes&&!w.starts,"Unrelated incoming attack bypassed defense");
    std::cout<<"PASS 174: exact crowd target, one native roll, reservation cleanup, unrelated defense, routing and token replacement.\n";
}
int main(){try{using namespace qte;verify_manual175();verify_target174();PreparedWorld w;unsigned cases=0;
 for(uint32_t outcome=0;outcome<=5;++outcome)for(bool attack:{false,true})for(bool success:{false,true}){
  w.initialize(attack,outcome);w.put(World::unit1+0xf7c,1u);w.put(World::unit2+0xf7c,1u);
  NativeBridge b(w.reader(),w.selection(),w.ports(),World::engine,{0,5,true},true,true,true);w.bridge=&b;
  auto own=w.owner();check(b.prepare(World::witness,1,own)==0&&b.occupied(),"Strict special/ranged encounter not gated");
  check(w.committed.outcome==0&&w.rolls==1,"Stock fatal/special result escaped initial registration");
  check(b.update(World::witness,1)==0&&w.updates==0,"Unanswered native animation advanced");
  auto prompt=b.snapshot();b.frame(own,success?prompt.ideal:0,false,true,prompt.serial,attack,!attack);
  check(b.prepare(World::witness,1,own)==0&&w.resumes==1&&w.rolls==1,"Answered strict encounter did not replay once");
  check(w.committed.outcome==(attack?(success?5u:0u):(success?0u:5u)),"QTE did not exclusively choose outcome");++cases;
 }
 for(unsigned mode=0;mode<5;++mode){
  w.initialize(true,5);NativeBridge b(w.reader(),w.selection(),w.ports(),World::engine,{0,5,true},true,true,true);w.bridge=&b;auto own=w.owner();
  if(mode==0){check(b.prepare(World::witness,1,own,false)==1&&w.prepares==0&&w.rolls==0,"Cooldown forwarded stock melee");continue;}
  b.prepare(World::witness,1,own);
  if(mode==1)b.release();if(mode==2){own.lease++;b.frame(own,.1,false,true,b.snapshot().serial,false,false);}
  if(mode==3){
   const auto locked=b.snapshot();w.put(World::unit1+0xce8,99u);
   b.frame(own,locked.ideal,false,true,locked.serial,true,false);
   check(b.snapshot().result==Result::Success,"Unit facts invalidated a locked pair");
   check(b.prepare(World::witness,1,own)==0&&w.resumes==1&&w.rolls==1&&w.committed.outcome==5,
         "Locked pair did not commit the original answer");
   continue;
  }
  if(mode==4)b.teardown();
  check(b.prepare(World::witness,1,own)==1&&w.prepares==1&&w.resumes==0,"Cancellation/context loss replayed a stock animation");
 }
 w.initialize(true,5);w.put(World::unit2+0x2a4,0u);NativeBridge missing(w.reader(),w.selection(),w.ports(),World::engine,{0,5,true},true,true,true);w.bridge=&missing;
 check(missing.prepare(World::witness,1,w.owner())==1&&w.prepares==0,"Unknown facts silently resumed stock melee");
 // Native witness scope includes extras and prepared lists, not only backlinks.
 w.initialize(true,5);w.put(World::player+0x688,0u);w.put(World::witness+0x24,0u);w.put(World::witness+0x48,1u);w.put(World::witness+0x3c,World::player);
 check(strictmelee::includes(w.reader(),World::player,World::witness),"Extra native participant bypassed scope");
 // Mixed native participant list narrowed to a validated free opposing pair.
 w.initialize(true,5);w.put(World::player+0x688,0u);w.put(World::enemy+0x688,0u);w.put(World::witness+0x24,3u);
 const auto extra213=World::witness+0xe000;
 memcpy(w.bytes.data()+extra213-World::start,w.bytes.data()+World::enemy-World::start,0x700);
 w.put(extra213+0x1c8,99u);w.put(World::witness+0x18,extra213);
 check(strictmelee::narrow(w.reader(),write_world,&w,World::engine,World::witness,w.owner().actor,release_world213)&&w.get<uint32_t>(World::witness+0x24)==2&&released213==1,"Multi-participant native melee reservation not released");
 UnitState a{Required|Strength|Environment|EffectiveCombat,2,2,10,.5f,.8f,false,0,5},e=a;Difficulty d,hard,easy;
 check(difficulty(a,e,d),"Native-score context rejected");a.combat_score=35;e.combat_score=-5;
 check(difficulty(a,e,easy)&&easy.duration>d.duration&&easy.tolerance>d.tolerance,"Effective native combat advantage ignored");
 a.combat_score=-5;e.combat_score=35;check(difficulty(a,e,hard)&&hard.duration<d.duration,"Enemy native bonuses did not increase difficulty");
 a=e;a.morale=5;e.morale=5;check(difficulty(a,e,hard)&&hard.duration<.5f&&hard.tolerance<=.014f,"Two wavering units canceled the severe own penalty");
 a.fatigue=5;check(difficulty(a,e,easy)&&easy.duration<hard.duration,"Own exhaustion did not compound wavering");
 a.combat_score=INFINITY;check(!difficulty(a,e,d),"Invalid native score fabricated difficulty");
 std::cout<<"PASS: "<<cases<<" strict special/normal/ranged attack and defence outcomes; pending clip hold; cooldown/cancellation/context-loss stock bypass rejection; mixed participant scope/pair narrowing; native effective scores and severe absolute wavering/exhaustion. Synthetic engine only.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
