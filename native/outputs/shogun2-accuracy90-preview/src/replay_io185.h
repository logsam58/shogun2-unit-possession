#pragma once
#include "exact_replay_carrier147.h"
#define S2UP_REPLAY185_IO 1

// Only the adapter owns the replay buffer. Components exchange stable IDs
// and bounded fields, never pointers persisted in a recording.
namespace replay185 {
using exactreplay147::Event;
using exactreplay147::Kind;
static bool replay_mode() noexcept;
static void record_owner(uintptr_t env,unsigned tick) noexcept;
static bool formation_member185(uintptr_t actor) noexcept;
static bool keyboard_eye(HWND window,UINT message,WPARAM key,LPARAM flags) noexcept;
static bool capturing(uintptr_t env) noexcept;
static bool watching(uintptr_t env) noexcept;
static unsigned epoch() noexcept;
static unsigned proof_before185(uintptr_t actor) noexcept;
static void combat_step185(uintptr_t actor,unsigned before,Kind kind,float x,float z,uint16_t heading,
                           unsigned other,unsigned other_unit) noexcept;
static bool record(uintptr_t env,Event event) noexcept;
static bool pending(Kind kind) noexcept;
static bool playing_actor(uintptr_t actor) noexcept;
static bool take(uintptr_t env,uint32_t unit_id,uint32_t actor_id,Kind kind,Event& event,uint16_t occurrence=0) noexcept;
static bool peek(uintptr_t env,uint32_t unit_id,uint32_t actor_id,Kind kind,Event& event,uint16_t occurrence=0) noexcept;
static void fail() noexcept;
static void observe_eye(uintptr_t env,unsigned actor,unsigned unit,const float* eye,const float* direction,bool sea,bool station) noexcept;
static void before_overhead(uintptr_t camera) noexcept;
static bool after_overhead(uintptr_t camera,float interpolation) noexcept;
}
