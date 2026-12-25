// Production dispatch/target/selector boundaries. Native witness preparation
// and clip playback below are explicit providers; no live kill/renderer claim.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Fixture focus is an explicit provider; no real foreground window is changed.
static DWORD WINAPI focus_owner140(HWND,LPDWORD pid){if(pid)*pid=GetCurrentProcessId();return GetCurrentThreadId();}
static bool primary175;
static SHORT WINAPI key175(int key){return key==VK_LBUTTON&&primary175?SHORT(-32768):0;}
#define GetAsyncKeyState key175
#define GetWindowThreadProcessId focus_owner140
#include "playable_runtime.cpp"
#undef GetWindowThreadProcessId
#undef GetAsyncKeyState
static unsigned prepares140,updates140,selects140,targets140;static uint32_t p140,e140,w140;static bool fail140;
static NativeVerdict verdict140;
static NativeVerdict* __fastcall selector140(void*,void*,NativeVerdict* out,void*const*,void*const*,uint32_t,uint32_t){++selects140;*out=verdict140;return out;}
static uint32_t __fastcall target140(void*,void*,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t){++targets140;return 0x99;}
template<class T>static void put140(uint32_t p,T v){memcpy(reinterpret_cast<void*>(p),&v,sizeof v);}
static uint32_t __fastcall prepare140(void* self,void*){
 ++prepares140;void* actors[]={reinterpret_cast<void*>(p140),reinterpret_cast<void*>(e140)};NativeVerdict v;
 require(select_hook(nullptr,nullptr,&v,actors,actors+2,0,0)==&v&&!memcmp(&v,&verdict140,sizeof v),"Native charge verdict was modified or reoriented");
 require(target_hook(self,nullptr,p140,0,0,0,0,0,0,0,0,0,0,0,0)==0x99,"Stock charge target setter was blocked");
 put140(w140+0xc,uint8_t(1));put140(w140+0x38,2u);put140(w140+0x30,p140);put140(w140+0x34,e140);
 put140(p140+0x688,w140);put140(e140+0x688,w140);put140(p140+0x1d0,13u);put140(p140+0x119,uint8_t(0));
 return fail140?1u:0u;
}
static uint32_t __fastcall update140(void*,void*){++updates140;return fail140?1u:0u;}
// Use the actual playable callbacks with a simulated native prepare. The
// fixture supplies the documented selector call site and two live actors.
static uint32_t context172,lease172;
static unsigned presses172,rolls172,prepares172;
static uint32_t target_words174[6],substitute174;
static unsigned peeks174,consumes174;
static uint32_t __cdecl target174(uint32_t lease,uint32_t actor,uint32_t unit,uint32_t token,uint32_t* words){
    require(lease==lease172&&actor==11&&unit==7,"Melee input lost the camera identity");
    require(words!=nullptr,"Missing physical target words");
    const uint32_t pending=0x84000000u+lease;
    if(!token){
        ++peeks174;
        if(!presses172)return 0;
        memcpy(words,target_words174,sizeof target_words174);return pending;
    }
    ++consumes174;
    require(presses172&&token==pending&&!memcmp(words,target_words174,sizeof target_words174),
        "Melee input consumed a different tap or physical target");
    --presses172;return pending;
}
static bool sort172(void*,uint32_t begin,uint32_t end,uint32_t count,const float*){
    return begin==w140+0x10&&end==w140+0x18&&count==2;
}
static bool select172(void*,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,NativeVerdict& out){
    ++rolls172;out=verdict140;return true;
}
static bool unrouted172(void*,uint32_t,bool& routed){routed=false;return true;}
// These providers supply the original game's registration, release and
// playback operations. The production QTE still owns the result and replay.
static unsigned rebuilt175,released175,aux175;
static uint32_t __fastcall play172(void* self,void*){
    ++prepares172;NativeVerdict v{};
    if(waiting_for_alignment(w140)){
        put140(w140+0xd0,uint8_t(0));put140(w140+0xc,uint8_t(1));
        put140(p140+0x688,w140);put140(e140+0x688,w140);
        return 0;
    }
    require(selected_replay172(0x3e5f7c,context172,w140+0x10,w140+0x18,0,0,v)&&
        v.attacker_address==p140&&v.defender_address==e140,"Manual exchange changed roles or rerolled");
    if(retargeting){
        ++rebuilt175;
        require((v.outcome==0||v.outcome==5)&&released175==2&&aux175==1,"Unverified answer replay");
    }else require(!v.outcome,"Native outcome escaped before the attack prompt");
    require(target_hook(self,nullptr,p140,0,0,0,0,0,0,0,0,0,0,0,0)==0x99,"Manual target was blocked");
    put140(w140+0x38,2u);put140(w140+0x30,p140);put140(w140+0x34,e140);
    put140(w140+0x98,0x2000u);put140(w140+0x80,v);
    // Exercise delayed registration independently of the neutral verdict.
    if(!retargeting&&(verdict140.outcome==1||verdict140.outcome==3)){
        // Both absent and already-owned player links occur during alignment.
        if(verdict140.outcome==1)put140(p140+0x688,w140);
        put140(w140+0xd0,uint8_t(1));return 0;
    }
    put140(w140+0xc,uint8_t(1));put140(p140+0x688,w140);put140(e140+0x688,w140);
    if(substitute174){put140(w140+0x34,substitute174);put140(substitute174+0x688,w140);}
    return 0;
}
static void __fastcall release175(void* self,void*,void* actor){
    const auto body=uint32_t(actor);
    require(uint32_t(self)==w140&&(body==p140||body==e140)&&
        retarget::at<uint32_t>(body,0x688)==w140,"Replay released an unrelated participant");
    put140(body+0x688,0u);++released175;
}
static void __fastcall auxiliary175(void* self,void*){
    require(uint32_t(self)==w140,"Replay released a different encounter");++aux175;
}
static void __fastcall remove175(void*,void*,void* witness){
    require(uint32_t(witness)==w140,"Removed a different encounter");
}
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
 wchar_t mapping_name146[96];charge146::name(mapping_name146,GetCurrentProcessId());
 HANDLE publisher146=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(charge146::Shared),mapping_name146);
 require(publisher146,"Charge observation fixture mapping");
 auto publication146=static_cast<charge146::Shared*>(MapViewOfFile(publisher146,FILE_MAP_ALL_ACCESS,0,0,sizeof(charge146::Shared)));
 require(publication146,"Charge observation fixture view");new(publication146)charge146::Shared;
 w140=ptr(w);e140=ptr(enemy);unsigned cases=0;
 for(bool mounted:{false,true})for(uint32_t result:{0u,5u,2u})for(bool counter:{false,true})for(unsigned evidence146:{0u,1u,2u}){
  stock_charge_clear140();std::fill(w.begin(),w.end(),uint8_t(0));lease.heartbeat=GetTickCount64();lease.lease_generation++;
  put140(ptr(human)+0x210,mounted?ptr(horse):0u);p140=mounted?ptr(horse):ptr(human);player_address=LONG(p140);
  put140(p140+0x688,0u);put140(e140+0x688,0u);put140(w140,engine+0x15e1000);put140(w140+4,ptr(env));put140(w140+0x24,2u);put140(w140+0x10,p140);put140(w140+0x14,e140);
  put140(p140+0x1d0,16u);put140(p140+0x119,uint8_t(2));put140(p140+0x2e8,uint8_t(1));put140(p140+0x250,engine+0x15e0a5c);put140(p140+0x254,p140);put140(p140+0x258,uint8_t(counter)); // queued native contact may already have completed the charge task
  charge146::publish(publication146,{});
  // Contact can precede the visual charge pose, or replace the charge task
  // after the adapter has yielded the soldier to the native squad planner.
  if(evidence146) {put140(p140+0x1d0,0u);put140(p140+0x119,uint8_t(0));}
  if(evidence146==2){put140(p140+0x250,engine+0x15e0a20);charge146::publish(publication146,{GetCurrentProcessId(),lease.lease_generation,lease.actor_id,lease.unit_id,mounted?12u:11u,unsigned(mounted),1,GetTickCount64()});}
  verdict140={result,counter?e140:p140,counter?p140:e140};auto generation=lifetimes.get(w140,true);auto before=prepares140;
  auto got140=dispatch(w140,generation,false);
  if(got140||prepares140!=before+1||selects140!=prepares140||targets140!=prepares140)std::cerr<<"debug mounted="<<mounted<<" result="<<result<<" got="<<got140<<" prepares="<<prepares140<<" selects="<<selects140<<" targets="<<targets140<<" owned="<<scoped(w140)<<" actor="<<fps_actor()<<" task="<<stock_charge_task140(reader(),p140)<<" record="<<stock_charge140.address<<" current="<<stock_charge_current140(w140,generation)<<" session="<<session->occupied()<<"\n";
  require(got140==0&&prepares140==before+1&&selects140==prepares140&&targets140==prepares140,"Charge was not forwarded exactly once");
  require(!session->occupied()&&!pending_address&&!delivery_address&&stock_charge140.address==w140,"Charge acquired QTE state or lost native lifetime");
  require(commitment.phase==melee60::Aligning&&commitment.player_kind==unsigned(mounted),"Stock native pair did not publish existing alignment handoff");
  const auto serial=commitment.serial;auto updates=updates140;
  for(unsigned i=0;i<1000;++i){lease.heartbeat=GetTickCount64();require(dispatch(w140,generation,true)==0,"Native charge update blocked after charge pose cleared");}
  require(updates140==updates+1000&&prepares140==before+1&&commitment.serial==serial,"Charge update rerolled/restarted native selection");
  put140(w140+0xd1,uint8_t(1));stock_charge_heartbeat140();require(commitment.phase==melee60::NativeCombat,"Stock playback failed to release native root motion");
  stock_charge_removed140(w140,generation+1);require(stock_charge140.address==w140,"Stale removal cleared current charge");
  stock_charge_removed140(w140,generation);require(!stock_charge140.address&&commitment.phase==melee60::Off,"Native removal did not clear charge handoff");
  charge146::publish(publication146,{});
  // Speed/pose flags without the actual live charge task cannot grant bypass.
  put140(p140+0x250,engine+0x15e0a20);put140(p140+0x1d0,16u);put140(p140+0x119,uint8_t(2));require(!stock_charge_task140(reader(),p140),"Pose alone bypassed QTE");
  NativeActor identity;require(combat_identity(reader(),p140,engine,identity),"Actor proof");
  if(mounted){put140(p140+0x248,16u);put140(p140+0x250,engine+0x15e0cec);put140(p140+0x258,uint8_t(0));require(stock_charge_jump140(reader(),identity),"Native horse jump not recognized");put140(p140+0x258,uint8_t(1));require(!stock_charge_jump140(reader(),identity),"Completed jump retained charge bypass");}
  ++cases;
 }
 // A numeric handoff is usable only beside separately proved current actors.
 NativeActor observed146;require(combat_identity(reader(),p140,engine,observed146),"Observed charge actor");
 charge146::Value valid146{GetCurrentProcessId(),lease.lease_generation,lease.actor_id,lease.unit_id,observed146.serial,unsigned(observed146.kind),1,GetTickCount64()};
 charge146::publish(publication146,valid146);require(stock_charge_owner146(observed146,lease.lease_generation),"Fresh native handoff rejected");
 for(unsigned field146=0;field146<10;++field146){auto bad=valid146;
  switch(field146){case 0:++bad.pid;break;case 1:++bad.lease;break;case 2:++bad.human;break;case 3:++bad.unit;break;case 4:++bad.physical;break;case 5:bad.kind^=1;break;case 6:bad.active=0;break;case 7:bad.tick-=501;break;case 8:bad.tick+=10000;break;case 9:bad.lease=0;break;}
  charge146::publish(publication146,bad);require(!stock_charge_owner146(observed146,lease.lease_generation),"Stale/foreign charge handoff bypassed QTE");
 }
 charge146::publish(publication146,valid146);InterlockedIncrement(&publication146->sequence);charge146::Value torn146;
 require(!charge146::read(publication146,torn146),"Torn charge handoff accepted");InterlockedIncrement(&publication146->sequence);
 charge146::publish(publication146,{});
 // Lifetime/lease/serial proof is repeated; stale pointers never grant replay.
 stock_charge140={w140,engine+0x15e1000,ptr(env),lifetimes.get(w140),lease.lease_generation,99,{p140,12,ptr(pu),7,0,1.f,Horse},false};
 lease.lease_generation++;require(!stock_charge_current140(w140,stock_charge140.generation),"Reused possession lease retained bypass");stock_charge_clear140();
 // A removal racing the coordinator must not recreate a missing registry
 // entry merely to discover that its generation no longer matches.
 auto removed_generation140=lifetimes.get(w140);
 stock_charge140={w140,engine+0x15e1000,ptr(env),removed_generation140,lease.lease_generation,99,{p140,12,ptr(pu),7,0,1.f,Horse},false};
 require(stock_charge_current140(w140,removed_generation140),"Current native lifetime fixture");
 lifetimes.removed(w140,removed_generation140);auto removed_live140=lifetimes.metrics94().live;
 for(unsigned i=0;i<1000;++i)require(!stock_charge_current140(w140,removed_generation140),"Removed lifetime retained charge bypass");
 require(lifetimes.metrics94().live==removed_live140,"Removed charge recreated a ghost lifetime record");stock_charge_clear140();
 candidate_witness=w140;candidate_generation=removed_generation140;
 for(unsigned n152=0;n152<1000;++n152)require(!selected_generation172(w140),"Removed encounter gained automatic routing authority");
 require(lifetimes.metrics94().live==removed_live140,"Routing lookup created a ghost native lifetime");candidate_witness=0;candidate_generation=0;

 require(!stock_charge_target_scope140(w140)&&!stock_charge_scope140,"Native target scope leaked");
 delete session;
 context172=ptr(context);
 possession_target174=target174;native_prepare=reinterpret_cast<NativeWitnessCall>(&play172);
 session=new Session(reader(),{nullptr,sort172,select172},
    {nullptr,prepare_port,update_port,unrouted172,nullptr,retarget_port,nullptr,retain_selected_pair,
     stock_prepare172,reserve_pair,attack_target174},engine,{0,5,true},true,true,true,true,true);
 fail140=false;charge146::publish(publication146,{});
 // Supply an ordinary unpaused battle clock, army membership and empty
 // morale-reason lists so the real unit-context and admission checks run.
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
 unsigned tick=0;
 std::vector<uint8_t> opponent_horse(0x700),opponent_links(4),bystander=enemy;
 put140(ptr(bystander)+0x1c8,42u);put140(ptr(bystander)+0x688,0u);
 put140(ptr(opponent_horse),engine+0x15e8524);put140(ptr(opponent_horse)+0xf0,uint8_t(1));
 put140(ptr(opponent_horse)+0x1c8,0u); // Serial zero is a valid actor.
 put140(ptr(opponent_horse)+0x214,ptr(eu));put140(ptr(opponent_horse)+0x28,ptr(env));
 put140(ptr(opponent_horse)+0x44,1u);put140(ptr(opponent_horse)+0x4c,1.f);
 put140(ptr(opponent_horse)+0x6cc,1u);put140(ptr(opponent_horse)+0x6d0,ptr(opponent_links));
 unsigned combinations174=0,orders175=0,answers175=0,rider_changes175=0,natural180=0;
 for(bool mounted:{false,true})for(bool opposing_mount:{false,true})for(unsigned outcome=0;outcome<=5;++outcome)
 for(bool press:{false,true})for(bool swap:{false,true}){
    if(swap&&(outcome<2||outcome>4))continue;
    ++combinations174;
    for(bool enemy_first:{false,true}){
        ++orders175;
        stock_charge_clear140();std::fill(w.begin(),w.end(),uint8_t(0));
        lease.heartbeat=GetTickCount64();lease172=++lease.lease_generation;
        put140(ptr(human)+0x210,mounted?ptr(horse):0u);
        put140(ptr(enemy)+0x210,opposing_mount?ptr(opponent_horse):0u);
        put140(ptr(opponent_links),ptr(enemy));
        put140(ptr(bystander)+0x210,0u);put140(ptr(bystander)+0x688,0u);
        e140=opposing_mount?ptr(opponent_horse):ptr(enemy);
        put140(ptr(enemy)+0x688,0u);
        p140=mounted?ptr(horse):ptr(human);player_address=LONG(p140);
        put140(p140+0x688,0u);put140(e140+0x688,0u);put140(p140+0x2e8,uint8_t(0));
        put140(p140+0x250,0u);put140(p140+0x1d0,0u);put140(p140+0x119,uint8_t(0));
        put140(w140,engine+0x15e1000);put140(w140+4,ptr(env));put140(w140+0x24,2u);
        const auto player_slot=w140+(enemy_first?0x14:0x10),enemy_slot=w140+(enemy_first?0x10:0x14);
        put140(player_slot,p140);put140(enemy_slot,e140);
        auto generation=lifetimes.get(w140,true);
        verdict140={outcome,p140,e140};presses172=press?1:0;rolls172=prepares172=0;
        peeks174=consumes174=rebuilt175=released175=aux175=0;
        const uint32_t exact[6]={e140,opposing_mount?0u:13u,ptr(eu),8u,1u,unsigned(opposing_mount)};
        memcpy(target_words174,exact,sizeof exact);
        auto attempt=[&](bool updating=false,unsigned ticks=1){
            lease.heartbeat=GetTickCount64();tick+=ticks;put140(ptr(common)+0x50,tick);
            return updating?update_hook(w.data(),nullptr):prepare_hook(w.data(),nullptr);
        };
        auto snapshot=[&](){return session->publication(GetCurrentProcessId(),wall());};
        auto finish=[&](){
            remove_hook(nullptr,nullptr,w.data());
            require(!stock_charge140.address&&!session->occupied()&&!pending_address&&!delivery_address&&
                !admission.matches(w140,generation)&&!approved(w140,generation)&&commitment.phase==melee60::Off&&
                !lifetimes.matches140(w140,generation)&&!state->faults,"Melee stayed locked after removal");
        };
        auto recycle=[&](){
            if(opposing_mount&&enemy_first){
                // Replace only the rider with a valid soldier of the same unit.
                put140(ptr(enemy)+0x210,0u);put140(ptr(bystander)+0x210,e140);
                put140(ptr(opponent_links),ptr(bystander));++rider_changes175;
                NativeActor body,rider;
                require(combat_identity(reader(),e140,engine,body)&&horse_rider(reader(),engine,body,rider)&&
                    rider.address==ptr(bystander),"Invalid substitute rider fixture");
            }else put140(e140+0x1c8,99u);
        };
        primary175=press;
        if(press){
            // A different witness from the same formation must not spend a tap.
            put140(enemy_slot,ptr(bystander));verdict140.defender_address=ptr(bystander);
            require(attempt()==1&&rolls172==1&&presses172==1&&!consumes174&&!prepares172&&
                !session->occupied()&&!stock_charge140.address,"Bystander stole a targeted press");
            put140(enemy_slot,e140);verdict140.defender_address=e140;rolls172=0;
        }
        substitute174=swap&&outcome==2?ptr(bystander):0;
        auto result=attempt();
        require(peeks174==1+unsigned(press)&&consumes174==unsigned(press),"Incorrect target input transaction count");
        require(rolls172==1&&!presses172&&!snapshot().error&&!stock_charge140.address,
            "Attack rerolled or took the stock charge path");
        if(substitute174){
            require(result==1&&prepares172==1&&!session->occupied()&&commitment.phase==melee60::Off,
                "Native registration substituted an opponent");
        }else{
            require(!result&&prepares172==1&&session->occupied(),"Native preparation missing or repeated");
            if(outcome==1||outcome==3){
                require(waiting_for_alignment(w140)&&!snapshot().prompt.active,"Waiting pair exposed a prompt");
                if(outcome==3){
                    NativeActor check{};
                    auto owner_ok=[&](uint64_t current){
                        return aligning_owner175(ptr(env),w140,current,delivery_clock.battle,lease172,p140,check);
                    };
                    require(!owner_ok(generation),"Uncoordinated alignment claimed ownership");
                    owns_coordinator=true;
                    require(owner_ok(generation)&&!owner_ok(generation+1),"Alignment accepted stale generation");
                    InterlockedExchange64(&delivery_generation212,LONG64(generation+1));
                    require(!owner_ok(generation),"Alignment accepted stale reservation");
                    InterlockedExchange64(&delivery_generation212,LONG64(generation));
                    for(const auto body:{p140,e140}){
                        put140(body+0x688,w140+0x100);
                        require(!owner_ok(generation),"Alignment accepted a competing backlink");
                        put140(body+0x688,0u);
                    }
                    require(owner_ok(generation),"Valid alignment failed after rejected probes");
                    owns_coordinator=false;
                }
                if(swap&&outcome==3){
                    recycle();
                    require(attempt(true)==1&&!snapshot().prompt.active&&prepares172==1&&!rebuilt175&&!approved(w140,generation),
                        "Reused opponent received stale preparation");
                    put140(e140+0x1c8,exact[1]);finish();continue;
                }
                const unsigned before=updates140;
                require(!attempt(true)&&prepares172==2&&rolls172==1&&updates140==before,
                    "Deferred pair stalled or rerolled");
            }
            const auto prompt=snapshot().prompt;
            require(prompt.active&&prompt.action==Action::Attack&&prompt.result==Result::Pending&&
                commitment.phase==melee60::Facing&&commitment.serial==prompt.serial&&
                commitment.player_kind==unsigned(mounted)&&commitment.opponent_kind==unsigned(opposing_mount)&&
                commitment.opponent==exact[1]&&retarget::at<uint32_t>(w140,0x80)==0,
                "Missing neutral preparation or exact attack prompt");
            const auto before=updates140,prepared=prepares172;
            if(swap&&outcome==4&&enemy_first){
                recycle();
                require(attempt()==1&&!session->occupied()&&updates140==before&&!rebuilt175,
                    "Prompt survived target or rider replacement");
                put140(e140+0x1c8,exact[1]);finish();continue;
            }
            // An ordinary encounter needs no opening tap. If a selecting
            // press is held, only a new press on a visible frame can answer.
            require(!attempt(true)&&updates140==before&&snapshot().prompt.result==Result::Pending,
                "Selection press answered its own prompt");
            auto click=[&](bool down){
                primary175=down;
                const auto shown=snapshot();
                const double now=shown.published_wall;
                Frame93 image{};if(down)image={shown.prompt,shown.anchor.battle,shown.lease,now};
                Click edge;
                require(frame_click93(shown,image,now,down,false,true,edge)&&edge.visible93==down&&queued.push(edge),
                    "Displayed input did not reach the QTE");
                if(down)InterlockedExchange64(&presented_serial,LONG64(shown.prompt.serial));
            };
            if(press)click(false);
            const bool hit=(outcome%2)==0;
            const float desired=hit?prompt.ideal:prompt.duration*(prompt.placement<.5f?.95f:.05f);
            const auto ticks=unsigned(std::lround(desired/step175));
            require(ticks>1&&!attempt(false,ticks-1)&&in_success_zone(snapshot().prompt)==hit&&
                prepared==prepares172&&updates140==before,"Pending attack advanced or missed its sampled zone");
            click(true);
            require(!attempt()&&last_serial==prompt.serial&&last_action==LONG(Action::Attack)&&
                (last_result==LONG(Result::Success))==hit&&last_outcome==LONG(hit?5u:0u)&&
                rebuilt175==1&&prepares172==prepared+1&&rolls172==1&&consumes174==unsigned(press)&&
                !session->occupied()&&approved(w140,generation)&&commitment.phase==melee60::Aligning,
                "Attack answer failed to choose and authorize exactly one variant");
            ++answers175;if(!press)++natural180;primary175=false;
            put140(w140+0xd1,uint8_t(1));
            require(!attempt(true)&&updates140==before+1&&rolls172==1&&
                commitment.phase==melee60::NativeCombat,"Attack playback changed or rerolled");
            if(swap&&outcome==4){
                recycle();
                require(attempt(true)==1&&updates140==before+1,"Active exchange followed a recycled opponent");
                put140(e140+0x1c8,exact[1]);
            }
        }
        finish();
    }
 }
 require(combinations174==72&&orders175==144&&answers175==104&&natural180==52&&rider_changes175==8,"Incomplete attack matrix");
 std::cout<<"PASS 174: "<<combinations174<<" infantry and mounted target combinations in both orders, neutral registration, attack prompt, 52 natural and 52 targeted answers, rider and identity protection, playback and removal.\n";
 if(charge_read146)UnmapViewOfFile(charge_read146);if(charge_read_map146)CloseHandle(charge_read_map146);charge_read146=nullptr;charge_read_map146=nullptr;
 UnmapViewOfFile(publication146);CloseHandle(publisher146);
 delete session;session=nullptr;VirtualFree(memory,0,MEM_RELEASE);
 std::cout<<"PASS: "<<cases<<" production infantry/horse stock-charge dispatch variants, untouched success/failed/countercharge verdicts,36000 original-port updates after pose exit; early contact before pose and fresh native handoff after task replacement; stale/foreign/torn handoff rejection, native target forwarding, alignment/root-motion handoff and exact removal. Native selection/preparation/clip outputs are explicit providers; live animations remain unproved.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';if(memory)VirtualFree(memory,0,MEM_RELEASE);return 1;}}
