#pragma once
#include "../../../common/replay_duel185.h"

// The QTE is scored only while playing. A saved battle contains the order in
// which the original prepare, delayed alignment, retarget and update ran.
// Both rendering and interpreting player input stay outside this protocol.
namespace replayfight185 {
namespace rec=duelrec185;
using rec::Event;
using rec::Kind;
static rec::Link exchange;
static void connect(HMODULE movement){
    auto code=GetProcAddress(movement,"PossessionReplay185");
    if(!code)code=GetProcAddress(movement,"_PossessionReplay185");
    exchange=reinterpret_cast<rec::Link>(code);
}
static unsigned call(rec::Op op,unsigned env,Event* e=nullptr){
    return exchange?exchange(op,env,e,sizeof(Event)):0;
}
struct Binding {
    unsigned env{},witness{};
    uint64_t lifetime{};
    NativeActor player{},enemy{};
    unsigned flags{};
    bool matches(unsigned battle,unsigned w,uint64_t generation)const{
        return env==battle&&witness==w&&generation&&lifetime==generation;
    }
};
struct Observed {
    Binding pair{};
    NativeVerdict vote{};
    unsigned flags{},first{};
    bool begin{},considered{},declined{};
};
static SRWLOCK lock=SRWLOCK_INIT;
static Binding active;
static __declspec(thread) Observed* current;
static uint32_t fingerprint(const NativeActor& p,const NativeActor& e){
    uint32_t h=2166136261u;
    for(uint32_t v:{p.serial,p.unit_serial,p.kind,e.serial,e.unit_serial,e.kind})h=(h^v)*16777619u;
    return h?h:1;
}
static void note(unsigned flags){if(current)current->flags|=flags;}
static void retained(const NativeActor& first){
    if(!current)return;
    current->first=first.address;
    note(current->vote.attacker_address?rec::retained_last:rec::retained_first);
}
static void reserve(const WitnessKey& key,const NativeActor& p,const NativeActor& e){
    if(!current||current->pair.witness!=key.address||current->pair.lifetime!=key.generation||
       !current->vote.attacker_address||!p.address||!e.address)return;
    const auto& v=current->vote;
    if(!((v.attacker_address==p.address&&v.defender_address==e.address)||
         (v.attacker_address==e.address&&v.defender_address==p.address)))return;
    auto& pair=current->pair;
    pair.player=p;pair.enemy=e;
    pair.flags=(v.attacker_address==p.address?rec::attacking:0u);
    current->begin=true;note(rec::selected);
    if(current->first==p.address)note(rec::takes_first);
}
static void resolving(const NativeVerdict& verdict,bool routed=false){
    if(!current||!current->pair.player.address)return;
    note(rec::resolve|(verdict.outcome==5?rec::hit:0u)|(routed?rec::routed:0u));
    if(routed){
        current->pair.flags&=~rec::attacking;
        if(verdict.attacker_address==current->pair.player.address)current->pair.flags|=rec::attacking;
    }
}
static void open(Observed& scope,unsigned env,unsigned witness,uint64_t generation,bool updating){
    scope.flags=updating?rec::updating:0;
    AcquireSRWLockShared(&lock);
    if(active.matches(env,witness,generation))scope.pair=active;
    else scope.pair={env,witness,generation};
    ReleaseSRWLockShared(&lock);
}
static void close(Observed& scope,unsigned answer,bool needs_more=false){
    const auto& b=scope.pair;
    if(!b.player.address||!b.enemy.address)return;
    Event frame{};
    frame.kind=scope.declined?Kind::duel_target185:scope.begin?Kind::duel185:Kind::duel_phase185;
    frame.actor=b.player.serial;frame.unit=b.player.unit_serial;
    frame.target=b.enemy.serial;frame.source=b.enemy.unit_serial;
    frame.facing=uint16_t(scope.flags|(b.flags&~rec::waiting)|(needs_more?rec::waiting:0u)|((answer&255)?rec::rejected:0u));
    frame.proof=fingerprint(b.player,b.enemy);
    if(!rec::valid_call(frame)||!call(rec::Op::add,b.env,&frame)||scope.declined)return;
    AcquireSRWLockExclusive(&lock);
    if(scope.begin)active=b;
    if(active.matches(b.env,b.witness,b.lifetime)){
        if(needs_more)active.flags|=rec::waiting;
        else if((answer&255)||(scope.flags&rec::resolve)||(b.flags&rec::waiting))active={};
    }
    ReleaseSRWLockExclusive(&lock);
}
}
