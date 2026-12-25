#pragma once
#include "../outputs/shogun2-accuracy90-preview/src/exact_replay_carrier147.h"
namespace duelrec185 {
using exactreplay147::Event;
using exactreplay147::Kind;
enum class Op : unsigned { state, add, inspect, consume, stop };
using Link=unsigned(__cdecl*)(Op,uintptr_t,Event*,unsigned);
constexpr unsigned live=1,watch=2;
enum Step:unsigned {
    updating=1, at_sea=2, retained_first=4, retained_last=8,
    prepare=16, update=32, resolve=64, hit=128, rejected=256,
    attacking=512, takes_first=1024, waiting=2048, routed=4096,
    selected=8192
};
inline bool valid_call(const Event& e){
    if((e.kind!=Kind::duel185&&e.kind!=Kind::duel_phase185&&e.kind!=Kind::duel_target185)||
       !e.source||e.unit==e.source||e.boundary!=exactreplay147::Boundary::none||
       e.target_x||e.target_z||e.occurrence||!e.proof||(e.facing&~16383u))return false;
    const auto f=e.facing;
    if((f&hit)&&!(f&resolve))return false;
    if((f&retained_first)&&(f&retained_last))return false;
    if((f&resolve)&&(f&prepare))return false;
    if((f&routed)&&(!(f&resolve)||(f&at_sea)))return false;
    if((f&waiting)&&(e.kind==Kind::duel185||(f&rejected)))return false;
    if(e.kind==Kind::duel185)return (f&prepare)&&!(f&resolve)&&(f&selected);
    if(e.kind==Kind::duel_phase185)return !(f&(retained_first|retained_last|selected|takes_first));
    return (f&rejected)&&!(f&(prepare|update|resolve|waiting))&&
           (!(f&retained_last)||(f&selected));
}
}
