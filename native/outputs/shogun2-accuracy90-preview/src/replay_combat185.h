#pragma once
#include "../../../common/replay_duel185.h"

// Same-process bridge for the two first-party components. Events contain
// IDs and verified native calls, never callback, plan or witness addresses.
extern "C" __declspec(dllexport) unsigned __cdecl PossessionReplay185(
    duelrec185::Op op,uintptr_t env,duelrec185::Event* frame,unsigned size){
    using namespace duelrec185;
    if(!env||size!=sizeof(Event)||!replay147::installed)return 0;
    if(op==Op::state){
        if(replay185::watching(env))return (replay185::epoch()<<2)|watch;
        return replay185::capturing(env)?live:0;
    }
    if(op==Op::add)return frame&&valid_call(*frame)&&replay185::record(env,*frame);
    if(!replay185::watching(env))return 0;
    if(op==Op::stop){replay185::fail();return 1;}
    if(!frame||(op!=Op::inspect&&op!=Op::consume))return 0;
    const auto kind=frame->kind;
    if((kind!=Kind::duel185&&kind!=Kind::duel_phase185&&kind!=Kind::duel_target185)||
       !replay185::pending(kind))return 0;
    replay147::Exclusive guard;
    if(replay147::playing_env!=env||!replay147::playing_tick)return 0;
    auto& batch=replay147::playing;
    for(size_t i=0;i<batch.count;++i){
        auto& item=batch.events[i];
        if(item.kind!=kind||!valid_call(item))continue;
        if(op==Op::consume){
            if(frame->tick!=item.tick||frame->actor!=item.actor||frame->unit!=item.unit||
               frame->proof!=item.proof||frame->target!=item.target||frame->source!=item.source||
               frame->facing!=item.facing)return 0;
            item={};replay147::update_hints185(batch);
        }else *frame=item;
        return 1;
    }
    return 0;
}

// These callbacks bracket the original movement solver. Capture only the
// scoped interventions made by the player's existing QTE. Animation-driven
// motion, unowned encounters and normal battle movement remain native.
namespace replay185 {
static unsigned proof_before185(uintptr_t actor) noexcept {
    if(!replay147::callback_tick)return 0;
    __try{
        return capturing(field<uintptr_t>(actor,0x28))?replay147::motion_proof(actor):0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static void combat_step185(uintptr_t actor,unsigned before,Kind kind,float x,float z,uint16_t heading,
                           unsigned other,unsigned other_unit) noexcept {
    if(!before)return;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!replay147::infantry(actor,formation,env)||!std::isfinite(x)||!std::isfinite(z))return;
        Event e{};
        e.unit=field<uint32_t>(formation,4);e.actor=field<uint32_t>(actor,0x1c8);
        e.kind=kind;e.proof=before;e.target_x=x;e.target_z=z;e.facing=heading;
        e.target=other;e.source=other_unit;
        record(env,e);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool compatible_pair185(uintptr_t actor,uintptr_t env,const Event& e){
    if(!e.source||e.source==e.unit)return false;
    const auto witness=field<uintptr_t>(actor,0x688);
    if(!witness||field<uintptr_t>(witness,4)!=env||field<unsigned char>(witness,0xd1)||
       field<unsigned>(witness,0x38)!=2)return false;
    const auto first=field<uintptr_t>(witness,0x30),second=field<uintptr_t>(witness,0x34);
    const auto other=first==actor?second:second==actor?first:0;
    if(!other||other==actor||field<uintptr_t>(other,0x688)!=witness||
       field<unsigned>(other,0x1c8)!=e.target)return false;
    const auto rival=field<uintptr_t>(other,0x214);
    return rival&&field<unsigned>(rival,4)==e.source&&replay147::infantry(other,rival,env)&&
           field<unsigned>(actor,0x44)!=field<unsigned>(other,0x44);
}
static bool apply_combat_step185(uintptr_t actor) noexcept {
    if(!replay147::playing_tick||!actor||
       !(pending(Kind::duel_hold185)||pending(Kind::duel_align185)||pending(Kind::duel_finish185)))return false;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!formation||!watching(env))return false;
        const auto unit_id=field<unsigned>(formation,4),id=field<unsigned>(actor,0x1c8);
        Event e;
        if(!take(env,unit_id,id,Kind::duel_hold185,e)&&!take(env,unit_id,id,Kind::duel_align185,e)&&
           !take(env,unit_id,id,Kind::duel_finish185,e))return false;
        const auto distance=std::hypot(e.target_x-field<float>(actor,0x48),e.target_z-field<float>(actor,0x50));
        const bool finish=e.kind==Kind::duel_finish185,hold=e.kind==Kind::duel_hold185;
        if(!replay147::infantry(actor,formation,env)||field<uintptr_t>(actor,0x18)||
           replay147::motion_proof(actor)!=e.proof||!std::isfinite(distance)||
           (finish?(distance!=0.f||e.target||e.source||field<uintptr_t>(actor,0x688)):
                   (distance>8.f||!compatible_pair185(actor,env,e)))){
            fail();return false;
        }
        if(hold){
            field<float>(actor,0x48)=e.target_x;field<float>(actor,0x50)=e.target_z;
            field<unsigned short>(actor,0x64)=e.facing;
        }
        for(unsigned offset:{0x70u,0x74u,0x78u,0x7cu,0xd8u,0xdcu,0xe0u})field<float>(actor,offset)=0;
        if(hold||finish){
            for(unsigned offset:{0x8cu,0x90u,0x94u})field<float>(actor,offset)=0;
            field<unsigned short>(actor,0xe4)=0;
        }
        if(!hold)apply_native_intent147(actor,e.target_x,e.target_z,e.facing);
        return hold;
    }__except(EXCEPTION_EXECUTE_HANDLER){fail();return false;}
}
}
