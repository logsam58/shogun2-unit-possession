#pragma once
#include "coop_protocol181.h"

// Inside one process only. All effect decisions use the copy from the battle
// tick. The UI may submit one input; it never writes a simulation field.
namespace coop181 {
// A 189 World has a larger Actor. Refuse an older local QTE module before
// it can request a copy. Keep the Hello envelope readable across releases so
// a different gameplay build is reported as a mismatch by both seats.
constexpr unsigned bridge_version=0x50420103u;
enum PoseFlag : unsigned { Aim=1, Crouch=2, Follow=4, HeldCharge=8, AimWalk=16, TimedTravel=32 };
struct Answer {
    unsigned token{},enemy{},formation{},button{},elapsed_us{};
};
struct Actor {
    Lease lease{};
    uintptr_t person{},formation{},locomotion{};
    unsigned controls{},flags{},pose_tick{},target{},target_unit{},target_serial{},target_tick{};
    float yaw{},pitch{};
    Answer response{};
    unsigned response_serial{},cheer_serial{},volley{},shot_serial{},shot_tick{},cheer_tick{};
    uintptr_t target_body{};
    unsigned climb_serial{},climb_tick{};
    // Both simulations observe the age of this seat's ordered command.
    unsigned delivery_ticks{};
};
struct World {
    uintptr_t battle{},common{};
    unsigned cohort{},tick{},mask{};
    Actor players[seats]{};
    explicit operator bool()const{return battle && common && mask && cohort;}
    const Actor* find(unsigned id, unsigned unit) const {
        for(const auto& p:players)if(p.person && p.lease.actor==id && p.lease.unit==unit)return &p;
        return nullptr;
    }
};
struct Response {
    unsigned cohort{},lease{},actor{},unit{};
    Answer input{};
};
using Read = bool(__cdecl*)(World*);
using Display = void(__cdecl*)(unsigned,unsigned);
using Submit = bool(__cdecl*)(const Response*);
struct Link {
    unsigned version_id{},bytes{};
    Read read{};
    Submit submit{};
    Display display{};
    unsigned module_tag{};
    void(__cdecl* disconnect)(){};
};
using Connect = bool(__cdecl*)(Link*);
} // namespace coop181
