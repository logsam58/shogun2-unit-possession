#pragma once
// Shared overhead camera state for single-player land replays. It does not
// create an actor lease, issue orders, or change the native update result
// unless the user is following a recorded land eye.
#include "../../../common/soldier_roles.h"
#include "steering.h"
#include "aim_geometry.h"
#include "first_person_presentation101.h"
namespace land_camera193 {
struct Pose {float eye[3],target[3],up[3];};
struct Control {
 Pose saved{},shown{};
 float saved_render[12]{},saved_height{};bool camera_applied{};unsigned camera_frames{};
 firstperson101::NearClip lens{};float native_fov{};
};
using OverheadUpdate=bool(__thiscall*)(void*,float,float);
static OverheadUpdate original_overhead;
static Pose read_pose(uintptr_t camera){Pose p{};memcpy(p.eye,reinterpret_cast<void*>(camera+8),12);
 memcpy(p.target,reinterpret_cast<void*>(camera+0x14),12);memcpy(p.up,reinterpret_cast<void*>(camera+0x58),12);return p;}
static bool finite_pose(const Pose& p){for(unsigned n=0;n<3;++n)if(!std::isfinite(p.eye[n])||!std::isfinite(p.target[n])||!std::isfinite(p.up[n]))return false;return true;}
static void lens182(Control& c,uintptr_t camera,bool showing){
 // Overhead vtable+74 shares the land camera's FOV setter. Capture only
 // a valid projection and never replace a change made by another camera.
 const auto fov=field<float>(camera,0x24);
 auto& near_plane=field<float>(camera,0x34);
 if(showing&&!c.camera_applied){
  c.lens={};
  if(field<uintptr_t>(base,0x15d1a74+0x74)!=base+0x136ec70||
     !std::isfinite(fov)||fov<.1f||fov>2.5f||
     !c.lens.capture(near_plane,field<float>(camera,0x38)))return;
  c.native_fov=fov;
 }
 if(!c.lens.active)return;
 if(fov==(showing?c.native_fov:POSSESSION_FOV))
  reinterpret_cast<void(__thiscall*)(void*,float)>(base+0x136ec70)(
      reinterpret_cast<void*>(camera),showing?POSSESSION_FOV:c.native_fov);
 if(showing)c.lens.apply(near_plane);
 else c.lens.restore(near_plane,true);
}
static void restore_numeric(Control& c,uintptr_t camera){
 lens182(c,camera,false);
 memcpy(reinterpret_cast<void*>(camera+8),c.saved.eye,12);
 memcpy(reinterpret_cast<void*>(camera+0x14),c.saved.target,12);
 memcpy(reinterpret_cast<void*>(camera+0x58),c.saved.up,12);
 memcpy(reinterpret_cast<void*>(camera+0x184),c.saved_render,sizeof c.saved_render);
 field<float>(camera,0x180)=c.saved_height;
 reinterpret_cast<void(__thiscall*)(void*)>(base+0x134fe50)(reinterpret_cast<void*>(camera));
 c.camera_applied=false;
}
}
