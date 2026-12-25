#define PREPARED_FIXTURE_ENTRY legacy_prepared181
#include "verify_prepared_bridge.cpp"
#undef PREPARED_FIXTURE_ENTRY
#include "ordered_bridge181.h"
#include "qte_transport.h"
using namespace qte;

static void answer181(duel181::Side& s,bool success){
    check(!s.done() && s.score.active,"No synchronized prompt");
    const auto age=s.score.ideal;
    const auto shown=s.view(age,false);
    check(in_success_zone(shown),"Missed the original render zone");
    const bool left=attacking(shown.action);
    coop181::Actor row{};
    row.lease.generation=unsigned(s.pair.lease);
    row.response_serial=8;
    row.response={s.token,shown.opponent,shown.opponent_unit,unsigned((left==success)?Button::Left:Button::Right),
                  unsigned(std::llround(age*1e6))};
    auto stale=row;stale.response.token^=1;
    s.advance(age,stale);check(!s.done(),"Another encounter answered");
    stale=row;stale.response.formation++;
    s.advance(age,stale);check(!s.done(),"Wrong opponent answered");
    stale=row;stale.lease.generation++;
    s.advance(age,stale);check(!s.done(),"Stale owner answered");
    stale=row;stale.response.elapsed_us+=500000;
    s.advance(age,stale);check(!s.done(),"Future input accepted");
    s.advance(age+.35,row);
    check(s.done() && s.score.result==(success?Result::Success:Result::WrongButton),"Missed the presented action");
    row.response.button=left?2:1;
    s.advance(age+.45,row);check(s.score.result==(success?Result::Success:Result::WrongButton),"Second response rerolled the event");
}

static void delayed_answers189(){
    // Recorded press phases and ordered arrival offsets from a 10 Hz co-op
    // game, plus each seat's 95th-percentile delay. The unit modifiers and
    // zone seeds are fixtures, chosen to put these phases inside the zone.
    constexpr double step=.1f;
    struct Sample {unsigned us,tick,delay,seed;};
    const Sample samples[]={{3490467,45,10,1},{1613423,21,5,15872},{1217796,16,4,11400},
                            {3490467,47,12,1},{3490467,41,6,1}};
    Pair id{37,12,111,222,33,44};
    UnitState own{},other{};own.known=other.known=Required|EffectiveCombat;
    own.strength=other.strength=0;own.combat_score=22;
    unsigned runs=0;
    for(auto sample:samples)for(auto role:{Action::Attack,Action::Defend})for(bool wrong:{false,true}){
        duel181::Side side{};
        check(side.start(id,role,own,other,0,sample.seed),"Delayed prompt failed");
        auto observer=side;
        const double elapsed=sample.us/1e6;
        const auto shown=side.view(elapsed,false);
        check(shown.result==Result::Pending && in_success_zone(shown),"Delayed input not in zone");
        coop181::Actor a{};a.lease.generation=12;
        const auto limit=side.limit();
        for(unsigned i=0;i<=sample.tick;++i){
            if(i==0)a.delivery_ticks=sample.delay;
            if(i==sample.tick-3)a.delivery_ticks=sample.delay-3;
            if(i==sample.tick){
                a.delivery_ticks=sample.delay;a.response_serial=712;
                a.response={sample.seed,id.opponent,id.opponent_unit,attacking(role)!=wrong?1u:2u,sample.us};
            }
            side.advance(i*step,a,step);
            observer.advance(i*step,a,step);
            if(i<sample.tick){
                check(!side.done() && !observer.done(),"Input timed out in flight");
                if(i*step>=limit)check(side.view(i*step,false).result==Result::Timeout,
                                       "Transit exposed extra response time");
            }
        }
        const auto grade=wrong?Result::WrongButton:Result::Success;
        check(side.score.result==grade && observer.score.result==grade &&
              side.score.response_elapsed==elapsed && observer.score.response_elapsed==elapsed &&
              side.limit()==limit,"Arrival time affected shared score");
        ++runs;
    }
    for(unsigned test=0;test<4;++test){
        duel181::Side s{};
        check(s.start(id,Action::Attack,own,other,0,1),"Deadline prompt failed");
        coop181::Actor a{};a.lease.generation=12;a.delivery_ticks=coop181::max_age;
        s.advance(0,a,step);
        check(s.delivery==duel181::maximum_transit,"Unbounded actor delay");
        a.response_serial=10;
        a.response={1,id.opponent,id.opponent_unit,1,3490467};
        if(test==0)a.response.elapsed_us=unsigned(std::ceil(s.limit()*1e6));
        if(test==1)a.response.elapsed_us=500000; // old frame
        if(test==2)a.response_serial=0; // lost command
        if(test==3)a.response.token++; // unrelated encounter
        s.advance(4.5,a,step);
        check(!s.done() && s.view(4.5,false).result==Result::Timeout,"Stale input revived the meter");
        s.advance(s.limit()+duel181::maximum_transit,a,step);
        check(s.done() && s.score.result==Result::Timeout,"No bounded timeout after packet loss");
        ++runs;
    }
    // The initiating seat and the opponent watch different prompts. Their
    // ordered ticks are shared even when one answer arrives much later.
    for(auto role:{Action::Attack,Action::Defend})for(bool first_ok:{false,true})for(bool second_ok:{false,true}){
        duel181::Exchange host{},guest{};
        for(auto* peer:{&host,&guest})
            check(peer->begin(id,role,own,other,0,1,13,90,step,1),"Peer duel failed");
        coop181::Actor seats[2]{};
        seats[0].lease.generation=12;seats[0].delivery_ticks=12;
        seats[1].lease.generation=13;seats[1].delivery_ticks=6;
        for(unsigned i=0;i<60 && !host.complete();++i){
            const auto age=host.age(90+i);
            for(auto* side:{&host.first,&guest.second}){
                auto& seat=seats[side->seat];
                const double at=2.*side->score.duration-side->score.ideal;
                const auto sent=unsigned(std::floor(at/step));
                if(i==sent)check(in_success_zone(side->view(at,false)),"Bad reverse pass");
                if(i==sent+seat.delivery_ticks){
                    const bool correct=side->seat?second_ok:first_ok;
                    const bool left=attacking(side->score.action)==correct;
                    seat.response={side->token,side->pair.opponent,side->pair.opponent_unit,left?1u:2u,
                                   unsigned(std::llround(at*1e6))};
                    seat.response_serial=12;
                }
            }
            host.first.advance(age,seats[0],step);host.second.advance(age,seats[1],step);
            guest.second.advance(age,seats[1],step);guest.first.advance(age,seats[0],step);
            check(host.first.score.result==guest.first.score.result && host.second.score.result==guest.second.score.result &&
                  host.complete()==guest.complete(),"Peer grades diverged");
            if(!seats[0].response_serial || !seats[1].response_serial)
                check(!host.complete(),"Single in-flight decision ended the pair");
        }
        const bool hit=attacking(role)?first_ok&&!second_ok:second_ok&&!first_ok;
        check(host.complete() && guest.complete() && host.hit()==hit && guest.hit()==hit &&
              host.first.score.result==(first_ok?Result::Success:Result::WrongButton) &&
              host.second.score.result==(second_ok?Result::Success:Result::WrongButton),
              "Asymmetric delivery changed PvP combat");
        ++runs;
    }
    std::cout<<"PASS "<<runs<<" delayed or missing answers, attack and defense, 4-12 ordered ticks\n";
}
int main(){try{
    delayed_answers189();
    PreparedWorld w;
    unsigned cases=0;
    for(bool attack:{false,true})for(unsigned stock=0;stock<=5;++stock)
    for(bool pvp:{false,true})for(bool one:{false,true})for(bool two:{false,true}){
        w.initialize(attack,stock);
        OrderedBridge181 pair(w.reader(),w.selection(),w.ports(),World::engine);
        w.bridge=&pair.gate;
        check(!pair.gate.prepare(World::witness,1,w.owner())&&w.prepares==1&&w.rolls==1,
              "No original selection");
        const auto baseline=pair.gate.snapshot();
        check(pair.start(1,pvp?0:coop181::missing,pvp?11:0,30,.1,1),"Pair failed to register");
        auto& duel=pair.duel;
        check(baseline.duration==duel.first.score.duration && baseline.zone_width==duel.first.score.zone_width &&
              baseline.tolerance==duel.first.score.tolerance && baseline.action==duel.first.score.action &&
              response_deadline(baseline)==response_deadline(duel.first.score),"Solo difficulty/role changed");
        check(!duel.complete()&&pair.valid(),"Fresh lock lost");
        answer181(duel.first,one);
        if(pvp){
            check(!duel.complete() && !w.resumes && attacking(duel.second.score.action)!=attack,
                  "One player affected the other meter");
            answer181(duel.second,two);
        }
        const bool hit=attack?(one&&(!pvp||!two)):(!one&&(!pvp||two));
        check(duel.complete() && duel.hit()==hit,"Wrong hit/block composition");
        check(!pair.finish() && w.resumes==1 && w.rolls==1 && w.committed.outcome==(hit?5u:0u),
              "Cached verdict or native transition changed");
        check(pair.finish()==1 && w.resumes==1 && w.rolls==1,"Pair replayed twice");
        ++cases;
    }
    for(unsigned i=0;i<5;++i){
        w.initialize(i%2!=0,5);
        OrderedBridge181 pair(w.reader(),w.selection(),w.ports(),World::engine);w.bridge=&pair.gate;
        check(!pair.gate.prepare(World::witness,1,w.owner())&&
              pair.start(1,coop181::missing,0,90,.1,2),"Timeout or stale fixture failed");
        auto& side=pair.duel.first;
        const auto before=side.view(0,true);
        check(before.paused && before.response_elapsed==0 && before.result==Result::Pending,"Paused meter changed");
        coop181::Actor a{};a.lease.generation=9;
        side.advance(side.limit()+.5,a);
        check(!side.done()&&side.view(side.limit()+.5,false).result==Result::Timeout,"Transit extended the visible window");
        side.advance(side.limit()+1,a);
        check(side.score.result==Result::Timeout,"Missing answer held the pair");
        if(i==0)w.put(World::player+0x688,0u);
        if(i==1)w.put(World::enemy+0x688,0u);
        if(i==2)pair.gate.removed(World::witness,1);
        if(i<3)check(pair.finish()==1&&!w.resumes,"Stale pair touched the engine");
        else check(!pair.finish()&&w.resumes==1,"Timeout failed to release");
        ++cases;
    }
    std::cout<<"PASS "<<cases<<" synchronized meters, simultaneous input, native role replay, timeout and retirement\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
