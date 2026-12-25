// Full adapter ownership proof, original native record/aggregate/predicate.
// Existing native fixture substitutes environment providers, not identity rules.
#define main retained_commands128
#include "verify_native_commands100.cpp"
#undef main
int main(){SetUnhandledExceptionFilter(&fault100);try{
 NativeFixture100 f;using P=NativeFixture100;auto actor=P::ptr(f.actor),peer=P::ptr(f.peer);unsigned char projectile[0x90]{};
 field<unsigned>(reinterpret_cast<uintptr_t>(projectile),0)=3;field<unsigned>(reinterpret_cast<uintptr_t>(projectile),0x60)=150;field<float>(reinterpret_cast<uintptr_t>(projectile),0x6c)=50;
 field<unsigned>(unit,0xf7c)=1;field<uintptr_t>(unit,0xf1c)=reinterpret_cast<uintptr_t>(projectile);state->heartbeat=GetTickCount64();
 require(weapon_owned(actor)&&ranged_position_owned128(actor),"Full production owned ranged proof");
 unsigned char roster[0x40]{},aggregate[0x170]{};uintptr_t actors[]={actor,peer};auto rp=reinterpret_cast<uintptr_t>(roster),ap=reinterpret_cast<uintptr_t>(aggregate);
 field<uintptr_t>(ap,4)=rp;field<unsigned>(rp,0x18)=2;field<uintptr_t>(rp,0x1c)=reinterpret_cast<uintptr_t>(actors);field<unsigned char>(actor,0x11f)=0;field<unsigned char>(peer,0x11f)=1;
 auto blocked=reinterpret_cast<bool(__thiscall*)(void*)>(base+0x1aef50);auto direct=reinterpret_cast<RangedSettled128>(base+0x3cfa60);
 // Ghidra Reload196. All three group decisions go through the live
 // actor vtable, bypassing the AI task predicates. The first has inverse
 // polarity. Exercise both roster orders and the actual state transitions.
 unsigned char group196[0x520]{},policy196[0x180]{},selector196[0x20]{},peer_task196[0x98]{};
 const auto group=uintptr_t(group196),policy=uintptr_t(policy196);
 field<uintptr_t>(group,0x510)=unit;field<unsigned>(group,0x18)=2;
 field<uintptr_t>(group,0x1c)=uintptr_t(actors);field<uintptr_t>(policy,4)=group;
 field<unsigned>(policy,0x34)=1;field<unsigned>(actor,0x218)=0;field<unsigned>(peer,0x218)=1;
 unsigned ranks[4]{};field<uintptr_t>(policy,0x48)=field<uintptr_t>(policy,0x58)=uintptr_t(ranks);
 field<uintptr_t>(uintptr_t(selector196),0x10)=unit;field<uintptr_t>(uintptr_t(peer_task196),4)=peer;
 using Group196=bool(__thiscall*)(void*);
 const auto personal=reinterpret_cast<Group196>(base+0x315c10);
 const auto native_fire=reinterpret_cast<Group196>(base+0x15c300);
 auto& my_timer=field<float>(actor,0x390);auto& their_timer=field<float>(peer,0x390);
 auto& fire=field<unsigned char>(unit,0xeb0);
 auto waits=[&](){
     unsigned mask=0;
     if(reinterpret_cast<Group196>(base+0x1a6810)(policy196))mask|=1;
     if(!reinterpret_cast<Group196>(base+0x173620)(policy196))mask|=2;
     if(!reinterpret_cast<Group196>(base+0x178840)(policy196))mask|=4;
     return mask;
 };
 my_timer=2.36f;their_timer=0;fire=1;
 require(native_fire(selector196)&&!personal((void*)actor)&&personal((void*)peer)&&waits()==7,"Missing three original native reload waits");
 require(blocked(aggregate)&&!direct(actor),"Native pre-correction wait");require(MH_Initialize()==MH_OK,"MinHook init");create_ranged_position128();require(MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Enable position hooks");
 unit_position_owner147=&formation_owned129;
 unsigned releases=0;
 for(unsigned order=0;order<2;++order){
   std::swap(actors[0],actors[1]);
   for(bool bow:{false,true}){
     field<unsigned>(uintptr_t(projectile),0)=bow?3:60;
     field<unsigned>(uintptr_t(projectile),0x60)=bow?150:100;
     field<float>(uintptr_t(projectile),0x6c)=bow?50.f:200.f;
     for(unsigned i=0;i<40;++i){
       state->heartbeat=GetTickCount64();
       my_timer=2.36f;their_timer=0;
       require(weapon_owned(actor)&&native_fire(selector196),"Test shooter or fire order invalid");
       auto mask=waits();
       if(mask)std::cerr<<"Owned reload blocked native squad, mask="<<mask<<" timer="<<my_timer<<" peer="<<their_timer<<"\n";
       require(!mask&&!personal((void*)actor)&&my_timer==2.36f,"Player blocked squad or personal timer bypassed");
       // Native Fire at Will, three actual wait checks and production peer
       // gates. Only the final animation marker provider is simulated here.
       auto before=native_releases100;
       peer_task196[0x6c]=peer_task196[0x6d]=peer_task196[0x6e]=0;
       require(weapon_draw_gate(peer_task196,nullptr),"At Will peer draw refused");
       release_stage100=1;weapon_release_hook(peer_task196,nullptr);
       require(native_releases100==before+1&&peer_task196[0x6c]&&!state->shots_spawned,"AI release lost or player fired");
       ++releases;
       their_timer=.4f;require(waits()==7,"AI reload ignored");
       their_timer=0;fire=0;require(!native_fire(selector196),"Hold Fire lost");fire=1;
       command_fire_mode100=LONG(command100::FireMode::OnCommand);
       require(!weapon_draw_gate(peer_task196,nullptr),"On Command released before shot");
       command_fire_mode100=LONG(command100::FireMode::AtWill);
     }
   }
 }
 std::cout<<"PASS 196: "<<releases<<" peer release callbacks, personal timer preserved, AI reload and order guards retained\n";
 require(!blocked(aggregate)&&!direct(actor),"Full lease exception missing or leaked into other callers");
 unsigned char task[0x90]{};field<uintptr_t>(reinterpret_cast<uintptr_t>(task),4)=actor;
 require(ranged_position128(task,nullptr),"Proved personal task wait still blocks");
 // Individual guard failures must return to exact native behavior immediately.
 unsigned cases=0;for(unsigned failure=0;failure<10;++failure){
  auto serial=field<unsigned>(actor,0x1c8),unit_id=field<unsigned>(unit,4);auto holder_actor=field<uintptr_t>(P::ptr(f.holder),8),cam_actor=field<uintptr_t>(P::ptr(f.camera),0x188),config=field<uintptr_t>(actor,0x20c);
  state->heartbeat=GetTickCount64();state->stop=state->release=0;state->mode=POSSESSED;
  switch(failure){case 0:++field<unsigned>(actor,0x1c8);break;case 1:++field<unsigned>(unit,4);break;case 2:field<uintptr_t>(P::ptr(f.holder),8)=peer;break;case 3:field<uintptr_t>(P::ptr(f.camera),0x188)=peer;break;case 4:state->stop=1;break;case 5:state->release=1;break;case 6:state->mode=IDLE;break;case 7:state->heartbeat-=501;break;case 8:field<uintptr_t>(actor,0x20c)=0;break;case 9:enabled=0;break;}
  require(waits()==7&&blocked(aggregate)&&!ranged_position128(task,nullptr),"Invalid full production ownership admitted readiness exception");
  field<unsigned>(actor,0x1c8)=serial;field<unsigned>(unit,4)=unit_id;field<uintptr_t>(P::ptr(f.holder),8)=holder_actor;field<uintptr_t>(P::ptr(f.camera),0x188)=cam_actor;field<uintptr_t>(actor,0x20c)=config;
  enabled=1;state->stop=state->release=0;state->mode=POSSESSED;state->heartbeat=GetTickCount64();++cases;
  require(!blocked(aggregate)&&ranged_position128(task,nullptr),"Restored proved lease did not recover");
 }
 // In mounted mode, peers must not enter the full rider proof at all. Make
 // that proof invalid and verify its failure observer is untouched by peers.
 auto saved_root=field<uintptr_t>(base,0x1bc8180);auto saved_mount=possession_lease.identity.mount;
 possession_lease.identity.mount=peer;field<uintptr_t>(base,0x1bc8180)=0;follow_failure93=0x128;
 for(unsigned i=0;i<100000;++i)require(!ranged_position_owned128(peer)&&follow_failure93==0x128,"Unrelated mounted subject entered full possession proof");
 possession_lease.identity.mount=saved_mount;field<uintptr_t>(base,0x1bc8180)=saved_root;
 // A mounted squad may contain the horse, which queries its rider.
 unsigned char horse[0x710]{};auto mount=uintptr_t(horse);auto rider=actor;field<uintptr_t>(unit,0x2c)=P::ptr(f.config);
 field<uintptr_t>(mount,0)=base+0x15e8524;field<unsigned>(mount,0x1c8)=722;
 field<uintptr_t>(mount,0x28)=environment;field<uintptr_t>(mount,0x214)=unit;
 field<uintptr_t>(mount,0x20c)=field<uintptr_t>(unit,0xf9c);
 field<unsigned char>(mount,0xf0)=field<unsigned char>(mount,0xa1)=1;
 field<unsigned>(mount,0x6cc)=1;field<uintptr_t>(mount,0x6d0)=uintptr_t(&rider);
 field<uintptr_t>(P::ptr(f.peer_holder),8)=mount;field<uintptr_t>(actor,0x210)=mount;
 field<unsigned>(actor,0x1f0)=29;actors[0]=mount;state->heartbeat=GetTickCount64();
 possession_lease.release();
 require(followed(actor,true)&&possession_lease.identity.mount==mount,"Horse lease failed");
 state->lease_generation=possession_lease.generation;
 require(!waits()&&my_timer==2.36f&&!personal((void*)actor)&&
     !reinterpret_cast<Group196>(base+0x472e60)(horse),"Horse or personal timer leaked");
 their_timer=1.f;require(waits()==7,"Horse bypassed peer reload");their_timer=0;
 state->release=1;require(waits()==7,"Released horse bypassed squad");state->release=0;
 field<uintptr_t>(P::ptr(f.peer_holder),8)=peer;field<uintptr_t>(actor,0x210)=0;
 field<unsigned>(actor,0x1f0)=0;actors[0]=actor;possession_lease.release();
 require(followed(actor,true),"Foot lease failed");state->lease_generation=possession_lease.generation;
 std::cout<<"PASS mounted member, rider timer, peer and release guards\n";
 field<unsigned char>(peer,0x11f)=0;require(blocked(aggregate),"Unsettled AI peer ignored with full ownership");
 require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK&&waits()==7&&blocked(aggregate),"Native aggregate restoration");MH_Uninitialize();
 std::cout<<"PASS: full adapter possession proof and native record/aggregate; "<<cases<<" serial, unit, holder, camera, release, heartbeat, config and enable failures; peer preserved.\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
