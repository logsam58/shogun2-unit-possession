// Exact native reset/predicate/stop/clock with production possession ownership.
// Fixture substitutions: OS RMB state, projectile getter, reset side-effect
// providers and animation root-event provider. No live game or projectile pool.
#include "identity.h"
static bool held105=true;
static SHORT WINAPI keys105(int key){return held105&&key==VK_RBUTTON?SHORT(-32768):0;}
#define GetAsyncKeyState keys105
#define main retained_commands105
#include "verify_native_commands100.cpp"
#undef main
#undef GetAsyncKeyState
static uintptr_t projectile105;
static unsigned reset_side105,reset_mode105,events105;
static void* __fastcall projectile_get105(void*,void*){return reinterpret_cast<void*>(projectile105);}
static void __fastcall reset_side_effect105(void*,void*,unsigned){++reset_side105;}
static void __fastcall reset_mode_effect105(void*,void*,unsigned){++reset_mode105;}
static bool __fastcall root_event105(void*,void*,void*,unsigned){++events105;return false;}
static void patch105(NativeFixture100& f,unsigned rva,void* target){DWORD old{};
 require(VirtualProtect(reinterpret_cast<void*>(base+rva),16,PAGE_EXECUTE_READWRITE,&old)!=0,"Fixture provider protection");
 f.jump(rva,target);VirtualProtect(reinterpret_cast<void*>(base+rva),16,old,&old);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(base+rva),16);}
// Native mode request may leave the current clip running on this tick.
static void __fastcall change171(void* self,void*,unsigned mode,unsigned,unsigned){
 field<unsigned>(reinterpret_cast<uintptr_t>(self),0x1f0)=mode;
}
static void __fastcall play171(void* self,void*,unsigned clip,unsigned,unsigned,float){
 const auto actor=reinterpret_cast<uintptr_t>(self);
 const auto db=field<uintptr_t>(actor,0x23c);
 field<unsigned>(actor,0x1d4)=clip;field<unsigned>(actor,0x1d8)=0;
 field<uintptr_t>(actor,0x474)=field<uintptr_t>(field<uintptr_t>(db,0xc),clip*4);
}
static void __fastcall reload171(void*,void*){}
static bool __fastcall ability175(void*,void*,unsigned){return false;}
static unsigned __fastcall select175(void*,void*,const float*){return 130;}
static float __fastcall marker175(void*,void*,unsigned,unsigned){return .1f;}
int main(){SetUnhandledExceptionFilter(&fault100);try{
 NativeFixture100 f;using P=NativeFixture100;
 patch105(f,0x14ad40,reinterpret_cast<void*>(&projectile_get105));
 patch105(f,0x3df380,reinterpret_cast<void*>(&reset_side_effect105));
 patch105(f,0x3a5f00,reinterpret_cast<void*>(&reset_mode_effect105));
 patch105(f,0x3f03d0,reinterpret_cast<void*>(&root_event105));
 unsigned char record[0x200]{},db[32]{},asset[0xa0]{};uintptr_t clips[0x4a3]{};unsigned animation[4]{};
 projectile105=reinterpret_cast<uintptr_t>(record);auto ap=reinterpret_cast<uintptr_t>(asset),cp=reinterpret_cast<uintptr_t>(animation);
 field<unsigned>(projectile105,0)=60;field<unsigned>(projectile105,0x60)=100;field<float>(projectile105,0x6c)=200;
 field<unsigned>(unit,0xf7c)=1;field<float>(unit,0xf78)=50;
 field<uintptr_t>(possessed,0x23c)=reinterpret_cast<uintptr_t>(db);field<uintptr_t>(reinterpret_cast<uintptr_t>(db),0xc)=reinterpret_cast<uintptr_t>(clips);
 animation[1]=unsigned(ap);field<unsigned>(ap,0x64)=10;clips[130]=cp;
 equipment_slot81=equipment81::Ranged;equipment_requests81={};state->aiming=1;
 auto arm=[&](unsigned clip=130,unsigned phase=WEAPON_DRAW,unsigned mode=14){
  enabled=1;held105=true;own_weapon_call=0;state->mode=POSSESSED;state->stop=state->release=0;state->aiming=1;state->aim_pose=0;state->weapon_phase=phase;
  state->lease_generation=possession_lease.generation;state->heartbeat=GetTickCount64();equipment_slot81=equipment81::Ranged;
  weapon_actor=possessed;weapon_clip=clip;animation[0]=clip;clips[clip]=cp;field<unsigned>(ap,0x64)=10;
  field<unsigned>(possessed,0x1f0)=mode;field<unsigned>(possessed,0x1d4)=clip;field<unsigned>(possessed,0x1d8)=0;
  field<uintptr_t>(possessed,0x474)=cp;field<uintptr_t>(possessed,0x688)=0;
 };
 auto reset=reinterpret_cast<ChangeState>(base+0x3e93c0); // Actual ABI is thiscall + one unsigned.
 using Reset105=void(__thiscall*)(void*,unsigned);auto native_reset=reinterpret_cast<Reset105>(reset);
 using Clock105=void(__thiscall*)(void*);auto clock=reinterpret_cast<Clock105>(base+0x3f0370);
 arm();require(weapon_owned(possessed)&&weapon_ready_held(),"Full production weapon ownership fixture");
 native_reset(f.actor.data(),0);require(!field<uintptr_t>(possessed,0x474),"Original frame-zero reset did not reproduce recorded failure");
 unsigned char original_bytes[16];memcpy(original_bytes,reinterpret_cast<void*>(base+0x3ca920),16);
 require(MH_Initialize()==MH_OK&&MH_CreateHook(reinterpret_cast<void*>(base+0x3ca920),reinterpret_cast<void*>(&weapon_animation_stop_hook82),reinterpret_cast<void**>(&original_animation_stop82))==MH_OK&&MH_EnableHook(MH_ALL_HOOKS)==MH_OK,"Production animation stop hook");
 unsigned cases=0;
 for(const auto& item:PERSONAL_WEAPONS){
  auto length=unsigned(wcslen(item.key));field<unsigned>(projectile105,0)=700;field<unsigned>(projectile105,4)=field<unsigned>(projectile105,8)=length;
  field<uintptr_t>(projectile105,0xc)=reinterpret_cast<uintptr_t>(item.key);field<unsigned>(projectile105,0x60)=150;field<float>(projectile105,0x6c)=200;
  require(native_personal_kind(projectile105)!=PersonalWeaponKind::Unsupported,"Catalog fixture record rejected");
  for(unsigned mode:{14u,15u})for(unsigned phase:{unsigned(WEAPON_DRAW),unsigned(WEAPON_FIRED)}){
   arm(mode==14?130:132,phase,mode);unsigned side=reset_side105,mode_calls=reset_mode105;
   auto actor_before=f.actor;
   for(unsigned frame=0;frame<10;++frame){
    require(field<unsigned>(possessed,0x1d8)==frame,"Native animation frame drift");
    native_reset(f.actor.data(),0);require(field<uintptr_t>(possessed,0x474)==cp,"Owned firing animation cancelled at native reset");
    clock(f.actor.data());
   }
   require(!field<uintptr_t>(possessed,0x474)&&field<unsigned>(possessed,0x1d8)==10,"Actual native completion failed to clear animation");
   require(reset_side105==side+10&&reset_mode105==mode_calls+10,"Guard skipped native reset side effects");
   // Only the original clock/stop may change native pose/animation fields.
   field<unsigned>(P::ptr(actor_before),0x1d8)=10;field<unsigned>(P::ptr(actor_before),0x1d0)=33;field<uintptr_t>(P::ptr(actor_before),0x474)=0;
   require(actor_before==f.actor,"Guard wrote unrelated actor fields");++cases;
  }
 }
 for(unsigned clip:{124u,127u,126u}){
  arm(clip,WEAPON_IDLE,clip==127?15:14);state->aim_pose=clip==126?AIM_BOW_DRAWING:AIM_READY;
  native_reset(f.actor.data(),0);require(field<uintptr_t>(possessed,0x474)==cp,"Owned ready/draw animation reset");
 }
 // Each guard is restored before the next mutation; invalid ownership never
 // gains permission merely because the address or animation still matches.
 for(unsigned guard=0;guard<18;++guard){arm();auto actor=f.actor,cam=f.camera,holder=f.holder;unsigned generation=state->lease_generation;
  switch(guard){
   case 0:held105=false;break;case 1:enabled=0;break;case 2:state->release=1;break;case 3:state->stop=1;break;
   case 4:state->mode=IDLE;break;case 5:++field<unsigned>(possessed,0x1c8);break;case 6:field<unsigned char>(possessed,0xf0)=0;break;
   case 7:field<uintptr_t>(possessed,0x688)=1;break;case 8:field<unsigned>(possessed,0x1f0)=12;break;
   case 9:equipment_slot81=equipment81::Melee;break;case 10:own_weapon_call=1;break;
   case 11:field<uintptr_t>(P::ptr(f.camera),0x188)=P::ptr(f.peer);break;
   case 12:field<uintptr_t>(P::ptr(f.holder),8)=P::ptr(f.peer);break;
   case 13:state->weapon_phase=WEAPON_RELOAD;break;case 14:clips[130]=0;break;
   case 15:field<unsigned>(possessed,0x1d4)=124;break;case 16:field<unsigned>(possessed,0x1d8)=10;break;
   case 17:state->aiming=0;break;
  }
  native_reset(f.actor.data(),0);require(!field<uintptr_t>(possessed,0x474),"Invalid state suppressed native cancellation");
  f.actor=actor;f.camera=cam;f.holder=holder;state->lease_generation=generation;clips[130]=cp;
 }
 arm();reinterpret_cast<RangedAction>(base+0x3ca920)(f.actor.data());require(!field<uintptr_t>(possessed,0x474),"Explicit native stop suppressed");
 for(unsigned i=0;i<1000;++i){arm();field<uintptr_t>(P::ptr(f.peer),0x474)=cp;field<unsigned>(P::ptr(f.peer),0x1d4)=130;
  native_reset(f.peer.data(),0);require(!field<uintptr_t>(P::ptr(f.peer),0x474)&&field<uintptr_t>(possessed,0x474)==cp,"Other actor reset intercepted");}
 // The stock key uses the catalog path rather than the fallback type.
 const wchar_t stock[]=L"shogun_matchlock";
 field<unsigned>(projectile105,4)=field<unsigned>(projectile105,8)=unsigned(wcslen(stock));
 field<uintptr_t>(projectile105,0xc)=reinterpret_cast<uintptr_t>(stock);
 bool by_type=false;
 require(native_personal_kind(projectile105,&by_type)==PersonalWeaponKind::Firearm&&!by_type,"Stock key not recognized");
 original_change=reinterpret_cast<ChangeState>(&change171);
 original_play=reinterpret_cast<PlayAnimation>(&play171);
 original_reload_tick=reinterpret_cast<RangedAction>(&reload171);
 unsigned other[2]{130,unsigned(ap)},idle[2]{60,unsigned(ap)};
 for(bool kneel:{false,true}){
  const unsigned hold=kneel?127:124;
  arm(hold,WEAPON_IDLE,kneel?9:8);equipment_crouch81=kneel;
  auto& active=field<uintptr_t>(possessed,0x474);
  auto& id=field<unsigned>(possessed,0x1d4);
  state->input=0;state->fire_request=0;
  field<float>(possessed,0x390)=.5f;
  weapon_tick(possessed);
  require(!state->aim_pose,"Reload reported ready");
  field<float>(possessed,0x390)=0;
  id=130;active=reinterpret_cast<uintptr_t>(other);
  for(unsigned i=0;i<60;++i)weapon_tick(possessed);
  require(active==reinterpret_cast<uintptr_t>(other)&&state->aim_pose!=AIM_READY&&
          !foot_fire_ready171(possessed),"Unrelated animation became ready or was overwritten");
  state->last_motion_tick=GetTickCount64();state->fire_request=1;
  process_bow(P::ptr(f.camera));
  require(state->fire_request&&!state->fire_ticket,"Early request escaped while raising");
  held105=false;process_bow(P::ptr(f.camera));held105=true;
  require(!state->fire_request,"Canceled raise left a deferred shot");
  active=0;weapon_tick(possessed);
  require(foot_fire_ready171(possessed)&&state->aim_clip==hold,"No hold after prior animation ended");
  active=reinterpret_cast<uintptr_t>(other);
  require(!foot_fire_ready171(possessed),"Stale ID accepted another active clip");
  uint32_t payload[13]{};payload[11]=unsigned(possessed);
  const unsigned canceled=state->shots_canceled;
  begin_weapon(payload,1);
  require(state->shots_canceled==canceled+1&&!state->weapon_phase,"Lost pose accepted at shot start");
  id=60;active=clips[60]=reinterpret_cast<uintptr_t>(idle);
  weapon_tick(possessed);
  require(foot_fire_ready171(possessed),"Static idle blocked the firearm hold");
  clips[hold]=0;state->fire_request=1;
  weapon_tick(possessed);
  require(!state->aim_pose&&!state->fire_request&&!state->release,"Missing hold admitted a shot");
  clips[hold]=cp;weapon_tick(possessed);
  require(foot_fire_ready171(possessed),"Restored clip never recovered");
  if(!kneel){
   state->input=RUN;state->fire_request=1;process_bow(P::ptr(f.camera));
   require(!state->fire_request&&!state->fire_ticket,"Sprint buffered a shot");
   weapon_tick(possessed);require(!state->aim_pose,"Sprint retained aim");
   state->aiming=1;entry_movement125=FORWARD|RUN;state->input=entry_input125(0,true);
   weapon_tick(possessed);
   require(state->input==FORWARD&&foot_fire_ready171(possessed),"Carried sprint defeated held aim");
   for(unsigned input:{unsigned(FORWARD),unsigned(LEFT),unsigned(RIGHT|BACKWARD)}){
    state->input=entry_input125(input|RUN,true);
    weapon_tick(possessed);
    require(state->input==input&&foot_fire_ready171(possessed),"Moving with explicit Shift broke held aim");
   }
  }
 }
 std::cout<<"PASS 171 Matchlock: inherited run, standing, kneeling, reload, lost pose, static idle, delayed clip and cancel.\n";
 // A unit can be fighting without an explicit melee-mode order. The
 // Matchlock is clear. Only its peer belongs to the native pair.
 patch105(f,0x15c530,reinterpret_cast<void*>(&ability175));
 field<float>(base,0x15b2448)=.04f;
 unsigned char pair175[0xe0]{},enemy175[0x800]{};
 const auto pair=reinterpret_cast<uintptr_t>(pair175),peer=P::ptr(f.peer),enemy=reinterpret_cast<uintptr_t>(enemy175);
 field<uintptr_t>(pair,4)=field<uintptr_t>(enemy,0x28)=environment;
 field<unsigned char>(pair,0xc)=field<unsigned char>(pair,0xd1)=1;
 field<unsigned>(pair,0x38)=2;
 field<uintptr_t>(pair,0x30)=peer;field<uintptr_t>(pair,0x34)=enemy;
 field<uintptr_t>(peer,0x688)=field<uintptr_t>(enemy,0x688)=pair;
 require(native_playing_pair(peer,environment)&&!native_playing_pair(possessed,environment),"Bad separated Matchlock setup");
 const auto peer_before=f.peer;
 unsigned ready_idle[2]{109,unsigned(ap)},ranged_idle[2]{90,unsigned(ap)};
 auto& active175=field<uintptr_t>(possessed,0x474);
 auto& id175=field<unsigned>(possessed,0x1d4);
 auto& mode175=field<unsigned>(possessed,0x1f0);
 auto& formation175=field<unsigned char>(unit,0xead);
 auto& reload175=field<float>(possessed,0x390);
 auto install_idle175=[&](unsigned clip){
  mode175=clip==109?10:8;
  id175=clip;
  active175=clips[clip]=reinterpret_cast<uintptr_t>(clip==109?ready_idle:ranged_idle);
 };
 auto reset175=[&](unsigned clip,bool melee){
  arm(124,WEAPON_IDLE,8);
  equipment_generation81=state->lease_generation-1;
  equipment_crouch81=0;equipment_requests81={};
  state->input=state->fire_request=state->fire_ticket=state->aim_pose=0;
  formation175=melee;reload175=0;
  install_idle175(clip);
 };
 for(bool ordered:{false,true})for(unsigned clip:{109u,90u}){
  reset175(clip,ordered);
  for(unsigned tick=0;tick<60;++tick){
   equipment_prepare_motion81();
   weapon_tick(possessed);
  }
  require(weapon_ready_held()&&equipment_ranged_selected81(),"LT lost personal override while formation was fighting");
  require(foot_fire_ready171(possessed)&&state->aim_clip==124,"Peer combat idle blocked Matchlock raise");
  require(bool(formation175)==ordered&&bool(equipment_personal_override214)==ordered&&peer_before==f.peer,
          "Personal aim changed the formation order or another soldier");
  require(!state->release&&!state->fire_request&&!state->fire_ticket&&!state->weapon_phase&&field<float>(unit,0xf78)==50,
          "Holding aim shot or ended possession");
  held105=false;state->aiming=0;
  equipment_prepare_motion81();weapon_tick(possessed);
  require(!state->aim_pose&&!equipment_personal_override214&&bool(formation175)==ordered&&
          (!ordered||mode175==10),"LT release failed to return to the current formation stance");
 }
 std::cout<<"PASS 175: clear Matchlock raised from melee and ranged idles while a peer fought, with both formation modes.\n";
 // A native hold can survive a stance change. It is not an idle.
 // Restore the matching mode without stopping or rewinding that clip.
 for(unsigned clip:{109u,90u}){
  reset175(clip,false);
  active175=clips[124];id175=124;
  field<unsigned>(possessed,0x1d8)=4;
  equipment_prepare_motion81();weapon_tick(possessed);
  require(foot_fire_ready171(possessed)&&field<unsigned>(possessed,0x1d8)==4,
          "Inherited Matchlock hold was blocked or restarted");
 }
 std::cout<<"PASS 175: a retained Matchlock hold recovered its stance without a frame reset.\n";
 // Releasing aim, a spent unit, an actual combat partner and a rig
 // mismatch cannot borrow the peer-idle exception.
 for(unsigned guard=0;guard<5;++guard){
  reset175(109,false);
  switch(guard){
   case 0:state->aiming=0;held105=false;break;
   case 1:field<float>(unit,0xf78)=0;break;
   case 2:field<uintptr_t>(possessed,0x688)=pair;break;
   case 3:clips[109]=0;break;
   case 4:reload175=.5f;break;
  }
  const auto kept=active175;
  equipment_prepare_motion81();weapon_tick(possessed);
  require(kept==active175&&!foot_fire_ready171(possessed)&&!state->weapon_phase&&!state->release,
          "Invalid Matchlock state yielded its animation to peer combat");
  field<float>(unit,0xf78)=50;
 }
 // The automatic stance can change after the initial input. Keep the
 // same held aim, and honor a later change in the formation's order.
 reset175(109,false);
 reload175=.5f;equipment_prepare_motion81();weapon_tick(possessed);
 reload175=0;equipment_prepare_motion81();weapon_tick(possessed);
 require(foot_fire_ready171(possessed),"Idle survived the end of an inherited reload");
 for(bool ordered:{true,false}){
  formation175=ordered;
  equipment_prepare_motion81();weapon_tick(possessed);
  require(foot_fire_ready171(possessed)&&bool(formation175)==ordered,"Order change canceled personal aim");
  install_idle175(109);
  equipment_prepare_motion81();weapon_tick(possessed);
  require(foot_fire_ready171(possessed)&&peer_before==f.peer,"Peer stance reclaimed held aim");
 }
 // Pass the raised Matchlock through the production shot-start gate.
 // Selection and timing are fixture providers. Stop before projectile release.
 patch105(f,0x3d28b0,reinterpret_cast<void*>(&select175));
 patch105(f,0x3d2ef0,reinterpret_cast<void*>(&marker175));
 clips[130]=reinterpret_cast<uintptr_t>(other);
 for(bool ordered:{false,true}){
  reset175(109,ordered);
  equipment_prepare_motion81();weapon_tick(possessed);
  require(foot_fire_ready171(possessed),"No ready pose before attack");
  weapon_mouse143(WM_LBUTTONDOWN,weapon_ready_held());
  require(state->fire_request==1,"Aimed attack not requested");
  require(take_request171(pending_release171()),"Attack was already consumed");
  uint32_t payload[13]{};payload[11]=unsigned(possessed);
  begin_weapon(payload,1);weapon_tick(possessed);
  require(state->weapon_phase==WEAPON_DRAW&&id175==130&&active175==clips[130]&&
          bool(formation175)==ordered&&peer_before==f.peer,"Aimed attack failed to start from the verified hold");
  held105=false;state->aiming=0;weapon_tick(possessed);
  require(!state->weapon_phase&&!state->fire_request&&!state->shots_spawned&&field<float>(unit,0xf78)==50,
          "LT release during attack allowed a shot");
 }
 std::cout<<"PASS 175: aimed attack entered the fire animation in both formation modes and canceled on LT release.\n";
 // A real native pair still owns the player's stance and movement.
 reset175(109,false);
 field<uintptr_t>(peer,0x688)=0;
 field<uintptr_t>(pair,0x30)=possessed;
 field<uintptr_t>(possessed,0x688)=pair;
 require(native_playing_pair(possessed,environment),"Personal melee fixture invalid");
 const auto kept=active175;
 require(!prepare(possessed)&&!state->release&&mode175==10&&active175==kept&&!state->aim_pose,
         "Personal combat yielded to aim");
 field<uintptr_t>(possessed,0x688)=0;
 field<uintptr_t>(peer,0x688)=pair;field<uintptr_t>(pair,0x30)=peer;
 std::cout<<"PASS 175: held aim, reload, formation changes, ammunition, pointer identity and direct combat guards.\n";
 // A unit can leave its actor's mode and active clip out of sync. Exercise
 // the local rifle from the affected order, including already held aim.
 const wchar_t rifle194[]=L"boshin_rifle";
 field<unsigned>(projectile105,4)=field<unsigned>(projectile105,8)=unsigned(wcslen(rifle194));
 field<uintptr_t>(projectile105,0xc)=reinterpret_cast<uintptr_t>(rifle194);
 require(native_personal_kind(projectile105)==PersonalWeaponKind::Firearm,"FOTS rifle fixture");
 unsigned clips194[0x4a3][4]{};
 auto inherit194=[&](unsigned mode,unsigned id){
  clips194[id][0]=id;clips194[id][1]=unsigned(ap);
  active175=clips[id]=uintptr_t(clips194[id]);mode175=mode;id175=id;
  field<unsigned>(possessed,0x1d8)=3;
 };
 unsigned trials194=0,ready194=0,shots194=0;
 for(const auto order:{command100::FireMode::Hold,command100::FireMode::OnCommand,command100::FireMode::AtWill}){
  command_fire_mode100=LONG(order);command_reset_volley100();
  auto& at_will=field<unsigned char>(unit,0xeb0);
  at_will=order==command100::FireMode::Hold?0:1;
  const auto old_policy=at_will;
  for(bool already:{false,true})for(unsigned mode:{0u,8u,10u,14u})for(unsigned id:{90u,106u,109u,124u,127u,431u}){
   reset175(90,false);
   if(already){equipment_prepare_motion81();weapon_tick(possessed);require(foot_fire_ready171(possessed),"Setup held aim");}
   inherit194(mode,id);
   weapon_mouse143(WM_LBUTTONDOWN,weapon_ready_held());
   require(state->fire_request,"Early rifle click not delivered");
   for(unsigned i=0;i<60&&!foot_fire_ready171(possessed);++i){equipment_prepare_motion81();weapon_tick(possessed);}
   ++trials194;
   if(foot_fire_ready171(possessed)){
    ++ready194;
    require(id!=124||field<unsigned>(possessed,0x1d8)==3,"Valid held aim restarted");
    require(take_request171(pending_release171()),"Aim recovery lost click");
    uint32_t packet[13]{};packet[11]=unsigned(possessed);begin_weapon(packet,1);weapon_tick(possessed);
    if(state->weapon_phase==WEAPON_DRAW&&id175==130&&active175==clips[130])++shots194;
   }
   held105=false;state->aiming=0;weapon_tick(possessed);
   require(!state->weapon_phase&&peer_before==f.peer&&old_policy==at_will&&command_fire_mode100==LONG(order)&&
           field<float>(unit,0xf78)==50,"Cancel changed peer or unit fire policy");
  }
 }
 std::cout<<"FOTS 194: "<<ready194<<"/"<<trials194<<" rifle holds, "<<shots194<<" fire starts, Hold/On Command/At Will. No rounds spent on cancel.\n";
 require(trials194==144&&ready194==trials194&&shots194==trials194,"FOTS formation clip blocked personal rifle");
 require(MH_DisableHook(MH_ALL_HOOKS)==MH_OK&&!memcmp(original_bytes,reinterpret_cast<void*>(base+0x3ca920),16),"Exact stop bytes not restored");MH_Uninitialize();
 std::cout<<"PASS: original frame-zero reset reproduced; "<<cases<<" catalog/standing/kneeling/draw/fired lifecycles; original clock completion, reset side effects, current identity/recovery/input/db guards, 1000 peer resets and exact hook restoration. Projectile pool and real assets not simulated.\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
