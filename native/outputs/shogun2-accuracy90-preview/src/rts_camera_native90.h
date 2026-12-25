#pragma once
#include "rts_camera90.h"
static rts90::Saved rts_view90;static volatile LONG rts_pending90,rts_serial90,rts_generation90;
static rts90::Pose read_rts_pose90(uintptr_t camera){rts90::Pose p;memcpy(p.eye,reinterpret_cast<void*>(camera+8),12);memcpy(p.target,reinterpret_cast<void*>(camera+0x14),12);memcpy(p.up,reinterpret_cast<void*>(camera+0x58),12);p.fov=field<float>(camera,0x24);return p;}
static void write_rts_pose90(uintptr_t camera,const rts90::Pose& p){
 memcpy(reinterpret_cast<void*>(camera+8),p.eye,12);memcpy(reinterpret_cast<void*>(camera+0x14),p.target,12);memcpy(reinterpret_cast<void*>(camera+0x58),p.up,12);field<float>(camera,0x24)=p.fov;
 // Refresh native direction/right caches; do not copy vtables, pointers or owners.
 reinterpret_cast<Cancel>(field<uintptr_t>(field<uintptr_t>(camera,0),0xf4))(reinterpret_cast<void*>(camera));
}
static rts90::Cache read_rts_cache90(uintptr_t camera){rts90::Cache c;c.override_matrix=field<unsigned char>(camera,0xa4);c.aspect=field<float>(camera,0x30);
 memcpy(c.view,reinterpret_cast<void*>(camera+0xa8),64);memcpy(c.projection,reinterpret_cast<void*>(camera+0xe8),64);return c;}
static bool valid_rts_cache90(const rts90::Cache& c){if(!c.override_matrix)return true;if(!std::isfinite(c.aspect)||c.aspect<=0)return false;
 for(unsigned i=0;i<16;++i)if(!std::isfinite(c.view[i])||!std::isfinite(c.projection[i]))return false;return true;}
static void write_rts_cache90(uintptr_t camera,const rts90::Cache& c){
 if(c.override_matrix){memcpy(reinterpret_cast<void*>(camera+0xa8),c.view,64);memcpy(reinterpret_cast<void*>(camera+0xe8),c.projection,64);
  float aspect=field<float>(camera,0x30);if(std::isfinite(aspect)&&aspect>0&&aspect!=c.aspect)field<float>(camera,0xe8)=c.projection[0]*c.aspect/aspect;}
 field<unsigned char>(camera,0xa4)=c.override_matrix;
}
static bool capture_rts_view197(uintptr_t env,uintptr_t manager,uintptr_t soldier){
 __try {
  auto common=field<uintptr_t>(env,8),phase=common?field<uintptr_t>(common,0xb4):0,overhead=field<uintptr_t>(manager,0x8cc);
  if(!common||!phase||!overhead||field<uintptr_t>(overhead,0)!=base+0x15d1a74)return false;
  auto current=field<uintptr_t>(manager,0x8e0);
  if(soldier){
   if(current!=soldier||field<uintptr_t>(manager,0x8e4)!=soldier||field<uintptr_t>(soldier,0)!=base+0x15d22e8)return false;
  }else if(current!=overhead)return false;
  rts90::Saved saved;saved.identity={env,common,phase,manager,overhead};saved.camera=read_rts_pose90(overhead);saved.manager=soldier?saved.camera:read_rts_pose90(manager);
  saved.camera_cache=read_rts_cache90(overhead);saved.manager_cache=soldier?saved.camera_cache:read_rts_cache90(manager);
  if(!rts90::valid(saved.camera)||!rts90::valid(saved.manager)||!valid_rts_cache90(saved.camera_cache)||!valid_rts_cache90(saved.manager_cache))return false;
  saved.active=true;rts_view90=saved;rts_saved90=1;++rts_captures90;InterlockedExchange(&rts_pending90,0);InterlockedExchange(&rts_generation90,InterlockedIncrement(&rts_serial90));return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){++rts_rejects90;return false;}
}
static bool save_rts_view90(uintptr_t env,uintptr_t manager){
 return capture_rts_view197(env,manager,0);
}
// Window-owner sample only. Use the human's ground position, even when the
// sight is following an arrow, the third-person camera or a paired animation.
// Death freezes the last validated position before the engine retires the actor.
static void remember_rts_subject197(){
 if(!state||GetCurrentThreadId()!=state->window_thread||state->mode!=POSSESSED||
    !possession_lease.active||state->lease_generation!=possession_lease.generation||
    !possessed||dead_view())return;
 __try{
  const auto id=possession_lease.identity;
  if(id.actor!=possessed||!id.manager||!id.environment||id.actor_id!=state->actor_id||
     id.unit_id!=state->unit_id||field<uintptr_t>(id.actor,0x28)!=id.environment||
     field<uintptr_t>(id.actor,0x214)!=id.unit||field<unsigned>(id.actor,0x1c8)!=id.actor_id||
     field<unsigned>(id.unit,4)!=id.unit_id||field<unsigned char>(id.actor,0xf0)!=1)return;
  // A possession entered from an existing native soldier camera did not
  // previously have an overhead snapshot. Use its dormant overhead slot.
  if(!rts_view90.active&&!capture_rts_view197(id.environment,id.manager,id.camera))return;
  const auto& scene=rts_view90.identity;
  if(scene.environment!=id.environment||scene.common!=id.common||scene.phase!=id.phase||
     scene.manager!=id.manager||rts_pending90)return;
  rts90::Ground197 ground{field<float>(id.actor,0x48),field<float>(id.actor,0x4c),field<float>(id.actor,0x50),true};
  if(rts90::valid_ground197(ground))rts_view90.exit_ground=ground;
 }__except(EXCEPTION_EXECUTE_HANDLER){} // Keep the last good sample.
}
static bool recenter_rts197(uintptr_t overhead,uintptr_t manager,const rts90::Saved& saved){
 rts90::Pose view{};
 if(!rts90::hover197(saved.camera,saved.exit_ground,view))return false;
 // Stock 323860 (overhead vtable +c0), thiscall(target,eye), RET 8.
 // Native placement enforces the map and terrain constraints, updates zoom
 // (+180), and synchronizes both interpolation tracks (+184 and +19c).
 const auto setter=field<uintptr_t>(field<uintptr_t>(overhead,0),0xc0);
 const auto bounds=field<uintptr_t>(overhead,0x178);
 if(setter!=base+0x323860||!bounds)return false;
 // Native 134f1d0 clamps pitch before writing the interpolation destination.
 // Allow a shallower camera to pull back so its next tick still looks at
 // this soldier. The base pose has a horizontal setback of 16 metres.
 const float down=-field<float>(overhead,0x88);
 float setback=16.f;
 if(std::isfinite(down)&&down>.1f&&down<1.56f)
  setback=std::clamp(32.f/std::tan(down-.001f),16.f,96.f);
 // Native 293cd0 translates the look target as well as the eye if a map
 // limit clips the requested eye. Keep the initial eye inside those bounds.
 for(unsigned axis:{0u,2u}){
  const auto offset=axis?4u:0u;
  float lo=field<float>(bounds,0x18+offset),hi=field<float>(bounds,0x20+offset);
  if(!std::isfinite(lo)||!std::isfinite(hi)||hi<=lo)return false;
  const float offset197=(view.eye[axis]-view.target[axis])*(setback/16.f);
  view.eye[axis]=std::clamp(view.target[axis]+offset197,lo,hi);
  if(setback>16.f&&std::abs(view.eye[axis]-view.target[axis])<std::abs(offset197)-.01f)
   view.eye[axis]=std::clamp(view.target[axis]-offset197,lo,hi);
 }
 if(std::abs(view.eye[0]-view.target[0])+std::abs(view.eye[2]-view.target[2])<.1f){
  const float lo=field<float>(bounds,0x1c),hi=field<float>(bounds,0x24);
  view.eye[2]=std::clamp(view.target[2]+(hi-view.target[2]>16.f?16.f:-16.f),lo,hi);
 }
 using Place197=void(__thiscall*)(void*,const float*,const float*);
 // Both matrix providers use cached entry matrices while +a4 is set.
 field<unsigned char>(overhead,0xa4)=0;
 field<unsigned char>(manager,0xa4)=0;
 field<float>(overhead,0x24)=view.fov;
 reinterpret_cast<Place197>(setter)(reinterpret_cast<void*>(overhead),view.target,view.eye);
 auto placed=read_rts_pose90(overhead);
 // Respect the engine's clamped eye. Aim back at the soldier even at a map
 // edge where the native placement shifts both eye and look-at point.
 memcpy(placed.target,view.target,sizeof placed.target);
 memcpy(placed.up,view.up,sizeof placed.up);
 if(!rts90::valid(placed))return false;
 write_rts_pose90(overhead,placed);
 write_rts_pose90(manager,placed);
 return true;
}
static void request_rts_restore90(){
 LONG generation=InterlockedCompareExchange(&rts_generation90,0,0);
 if(generation&&input_window&&InterlockedCompareExchange(&rts_pending90,generation,0)==0)
  if(!PostMessageW(input_window,RETURN_RTS_MESSAGE90,WPARAM(generation),0))InterlockedCompareExchange(&rts_pending90,0,generation);
}
static void restore_rts_on_window90(uint32_t message_generation){
 LONG generation=InterlockedCompareExchange(&rts_generation90,0,0);
 if(message_generation&&message_generation!=uint32_t(generation))return;
 if(!generation||!rts_pending90||!rts_view90.active){InterlockedExchange(&rts_pending90,0);return;}
 if(camera_callback_depth||GetCurrentThreadId()!=state->window_thread){PostMessageW(input_window,RETURN_RTS_MESSAGE90,WPARAM(generation),0);return;}
 auto saved=rts_view90;rts_view90.active=false;rts_saved90=0;
 InterlockedExchange(&rts_generation90,0);InterlockedExchange(&rts_pending90,0);
 __try {
  auto root=field<uintptr_t>(base,0x1bc8180),env=root?field<uintptr_t>(root,0x110):0,common=env?field<uintptr_t>(env,8):0,phase=common?field<uintptr_t>(common,0xb4):0;
  auto manager=env?field<uintptr_t>(env,0x281fc):0,overhead=manager?field<uintptr_t>(manager,0x8cc):0;
  unsigned phase_id=phase?field<unsigned>(phase,0x14):0;
  if(phase_id<5||phase_id>8){++rts_rejects90;return;}
  if(!rts90::same(saved.identity,{env,common,phase,manager,overhead})||field<uintptr_t>(manager,0)!=base+0x15d26fc||field<uintptr_t>(overhead,0)!=base+0x15d1a74){++rts_rejects90;return;}
  auto current=field<uintptr_t>(manager,0x8e0);
  if(current!=overhead&&(current!=field<uintptr_t>(manager,0x8e4)||field<uintptr_t>(current,0)!=base+0x15d22e8)){++rts_rejects90;return;}
  interface_restore();relinquish();original_toggle(reinterpret_cast<void*>(manager),0);
  if(field<uintptr_t>(manager,0x8e0)!=overhead){++rts_rejects90;return;}
  if(!recenter_rts197(overhead,manager,saved)){
   // Failed entry or no trustworthy soldier position. Preserve exact rollback.
   write_rts_pose90(overhead,saved.camera);write_rts_pose90(manager,saved.manager);
   write_rts_cache90(overhead,saved.camera_cache);write_rts_cache90(manager,saved.manager_cache);
  }
  ++rts_restores90;
  // Numeric telemetry remains available after leaving possession.
  publish_accuracy90(nullptr,0,0);
 }__except(EXCEPTION_EXECUTE_HANDLER){++rts_rejects90;}
}
