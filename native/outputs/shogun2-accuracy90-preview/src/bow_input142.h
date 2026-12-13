#pragma once
#include "bow_draw142.h"
static SRWLOCK bow_input_lock142=SRWLOCK_INIT;
static bow142::Input bow_input142;
static bow142::Release bow_release142;
static volatile LONG bow_family142=-1;
struct BowTicket142 {bow142::Key key{};uintptr_t record{};float factor{1};uint64_t serial{};};
static BowTicket142 bow_ticket142;
static double bow_clock142(){LARGE_INTEGER now,frequency;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&frequency);return double(now.QuadPart)/double(frequency.QuadPart);}
static bow142::Key bow_key142(){return state?bow142::Key{state->lease_generation,state->actor_id,state->unit_id}:bow142::Key{};}
static void bow_reset142(){
 AcquireSRWLockExclusive(&bow_input_lock142);bow_input142.cancel();bow_release142={};ReleaseSRWLockExclusive(&bow_input_lock142);
 InterlockedExchange(&bow_family142,-1);bow_ticket142={};
}
static void bow_sample142(bool click,bool active){
 bow142::Release release{};AcquireSRWLockExclusive(&bow_input_lock142);
 bool fire=bow_input142.sample(click,bow_family142==1,active,bow_key142(),bow_clock142(),release);
 // The release and its request are published together. A canceled request
 // cannot block the next draw even if aim was never released.
 if(fire&&state->fire_request&&bow_release142.serial&&bow142::same(bow_release142.key,release.key))fire=false;
 if(fire){
  bow_release142=release;
  InterlockedExchange(&state->fire_request,1);
 }else if(!active&&bow_release142.serial){
  bow_release142={};
  InterlockedExchange(&state->fire_request,0);
 }
 ReleaseSRWLockExclusive(&bow_input_lock142);
}
static bow142::Release pending_release171(){
 AcquireSRWLockShared(&bow_input_lock142);
 const auto pending=bow_release142;
 ReleaseSRWLockShared(&bow_input_lock142);
 return pending;
}
// Retire the same edge on cancellation and successful consumption. A newer
// release may have arrived on the input worker during the camera checks.
static bool take_request171(const bow142::Release& pending){
 AcquireSRWLockExclusive(&bow_input_lock142);
 const bool same=bow_release142.serial==pending.serial&&
     (!pending.serial||bow142::same(bow_release142.key,pending.key));
 const bool claimed=same&&InterlockedExchange(&state->fire_request,0)!=0;
 if(claimed)bow_release142={};
 ReleaseSRWLockExclusive(&bow_input_lock142);
 return claimed;
}
struct BowDrawTiming142 {float duration{};bool untimed{};};
static BowDrawTiming142 bow_timing142(bool mounted){
 auto db=field<uintptr_t>(possessed,0x23c),array=db?field<uintptr_t>(db,0xc):0;
 auto clip=array?field<uintptr_t>(array,(mounted?758:126)*4):0,asset=clip?field<uintptr_t>(clip,4):0;
 if(!asset)return {};
 // +90 is the first RELEASE EVENT, not asset duration. Foot raise126
 // has no release event. Original3f0370 advances +64 frames at the native
 // simulation step; mounted758 draws only up to its authored release marker.
 unsigned frames=field<unsigned>(asset,0x64);float step=field<float>(base,0x15b2448);
 if(!frames||frames>30000||!std::isfinite(step)||step<=0||step>.25f)return {};
 if(frames==1){
  const bool authored=!mounted&&field<unsigned>(clip,0)==126&&field<unsigned char>(asset,0x94)==0;
  return {0,authored};
 }
 float duration=mounted&&field<unsigned char>(asset,0x94)==1?field<float>(asset,0x90):(frames-1)*step;
 return std::isfinite(duration)&&duration>=.05f&&duration<=30?BowDrawTiming142{duration,false}:BowDrawTiming142{};
}
static float bow_power142(bool mounted,double now){
 AcquireSRWLockShared(&bow_input_lock142);
 const double held=bow_input142.held_for(bow_key142(),now);
 ReleaseSRWLockShared(&bow_input_lock142);
 if(held<0)return 0.f;
 // The meter is optional. Unreadable metadata must not affect possession.
 __try {
  const float duration=bow_timing142(mounted).duration;
  return duration>0?bow142::factor(held,duration):0.f;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0.f;}
}
// Called only after native ownership/ready/reload/queue guards. No actor or
// weapon-definition writes: bind one numeric power observation to this shot.
static bool bow_bind142(uintptr_t record,bool mounted,const bow142::Release& release){
 bow_ticket142={};if(!is_bow_projectile(record))return true;
 if(!release.serial||!bow142::same(release.key,bow_key142())||!std::isfinite(release.seconds)||release.seconds<0)return false;
 const auto timing=bow_timing142(mounted);
 if(!timing.untimed&&timing.duration<=0)return false;
 // Custom animation sets can reach the native ready pose without a timed
 // raise. The release still belongs to this actor. In that case preserve
 // the projectile's native speed and leave the power meter unavailable.
 const float factor=timing.untimed?1.f:bow142::factor(release.seconds,timing.duration);
 bow_ticket142={release.key,record,factor,release.serial};return true;
}
static float bow_speed142(uintptr_t record,float native_speed){
 if(bow_ticket142.record==record&&bow142::same(bow_ticket142.key,bow_key142())&&std::isfinite(native_speed)&&native_speed>0)
  return native_speed*bow_ticket142.factor;
 return native_speed;
}
