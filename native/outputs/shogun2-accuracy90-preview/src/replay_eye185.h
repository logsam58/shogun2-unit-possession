#pragma once
#include <algorithm>
#include <cmath>
#include "replay_io185.h"

namespace replay185 {
static uint32_t as_word185(float value){uint32_t word{};std::memcpy(&word,&value,4);return word;}
static float as_real185(uint32_t word){float value{};std::memcpy(&value,&word,4);return value;}

// Store the human's view before shoulder/orbit displacement. The ship path
// supplies its rendered crew eye or the actual sights of an occupied gun.
static bool eye_event185(Event& frame,unsigned actor,unsigned formation,const float* eye,const float* direction,
                        bool sea,bool station) noexcept {
    if(!formation||!eye||!direction||(station&&!sea))return false;
    for(unsigned i=0;i<3;++i)if(!std::isfinite(eye[i])||std::fabs(eye[i])>100000.f||
        !std::isfinite(direction[i])||std::fabs(direction[i])>100000.f)return false;
    const float planar=std::sqrt(direction[0]*direction[0]+direction[2]*direction[2]);
    if(planar<.00001f)return false;
    frame={};
    frame.kind=sea?Kind::sea_eye185:Kind::land_eye185;
    frame.actor=actor;frame.unit=formation;
    frame.target_x=eye[0];frame.target_z=eye[2];frame.target=as_word185(eye[1]);
    frame.source=as_word185(std::atan2(direction[0],direction[2]));
    frame.proof=as_word185(std::atan2(direction[1],planar));
    frame.facing=station?1u:0u;
    return true;
}

struct EyePose185 {float eye[3]{},target[3]{},up[3]{0.f,1.f,0.f};};
static bool eye_pose185(const Event& a,const Event& b,float blend,EyePose185& result) noexcept {
    using exactreplay147::Stream;
    if(stream(b.kind)!=Stream::view||!valid(b)||!std::isfinite(blend))return false;
    const float next[]{b.target_x,as_real185(b.target),b.target_z};
    float yaw=as_real185(b.source),pitch=as_real185(b.proof);
    result={};
    std::memcpy(result.eye,next,sizeof next);
    if(a.tick&&a.tick+1==b.tick&&a.kind==b.kind&&a.facing==b.facing&&a.actor==b.actor&&a.unit==b.unit&&valid(a)){
        const float last[]{a.target_x,as_real185(a.target),a.target_z};
        const float dx=last[0]-next[0],dy=last[1]-next[1],dz=last[2]-next[2];
        // A jump between decks or actors is a cut. Never sweep the camera
        // through a ship or a formation to fill a missing interval.
        if(dx*dx+dy*dy+dz*dz<=25.f){
            const float left=1.f-std::clamp(blend,0.f,1.f);
            for(unsigned i=0;i<3;++i)result.eye[i]+=left*(last[i]-next[i]);
            yaw+=left*std::remainder(as_real185(a.source)-yaw,6.28318530718f);
            pitch+=left*(as_real185(a.proof)-pitch);
        }
    }
    pitch=std::clamp(pitch,-1.55f,1.55f);
    const float cp=std::cos(pitch);
    result.target[0]=result.eye[0]+3.f*std::sin(yaw)*cp;
    result.target[1]=result.eye[1]+3.f*std::sin(pitch);
    result.target[2]=result.eye[2]+3.f*std::cos(yaw)*cp;
    return true;
}

struct ViewPress185 {
    uint64_t epoch{},sequence{};
    unsigned session{};
    bool held{},seeded{};
    bool sample(unsigned id,uint64_t generation,uint64_t serial,bool down,bool eligible) noexcept {
        if(!eligible||!id){*this={};return false;}
        if(seeded&&session==id&&epoch==generation&&serial<=sequence)return false;
        const bool fresh=seeded&&session==id&&epoch==generation&&down&&!held;
        *this={generation,serial,id,down,true};
        return fresh;
    }
};
}
