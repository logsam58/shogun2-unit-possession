#pragma once
#include "replay_io185.h"

namespace replay185 {
static bool solo_playback(uintptr_t env) noexcept {
    __try{return env&&!field<uintptr_t>(env,0x28248)&&field<unsigned char>(env,0x28254)!=0;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool watching(uintptr_t env) noexcept {
    return replay147::installed&&env&&env==replay147::playback_session&&solo_playback(env);
}
static unsigned epoch() noexcept {return unsigned(replay147::playback_epoch);}
static bool capturing(uintptr_t env) noexcept {
    if(!replay147::installed||!env||!replay147::callback_tick||env!=replay147::recording_env)return false;
    __try{
        return !field<unsigned char>(env,0x28254)&&!field<uintptr_t>(env,0x28248)&&
            field<uintptr_t>(env,0x2825c)==replay147::recorder&&replay147::recording;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool record(uintptr_t env,Event event) noexcept {
    if(!capturing(env))return false;
    __try{
        event.tick=field<uint32_t>(env,0x282bc);
        return replay147::append(env,field<uintptr_t>(env,0x2825c),event);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool pending(Kind kind) noexcept {
    const auto code=unsigned(kind);
    if(!replay147::playing_tick||!code||code>=64||
       !(uint32_t(replay147::kinds185[code/32])&(uint32_t(1)<<(code%32))))return false;
    replay147::Exclusive guard;
    const auto& batch=replay147::playing;
    for(size_t i=0;i<batch.count;++i)if(batch.events[i].kind==kind)return true;
    return false;
}
static bool lookup(uintptr_t env,uint32_t unit_id,uint32_t actor_id,Kind kind,Event& event,uint16_t occurrence,bool consume) noexcept {
    if(!replay147::playing_tick||kind==Kind{}||!watching(env))return false;
    replay147::Exclusive guard;
    if(replay147::playing_env!=env||!replay147::playing_tick)return false;
    auto& batch=replay147::playing;
    for(size_t i=0;i<batch.count;++i){
        auto& item=batch.events[i];
        if(item.kind!=kind||item.unit!=unit_id||item.actor!=actor_id||item.occurrence!=occurrence)continue;
        event=item;
        if(consume){item={};replay147::update_hints185(batch);}
        return true;
    }
    return false;
}
static bool take(uintptr_t env,uint32_t unit_id,uint32_t actor_id,Kind kind,Event& event,uint16_t occurrence) noexcept {
    return lookup(env,unit_id,actor_id,kind,event,occurrence,true);
}
static bool peek(uintptr_t env,uint32_t unit_id,uint32_t actor_id,Kind kind,Event& event,uint16_t occurrence) noexcept {
    return lookup(env,unit_id,actor_id,kind,event,occurrence,false);
}
static void fail() noexcept {replay147::fail_playback();}
static unsigned land_volley_generation185() noexcept;
static void record_owner(uintptr_t env,unsigned tick) noexcept {
    __try{
        if(!state||state->mode!=POSSESSED||state->stop||state->release||!possessed||
           !possession_lease.active||dead_view()||dismount_native_motion143())return;
        const auto id=possession_lease.identity;
        if(id.environment!=env||!id.unit_id||id.actor!=possessed||!id.unit||
           field<unsigned>(id.unit,4)!=id.unit_id||field<unsigned>(id.actor,0x1c8)!=id.actor_id||
           !replay147::infantry(id.actor,id.unit,env))return;
        Event mark{};
        mark.tick=tick;mark.actor=id.actor_id;mark.unit=id.unit_id;mark.kind=Kind::owner185;
        mark.target=land_volley_generation185();
        if(id.mount){mark.facing=1;mark.source=id.mount_id;}
        replay147::append(env,field<uintptr_t>(env,0x2825c),mark);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static Event owner_for185(uintptr_t env) noexcept {
    replay147::Exclusive guard;
    return !replay147::playback_failed&&replay147::playing_env==env?replay147::recorded_owner:Event{};
}
static bool controlled185(uintptr_t actor,bool physical) noexcept {
    if(!replay147::playback_session||!actor)return false;
    __try{
        const auto env=field<uintptr_t>(actor,0x28),formation=field<uintptr_t>(actor,0x214);
        if(!watching(env)||!formation)return false;
        const Event mark=owner_for185(env);
        if(!mark.tick||mark.unit!=field<uint32_t>(formation,4))return false;
        const auto serial=field<uint32_t>(actor,0x1c8);
        if(serial!=mark.actor&&!(physical&&mark.facing&&serial==mark.source))return false;
        uintptr_t rider{};
        if(!replay147::member185(actor,formation,env,&rider))return false;
        if(!rider)return !mark.facing&&serial==mark.actor;
        const auto mount=field<uintptr_t>(rider,0x210);
        return mark.facing&&mount&&mark.source==field<unsigned>(mount,0x1c8)&&
           mark.actor==field<unsigned>(rider,0x1c8)&&(rider==actor||(physical&&actor==mount));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool formation_member185(uintptr_t actor) noexcept {return controlled185(actor,true);}
static bool playing_actor(uintptr_t actor) noexcept {return controlled185(actor,false);}
}
