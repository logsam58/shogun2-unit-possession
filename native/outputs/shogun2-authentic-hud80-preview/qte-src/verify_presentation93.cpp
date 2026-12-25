#define QTE_SESSION_FIXTURE_ONLY
#include "verify_session.cpp"
#include "qte_presentation93.h"
#include <iostream>
int main(){try{using namespace qte;unsigned cases=0;
 UnitState own{Required|Strength,2,2,0,.5f,.8f,false};Pair pair{1,2,1,2,1,2};
 for(unsigned hz:{30u,60u,75u,120u,144u,165u,240u,360u})for(unsigned n=1;n<350;++n){
  const double age=double(n)/140.;Event event;check(event.begin(pair,Action::Attack,own,own,.47f),"Event start");event.update(pair,own,own,age,false);
  auto current=event.snapshot(),seen=current;seen.elapsed=std::max(0.f,seen.elapsed-float(1./hz));seen.response_elapsed=std::max(0.,seen.response_elapsed-1./hz);
  auto expected=in_success_zone(seen)?Result::Success:reticle_position(seen)<zone_left(seen)?Result::Early:Result::Late;
  check(event.press_visible93(current.serial,Button::Left,true,seen)==expected,"Visible marker and judgement diverged across refresh rate");
  check(std::abs(reticle_position(event.snapshot())-reticle_position(seen))<1e-6,"Feedback jumped away from clicked frame");++cases;
 }
 for(unsigned bad=0;bad<8;++bad){Event event;event.begin(pair,Action::Attack,own,own,.5f);event.update(pair,own,own,.4,false);auto s=event.snapshot();
  if(bad==0)++s.serial;if(bad==1)++s.opponent;if(bad==2)++s.opponent_unit;if(bad==3)s.paused=true;if(bad==4)s.result=Result::Success;if(bad==5)s.elapsed=NAN;if(bad==6)s.response_elapsed=2;if(bad==7)s.zone_width=NAN;
  check(event.press_visible93(event.snapshot().serial,Button::Left,true,s)==Result::Pending,"Invalid frame judged");++cases;
 }
 {Event e;e.begin(pair,Action::Attack,own,own);e.update(pair,own,own,.5,false);auto old=e.snapshot();e.update(pair,own,own,3,false);
  check(e.press_visible93(old.serial,Button::Left,true,old)==Result::Timeout,"Late click revived expired event");++cases;}
 {Event e;e.begin(pair,Action::Defend,own,own);e.update(pair,own,own,.4,false);auto s=e.snapshot();check(e.press_visible93(s.serial,Button::Left,true,s)==Result::WrongButton,"Wrong mouse side accepted");++cases;}
 {transport::Payload p;p.pid=1;p.enabled=p.occupied=1;p.lease=2;p.anchor={1,100,0,.1,1,true,false};p.published_wall=100;Event e;e.begin(pair,Action::Attack,own,own);p.prompt=e.snapshot();
  Frame93 f{p.prompt,1,2,100};Click c;check(frame_click93(p,f,100.01,true,false,true,c)&&c.visible93,"Fresh renderer frame refused");
  for(unsigned bad=0;bad<5;++bad){auto wrong=f;if(bad==0)++wrong.battle;if(bad==1)++wrong.lease;if(bad==2)++wrong.shown.serial;if(bad==3)wrong.submitted=99.9;if(bad==4)wrong.submitted=101;
   check(!frame_click93(p,wrong,100.01,true,false,true,c),"Stale/foreign/future frame accepted");++cases;}
  p.prompt.paused=true;p.anchor.paused=true;f.shown.paused=true;f.submitted=99;check(frame_click93(p,f,100.01,true,false,true,c)&&c.paused&&!c.visible93,"Paused button levels caused stale-presentation cancellation");++cases;
 }
 {SessionFixture f;f.world.setup(true,0);Session s(f.world.reader(),f.world.selection(),f.calls(),World::engine,{0,5,true},true,false,false,false,true);f.session=&s;auto owner=f.world.owner();s.prepare(World::witness,1,owner,{1,0,100,.1,1},true);
  auto serial=s.publication(1,100).prompt.serial;s.levels(true,false);auto busy=owner;busy.observation_busy93=true;
  check(s.prepare(World::witness,1,busy,{1,1,100.1,.1,1},true)==0&&s.occupied()&&s.cancellation_stats92().total==0,"Torn ownership sample canceled a proven pair");
  s.prepare(World::witness,1,owner,{1,1,100.1,.1,1},true);check(s.publication(1,100.1).prompt.result==Result::Pending,"Unqueued level poll answered a frame-bound QTE");
  ++owner.lease;s.prepare(World::witness,1,owner,{1,2,100.2,.1,1},true);auto interrupted=s.interruption93();check(interrupted.active&&interrupted.result==Result::Canceled&&interrupted.serial==serial,"Cancellation feedback vanished with native removal");
  auto feedback=s.interruption_publication93(1,100.2);Snapshot displayed;
  check(feedback.lease==f.world.owner().lease&&transport::presentation(feedback,100.9,displayed)&&displayed.result==Result::Canceled,"Lost owner invalidated interruption presentation/retention");
  check(!transport::presentation(feedback,101.4,displayed),"Interruption stayed visible indefinitely");
  auto total=s.cancellation_stats92().total;s.removed(World::witness,1);s.release();check(s.cancellation_stats92().total==total,"Interruption counted twice");++cases;
 }
 {SessionFixture f;f.world.setup(true,0);Session s(f.world.reader(),f.world.selection(),f.calls(),World::engine,{0,5,true},true,false,false,false,true);
  f.session=&s;auto owner=f.world.owner();s.prepare(World::witness,1,owner,{1,0,100,.1,1},true);
  auto p=s.publication(1,100);Snapshot shown;check(transport::presentation(p,100.01,shown),"Fixture prompt unavailable");
  Click click;check(transport::click(p,100.01,true,false,true,click)&&s.enqueue(click),"Fixture click refused");
  s.update(World::witness,1,owner,{1,1,100.1,.1,1},true);
  check(s.publication(1,100.1).prompt.result!=Result::Pending,"Fixture click was not judged");
  s.removed(World::witness,1);
  const auto canceled=s.interruption93();
  check(canceled.active&&canceled.serial==shown.serial&&canceled.result==Result::Canceled,
        "Native removal after the click lost interruption feedback");
  s.removed(World::witness,1);check(s.cancellation_stats92().total==1,"Duplicate removal repeated interruption");++cases;
 }
 // A held attack tap or aiming trigger may still be down at acquisition.
 // Exercise the presented-input session on both sides of the exchange.
 for(bool attack:{false,true})for(bool both:{false,true})for(bool between_ticks:{false,true}){
  SessionFixture f;f.world.setup(attack,attack?0u:5u);
  Session s(f.world.reader(),f.world.selection(),f.calls(),World::engine,{0,5,true},true,false,false,false,true);
  f.session=&s;const auto owner=f.world.owner();const ClockFrame start{1,0,100,.1,1};
  const bool left=attack||both,right=!attack||both;
  s.levels(left,right);s.prepare(World::witness,1,owner,start,true);
  const auto p=s.publication(1,100);
  check(p.prompt.active&&p.prompt.action==(attack?Action::Attack:Action::Defend),"Missing initial prompt");
  Click c;const Frame93 missing{};
  check(!frame_click93(p,missing,100,left,right,true,c),"Unpresented button press accepted");
  if(between_ticks){
   const Frame93 first{p.prompt,p.anchor.battle,p.lease,100};
   check(frame_click93(p,first,100,left,right,true,c)&&s.enqueue(c),"Held input sample missing");
   s.update(World::witness,1,owner,start,true);
   check(s.publication(1,100).prompt.result==Result::Pending,"Held initiation answered its own prompt");
   // Both levels return to zero and the correct trigger is pressed again
   // before the next callback. Only the new press needs a rendered frame.
   check(frame_click93(p,missing,100,false,false,true,c)&&!c.visible93&&!c.left&&!c.right&&s.enqueue(c),
         "Release between native updates was dropped without a drawn frame");
  }else{
   // The initiating tap was released before the first frame. The game
   // observes button levels first, then the worker delivers the judged tap.
   s.levels(false,false);s.update(World::witness,1,owner,start,true);
   s.levels(attack,!attack);s.update(World::witness,1,owner,start,true);
   check(s.publication(1,100).prompt.result==Result::Pending,"Raw trigger level answered the prompt");
  }
  // Use this prompt's actual zone center, including randomized placement.
  const double at=100.+p.prompt.ideal;
  const auto tick=uint64_t(p.prompt.ideal/.1);
  const double base_time=100.+tick*.1;
  s.poll_clock({1,tick,base_time,.1,1});
  const auto live=s.publication(1,base_time);Snapshot green;
  check(transport::presentation(live,at,green)&&in_success_zone(green),"Fixture missed the displayed green zone");
  const Frame93 drawn{green,live.anchor.battle,live.lease,at};
  check(frame_click93(live,drawn,at,attack,!attack,true,c)&&c.visible93&&s.enqueue(c),"Fresh timed tap rejected");
  const ClockFrame scored{1,tick,at,.1,1};
  s.levels(attack,!attack);s.update(World::witness,1,owner,scored,true);
  check(s.publication(1,at).prompt.result==Result::Success,"Fresh tap after held initiation failed to score");
  s.prepare(World::witness,1,owner,scored,true,false);
  check(!s.occupied()&&!s.publication(1,at).error&&f.world.rolls==1&&f.world.prepares==1&&
        f.world.committed.outcome==(attack?5u:0u),"Timed response did not resolve exactly once");
  ++cases;
 }
 std::cout<<"PASS 175: held initiation, pre-frame release, raw polls and rapid release/repress on attack and defense.\n";
 // Run the worker's actual input filter, click queue, native bridge and
 // final combat decision. Even a perfectly timed wrong answer must lose.
 for(bool attack:{false,true})for(unsigned mode=0;mode<6;++mode){
  SessionFixture f;f.world.setup(attack,attack?0u:5u);
  Session s(f.world.reader(),f.world.selection(),f.calls(),World::engine,{0,5,true},true,false,false,false,true);
  f.session=&s;auto owner=f.world.owner();
  const bool held=mode==3,stale=mode==4,wrong=mode==1||mode==2||mode==5;
  s.levels(held&&!attack,held&&attack);
  s.prepare(World::witness,1,owner,{1,0,100,.1,1},true);
  const auto p=s.publication(1,100);
  const auto tick=uint64_t(p.prompt.ideal/.1);const double base_time=100.+tick*.1,at=100.+p.prompt.ideal;
  s.poll_clock({1,tick,base_time,.1,1});
  auto live=s.publication(1,base_time);Snapshot shown;
  check(transport::presentation(live,at,shown)&&in_success_zone(shown),"Bad test frame");
  Frame93 frame{shown,live.anchor.battle,live.lease,at};Click click{};
  const bool old_l=(held||stale)&&!attack,old_r=(held||stale)&&attack;
  if(stale){
   auto expired=frame;expired.submitted=at-.060;
   check(!PromptInput184(old_l,old_r,true,false,false,true).sample(live,expired,at,click),"Stale poll scored");
  }
  if(mode==5){
   // Releasing after focus returns must rearm, with no score on return.
   check(PromptInput184(true,true,true,false,false,false).sample(live,frame,at,click)&&
         !click.eligible.any()&&s.enqueue(click),"Focus return counted a press");
   check(PromptInput184(false,false,true,true,true,true).sample(live,{},at,click)&&s.enqueue(click),"Lost release");
  }
  const bool l=old_l||mode==2||(attack!=wrong),r=old_r||mode==2||(attack==wrong);
  PromptInput184 poll(l,r,true,old_l,old_r,true);
  check(poll.sample(live,frame,at,click)&&click.visible93&&s.enqueue(click),"Worker discarded a QTE answer");
  if(wrong){
   // Mashing the correct answer immediately afterwards cannot rescue a miss.
   check(PromptInput184(false,false,true,l,r,true).sample(live,{},at,click)&&s.enqueue(click),"Missing release");
   check(PromptInput184(attack,!attack,true,false,false,true).sample(live,frame,at,click)&&s.enqueue(click),"Missing retry");
  }
  const ClockFrame scored{1,tick,at,.1,1};
  s.levels(l,r);s.update(World::witness,1,owner,scored,true);
  check(s.publication(1,at).prompt.result==(wrong?Result::WrongButton:Result::Success),"Wrong first-answer grade");
  s.prepare(World::witness,1,owner,scored,true,false);
  check(!s.occupied()&&f.world.rolls==1&&f.world.prepares==1&&
        f.world.committed.outcome==((attack!=wrong)?5u:0u),"Wrong answer failed to resolve exactly once");
  ++cases;
 }
 check(Presses184{true,true}.answer(Action::Charge)==Button::Right,"A charge accepted a chord");
 std::cout<<"PASS 184: first press decides both roles, including wrong, simultaneous, stale, held and refocused buttons.\n";
 PreciseWait93 wait;LARGE_INTEGER hz,start,end;QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&start);double values[200]{};
 for(unsigned i=0;i<200;++i){LARGE_INTEGER before,after;QueryPerformanceCounter(&before);wait.seconds(.001);QueryPerformanceCounter(&after);values[i]=double(after.QuadPart-before.QuadPart)/hz.QuadPart*1000.;}
 QueryPerformanceCounter(&end);std::sort(values,values+200);
 std::cout<<"PASS: "<<cases<<" presented-frame/refresh/expiry/identity/interruption cases across30/60/75/120/144/165/240/360Hz; authoritative deadlines, no fallback level-click, torn-owner hold and immutable native removal.\n";
 std::cout<<"TIMER93: high_resolution="<<wait.precise()<<" median_ms="<<values[100]<<" p95_ms="<<values[190]<<" max_ms="<<values[199]<<" (scheduler measurements, not hardware input-to-photon latency).\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
