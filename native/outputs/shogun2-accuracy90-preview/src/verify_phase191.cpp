// No game files, networking or wall-clock sleeps. Build x86 or x64 with /fp:strict.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "phase_fixture191.h"
#include "phase_motion191.h"
#include <iostream>
#include <thread>
#include <random>
#include <iomanip>

namespace {
using namespace trial191;
constexpr auto tick=period_us;
unsigned checked=0;
void test(bool value,const char* label) {
    ++checked;
    expect(value,label);
}
bool nothing(const Pair& p,Receipt& out) { out=receipt(p,id(p.phase())); return true; }
bool idle(unsigned,const Pair& p,Receipt& out) { return nothing(p,out); }
void gates() {
    test(request(nullptr)==Request::Off && request(L"on")==Request::Off &&
         request(L"request ")==Request::Off && installed_gate(request(L"observe"))==Gate::ObserveOnly &&
         installed_gate(request(L"request"))==Gate::NoCarrier,"opt in");
    auto a=offer(0),b=offer(1);
    Session inactive(a);
    for(unsigned i=0;i<FieldCount;++i) {
        auto bad=b; bad.id[i][7]^=1;
        test(inactive.open(bad,0)==Gate::Disagreement && inactive.state()==State::Original,"content gate");
        bad.id[i]={};
        test(inactive.open(bad,0)==Gate::Unsupported,"missing identity");
    }
    for (unsigned i=0;i<13;++i) {
        auto bad=b;
        switch(i) {
        case 0:bad.opted_in=false;break;
        case 1:bad.testing=false;break;
        case 2:bad.private_match=false;break;
        case 3:bad.multiplayer_land=false;break;
        case 4:bad.normal_speed=false;break;
        case 5:++bad.protocol;break;
        case 6:bad.roster=7;break;
        case 7:bad.rate=2;break;
        case 8:bad.seat=0;break;
        case 9:bad.session=2;break;
        case 10:bad.support=0;break;
        case 11:++bad.epoch;break;
        case 12:bad.epoch=0;break;
        }
        test(inactive.open(bad,0)!=Gate::Offline && inactive.state()==State::Original,"eligibility");
    }
    test(inactive.queue(1,transaction(1))==Result::Stopped && inactive.depth()==0,"inert");
    test(inactive.open(b,0)==Gate::Offline,"valid");
    Result result=Result::Wait;
    std::thread nonowner([&]{result=inactive.queue(1,transaction(1));});
    nonowner.join();
    test(result==Result::Stopped && inactive.depth()==0 && inactive.state()==State::Active,"foreign writer");
}
void overflow() {
    Peers p;
    for (U32 i=1;i<=max_pending;++i) ok(p.first.queue(i,transaction(i)));
    const auto held=transaction(max_pending+1);
    test(p.first.queue(70,held)==Result::Busy && p.first.depth()==max_pending,"backpressure");
    Bytes x,y;
    test(p.first.propose(tick-1,x)==Result::Wait,"not before deadline");
    ok(p.first.propose(tick,x));
    auto saved=x;
    test(p.first.sent(false)==Result::Wait && p.first.depth()==max_pending,"send rejection");
    x.back()^=1;
    ok(p.first.propose(tick+100,x));
    test(x==saved,"retry froze all records");
    ok(p.first.sent(true));
    ok(p.first.queue(tick+200,held));
    Digest d{};
    test(p.first.prepare(tick+200,allow,d)==Result::Wait,"missing empty");
    ok(p.second.propose(tick,y)); ok(p.second.sent(true));
    ok(p.second.receive(0,x)); ok(p.first.receive(1,y));
    U32 seen[2]{};
    auto consume=[&](unsigned side,const Pair& pair,Receipt& r) {
        test(pair.by_seat[1].orders.empty(),"idle filled");
        for (const auto& item:pair.by_seat[0].orders) {
            test(item.serial==++seen[side] && item.records==transaction(item.serial).records,"lost stop/order");
        }
        return nothing(pair,r);
    };
    p.write(tick+200,[](U32,const Pair&){return true;},consume);
    for (U32 i=2;i<=4;++i) p.step(i*tick,consume);
    test(seen[0]==65 && seen[1]==65 && p.first.metrics().peak==64 &&
         p.first.metrics().carry==33 && p.first.metrics().blocked==1 && p.first.metrics().retries==1,
         "bounded final drain");
    ok(p.first.retry(1,x));
    test(x==saved && p.second.receive(0,x)==Result::Wait,"committed duplicate");
    p.close();
    Peers bytes;
    for (U32 i=1;i<=8;++i) ok(bytes.first.queue(i,transaction(i,capacity)));
    test(bytes.first.queue(10,transaction(9))==Result::Busy && bytes.first.metrics().peak_bytes==max_buffer,
         "pending byte limit");
    bytes.step(tick,idle);
    test(bytes.first.depth()==7,"initial byte limit");
    bytes.step(2*tick,idle);
    test(bytes.first.depth()==7,"two halves exceeded one native BCQ");
    for(U32 k=3;k<=16;++k)bytes.step(k*tick,idle);
    test(bytes.first.depth()==0 && bytes.first.metrics().empty==8,"payload stranded");
    bytes.close();
    Peers invalid;
    ok(invalid.second.queue(1,transaction(1,capacity)));
    invalid.step(tick,idle);
    invalid.send(2*tick,x,y);
    Batch bad{2,1,invalid.first.prior(),{transaction(2)}};
    y=pack(invalid.b,invalid.first.configuration(),bad);
    ok(invalid.first.receive(1,y));
    test(invalid.first.prepare(2*tick,allow,d)==Result::Stopped &&
         invalid.first.reason()==Reason::Payload,"malformed second-half overspend");
    Peers combined;
    auto multi=transaction(1);
    auto suffix=transaction(42,22,5);
    multi.records.insert(multi.records.end(),suffix.records.begin(),suffix.records.end());
    ok(combined.first.queue(77,multi));
    combined.step(tick,[&](U32,const Pair& pair,Receipt& r){
        auto& list=pair.by_seat[0].orders;
        test(list.size()==1 && list.front().records==multi.records,"atomic group");
        return nothing(pair,r);
    });
    test(combined.first.commit(tick,1,d,nothing)==Result::Wait,"double commit");
}
void faults() {
    for (unsigned which=0;which<22;++which) {
        Peers peers;
        auto& first=peers.first;
        auto& second=peers.second;
        ok(first.queue(10,transaction(1)));
        ok(second.queue(10,transaction(1)));
        Bytes x,y;
        peers.send(tick,x,y);
        Digest d{};
        const auto stop=[&](Reason why){
            test(first.state()==State::Stopped && first.reason()==why &&
                 first.queue(tick+5,transaction(2))==Result::Stopped &&
                 first.open(peers.b,tick)==Gate::Unsupported,"sticky abort");
        };
        if (which<8) {
            const unsigned indices[]{0,4,8,20,24,88,header+4,header+8};
            y[indices[which]]^=1;
            first.receive(1,y); stop(Reason::Payload);
        } else if (which==8) {
            y[56]^=2; ok(first.receive(1,y));
            first.prepare(tick,allow,d); stop(Reason::StateHash);
        } else if (which==9) {
            y[header]^=2; ok(first.receive(1,y));
            first.prepare(tick,allow,d); stop(Reason::Sequence);
        } else if (which==10) {
            ok(first.receive(1,y)); y.back()^=1;
            first.receive(1,y); stop(Reason::Conflict);
        } else if (which==11) {
            first.receive(0,x); stop(Reason::Session);
        } else if (which==12) {
            first.prepare(tick+timeout+1,allow,d); stop(Reason::Expired);
        } else if (which==13) {
            first.prepare(tick-1,allow,d); stop(Reason::Time);
        } else if (which==14) {
            first.disconnect(); stop(Reason::Connection);
        } else if (which==15) {
            first.pause(1,0,first.prior()); stop(Reason::Transition);
        } else if (which==16) {
            ok(first.receive(1,y));
            first.prepare(tick,[](const Pair&){return false;},d);
            stop(Reason::Authority);
        } else if (which==17) {
            ok(first.receive(1,y)); ok(first.prepare(tick,allow,d)); d[1]^=1;
            first.commit(tick,1,d,nothing); stop(Reason::Manifest);
        } else if (which==18) {
            ok(first.receive(1,y)); ok(first.prepare(tick,allow,d));
            first.commit(tick,1,d,[](const Pair&,Receipt& r){r={1,1,100,100,id(1)};return true;});
            stop(Reason::Clock);
        } else if (which==19) {
            y[16]=3; first.receive(1,y); stop(Reason::Sequence);
        } else if (which==20) {
            ok(first.receive(1,y)); ok(first.prepare(tick,allow,d));
            first.commit(tick,1,d,[](const Pair&,Receipt&){return false;}); stop(Reason::Execution);
        } else {
            ok(first.receive(1,y)); ok(first.prepare(tick,allow,d));
            first.commit(tick,1,d,[&](const Pair& p,Receipt& r){
                first.commit(tick,1,d,nothing); return nothing(p,r);
            });
            stop(Reason::Transition);
        }
        test(first.phase()==0,"advanced on fault");
    }
}
void deadlines() {
    const auto allowed=[](unsigned,const Pair&){return true;};
    for (const U64 delay:{tick-1,tick,tick+1,2*tick}) {
        Peers p;
        U64 due=tick,prior=0;
        for (unsigned n=1;n<=128;++n) {
            test(p.first.due()==due && p.second.due()==due,"vote boundary");
            p.deliver(due);
            const U64 at=due+delay;
            p.write(at,allowed,idle);
            if (!(n&1)) {
                test(!prior || at-prior==2*std::max(tick,delay),"lost period or burst");
                prior=at;
            }
            due+=std::max(tick,delay);
        }
        p.close();
    }
    Peers spike;
    U64 last=0;
    for (unsigned n=1;n<=100;++n) {
        const auto due=spike.first.due();
        const auto at=due+(n%20?40000:100000);
        spike.deliver(due);
        spike.write(at,allowed,idle);
        if (!(n&1)) {
            test(at-last>=tick && (!(n%20) || at-last<=3*tick),"compressed result");
            if (!(n%20))test(at-last==160000,"spike must stay measurable");
            last=at;
        }
    }
    spike.close();
}
void recovery() {
    Peers p;
    Bytes x,y,one;
    p.send(tick,x,y); one=y;
    ok(p.second.receive(0,x));
    Digest a{},b{};
    test(p.first.prepare(tick,allow,a)==Result::Wait,"lost first");
    ok(p.second.prepare(tick,allow,b));
    ok(p.second.retry(1,y)); test(y==one,"immutable");
    ok(p.first.receive(1,y)); ok(p.first.prepare(tick,allow,a));
    ok(p.second.commit(tick,0,a,nothing));
    ok(p.second.propose(2*tick,y)); ok(p.second.sent(true));
    ok(p.first.receive(1,y));
    test(p.first.phase()==0 && p.first.metrics().reorders==1,"no bypass");
    ok(p.first.commit(tick+200,1,b,nothing));
    ok(p.first.propose(2*tick,x)); ok(p.first.sent(true)); ok(p.second.receive(0,x));
    p.write(2*tick,[](unsigned,const Pair&){return true;},idle);
    ok(p.first.pause(1,2,p.second.prior())); ok(p.second.pause(0,2,p.first.prior()));
    const U64 after=10000000;
    test(p.first.propose(after,x)==Result::Stopped && p.first.phase()==2,"paused");
    ok(p.first.resume(p.b,2,p.second.prior(),after)); ok(p.second.resume(p.a,2,p.first.prior(),after));
    test(p.first.due()==after+tick && p.second.due()==p.first.due(),"resume grid");
    test(p.first.receive(1,one)==Result::Wait,"historical retry");
    p.step(after+5*tick,idle);
    test(p.first.due()==after+6*tick && p.first.metrics().late==1 &&
         p.first.propose(after+5*tick,x)==Result::Wait,"no burst");
    for (U32 i=4;i<=66;++i) p.step(p.first.due(),idle,(i&1)!=0);
    test(p.first.receive(1,one)==Result::Stopped && p.first.reason()==Reason::History,"expired history");
    auto newA=offer(0,1,388),newB=offer(1,1,388);
    Session next(newA);
    test(next.open(newB,0)==Gate::Offline && next.receive(1,one)==Result::Stopped,"prior battle");
    Peers rejoin;
    ok(rejoin.first.pause(1,0,rejoin.second.prior()));
    test(rejoin.first.resume(newB,0,rejoin.second.prior(),1)==Result::Stopped,"foreign rejoin");
    Peers divergent;
    divergent.step(tick,idle); divergent.step(2*tick,idle);
    test(divergent.first.finish(1,2,id(928))==Result::Stopped,"final digest");
}
void motion() {
    const Identity who{300,12,44,11,0,907,199,3,87};
    const Route go{who,27,11,1,1,id(701)};
    const Plan plan{go,90,41,id(50),id(51),id(52),id(53),id(54),true,true,true};
    const XZ origin{0,.24f},fwd{0,.28f},back{0,-.28f},speed{0,2.8f};
    const XZ midpoint=origin+fwd*.5f, end=origin+back, split=midpoint+back*.5f;
    const float required=std::abs(end.z-midpoint.z)/.05f;
    test(std::abs(midpoint.z-.38f)<.00001f && std::abs(end.z+.04f)<.00001f &&
         std::abs(required-8.4f)<.00001f && std::abs(split.z-.24f)<.00001f,"reversal counterexample");
    auto zero=go; zero.id.actor=0; zero.id.target=0;
    test(readiness(1,zero.id,&zero,&zero)==Path::Ready,"native zero identity");
    Plan open=plan; open.sealed=false;
    Displacement manual; XZ change{};
    test(manual.begin(1,who,open,&go,origin,fwd,speed,change)==Motion::FullStepOnly &&
         change==XZ{} && origin+change+back==end,"preserve original endpoint");
    auto late=go; late.usable=2;
    test(readiness(1,who,&late,&late)==Path::Pending && readiness(1,who,&go,nullptr)==Path::Pending &&
         readiness(2,who,&late,&late)==Path::Ready,"guard pending");
    auto gated=plan;
    gated.route=late;
    Displacement waiting;
    XZ withheld=fwd;
    test(waiting.begin(1,who,gated,&late,origin,fwd,speed,withheld)==Motion::Hold &&
         waiting.begin(3,who,gated,nullptr,origin,fwd,speed,withheld)==Motion::Hold &&
         withheld==XZ{},"motion while waiting");
    gated.sealed=false;
    test(waiting.begin(3,who,gated,&late,origin,fwd,speed,withheld)==Motion::FullStepOnly &&
         withheld==XZ{},"ready mutable plan");
    gated.route.success=0;
    Displacement denied;
    test(denied.begin(3,who,gated,&gated.route,origin,fwd,speed,withheld)==Motion::Discard &&
         withheld==XZ{},"failed route reused old heading");
    for (int i=0;i<6;++i) {
        Route mismatch=go;
        if (!i) mismatch.usable=2;
        if (i==1) ++mismatch.version;
        if (i==2) ++mismatch.route;
        if (i==3) ++mismatch.result[0];
        if (i==4) mismatch.success=0;
        if (i==5) ++mismatch.id.target;
        test(readiness(2,who,&go,&mismatch)==Path::Disagree,"route mismatch");
        Displacement conflict;
        test(conflict.begin(1,who,open,&mismatch,origin,fwd,speed,withheld)==Motion::Abort &&
             withheld==XZ{},"conflicting peers advanced");
    }
    for (int i=0;i<8;++i) {
        Identity stale=who;
        if (i==0) ++stale.grant;
        if (i==1) ++stale.owner;
        if (i==2) ++stale.generation;
        if (i==3) ++stale.target_generation;
        if (i==4) ++stale.serial;
        if (i==5) ++stale.epoch;
        if (i==6) stale.generation=0;
        if (i==7) ++stale.unit;
        test(readiness(1,stale,&go,&go)==Path::Stale,"obsolete completion");
        Displacement discarded;
        test(discarded.begin(1,stale,plan,&go,origin,fwd,speed,withheld)==Motion::Discard &&
             withheld==XZ{},"obsolete completion authorized a full stride");
    }
    for (int i=0;i<12;++i) {
        Displacement d;
        test(d.begin(1,who,plan,&go,origin,fwd,speed,change)==Motion::Midpoint,"sealed start");
        auto updated=plan;
        if (!i) updated.saved[0]^=1;
        if (i==1) updated.grid[0]^=1;
        if (i==2) updated.collision[0]^=1;
        if (i==3) updated.contact[0]^=1;
        if (i==4) updated.events[0]^=1;
        if (i==5) ++updated.route.id.generation;
        if (i==6) ++updated.cell;
        if (i==7) ++updated.surface;
        test(d.settle(i==8?3:2,who,updated,&go,i==9?origin:midpoint,
                      i==10?XZ{}:speed,i==11?back:fwd,change)==Motion::Abort,"stale residual");
    }
    std::mt19937 gen(191);
    auto uniform=[&](){return float(int(gen()%2000001)-1000000)/1000000.f;};
    unsigned naive=0;
    for (unsigned i=0;i<100000;++i) {
        const XZ x{uniform()*100,uniform()*100},v{uniform(),uniform()},velocity=v*10.f;
        Displacement d;
        XZ h{},r{};
        test(d.begin(1,who,plan,&go,x,v,velocity,h)==Motion::Midpoint,"half");
        test(d.settle(2,who,plan,&go,x+h,velocity,v,r)==Motion::Residual,"residual");
        test(d.verify(plan,x+h+r,velocity)==Motion::Complete && x+h+r==x+v,"drift");
        if (!(x+h+h==x+v)) ++naive;
    }
    test(naive>0,"rounding control");
    Curve visible{origin,end};
    const XZ shown=visible.sample(.37f);
    visible.publish(.37f,midpoint);
    test(visible.sample(0)==shown && visible.sample(1)==midpoint,"visible discontinuity");
    std::cout<<"reversal "<<required<<" vs 2.8, full "<<end.z<<", unsafe split "<<split.z
             <<", naive drift "<<naive<<"/100000, compensated 0. ";
}
}
int main() {
    try {
        gates(); overflow(); faults(); recovery(); deadlines(); motion();
        std::cout<<"PASS "<<checked<<" checks, "<<8*sizeof(void*)<<"-bit, 2 x 50 ms, one world result. "
                 <<"65 retained in 32/32/1, 1 item refusal, byte limit "<<phase191::max_buffer<<".\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"Failure after "<<checked<<" checks: "<<e.what()<<'\n';
        return 1;
    }
}
