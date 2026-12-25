#pragma once
#include "network_authority181.h"
namespace network_motion181 {
static bool run(const coop181::World&,const coop181::Actor&,unsigned,
    bool(*)(const coop181::World&,const coop181::Actor&,unsigned));
}

// Traversal hooks also run for enemies and AI. A single local camera or
// keyboard must never decide whose native pipe advance gets overridden.
namespace network_climb181 {
using coop181::Actor;
using coop181::World;
struct Budget {
    uintptr_t battle{},person{},pipe{};
    unsigned cohort{},generation{},actor{},unit{},pipe_id{},tick{};
    int last{};
    bool matches(const World& w,const Actor& row,uintptr_t current,unsigned id)const{
        return battle==w.battle&&cohort==w.cohort&&generation==row.lease.generation&&
            person==row.person&&actor==row.lease.actor&&unit==row.lease.unit&&pipe==current&&pipe_id==id;
    }
};
static Budget budgets[coop181::seats];
static SRWLOCK guard=SRWLOCK_INIT;

static bool resolve(uintptr_t actor,uintptr_t pipe,World& w,unsigned& slot){
    if(!actor||!pipe||!network181::world(&w)||field<uintptr_t>(actor,0x28)!=w.battle||
       field<uintptr_t>(actor,0x18)!=pipe||field<uintptr_t>(w.battle,8)!=w.common||
       field<uintptr_t>(actor,0x688)||!wall_subject97(actor))return false;
    const auto u=field<uintptr_t>(actor,0x214);
    unsigned owner{};
    if(!u||!network_authority181::holder(w.battle,u,owner)||owner>=coop181::seats||
       !(w.mask>>owner&1)||network_mount_transition181(actor,u,w.battle))return false;
    const auto& row=w.players[owner];
    if(row.person!=actor||row.locomotion!=actor||row.formation!=u||row.lease.mounted()||
       !row.lease.generation||!row.pose_tick||w.tick-row.pose_tick>12||
       w.tick-row.lease.refreshed>coop181::lease_ticks||
       field<unsigned>(actor,0x1c8)!=row.lease.actor||field<unsigned>(u,4)!=row.lease.unit)return false;
    slot=owner;
    return true;
}
static int direction(const World& w,unsigned slot,uintptr_t pipe){
    const auto& row=w.players[slot];
    const auto sign=climb97::direction(row.controls);
    if(sign)return sign;
    const auto id=field<unsigned>(pipe,0x10);
    AcquireSRWLockShared(&guard);
    const auto saved=budgets[slot];
    ReleaseSRWLockShared(&guard);
    return saved.matches(w,row,pipe,id)?saved.last:1;
}
static bool advance(const World& w,const Actor& row,unsigned slot){
    const auto actor=row.person;
    const auto pipe=field<uintptr_t>(actor,0x18);
    Wall97 wall{};
    if(!read_wall97(actor,pipe,wall)||crest_subject97(actor))return false;
    const auto sign=climb97::direction(row.controls);
    const auto tick=field<unsigned>(w.common,0x50);
    // Deduplicate per actor, generation and pipe. Release the lock before
    // calling any native code, which can re-enter the mode hook.
    AcquireSRWLockExclusive(&guard);
    auto& budget=budgets[slot];
    const bool same=budget.matches(w,row,pipe,wall.id);
    const bool duplicate=same&&budget.tick==tick;
    if(!duplicate)budget={w.battle,actor,pipe,w.cohort,row.lease.generation,row.lease.actor,
        row.lease.unit,wall.id,tick,sign?sign:(same?budget.last:1)};
    ReleaseSRWLockExclusive(&guard);
    if(duplicate){InterlockedIncrement(&climb_duplicate98);return true;}
    return climb_step181(actor,wall,sign,true);
}
} // namespace network_climb181
