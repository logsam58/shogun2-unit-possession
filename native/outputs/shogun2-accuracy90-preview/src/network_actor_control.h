#pragma once
#include "network_actor_orders.h"
#include "network_authority181.h"

static actor_orders::Stream network_actor_stream;
static actor_orders::Steering network_actor_steering;
static uint64_t network_unit_actions_next;

// In network play the actor detour bypasses solo prepare(). Overhead view
// need not publish another matrix. Drain a cancelled entry on the owning
// window even when there is no local actor to service a release.
struct NetworkEntry190 {
    coop_route::Battle battle{};
    unsigned epoch{},cohort{};
    uint64_t began{};
};
static NetworkEntry190 entry_scope190;
static void network_arm190(){
    const auto view=network181::read();
    entry_scope190={view.battle,view.epoch,view.world.cohort,GetTickCount64()};
}
static bool entry_same190(uint64_t now){
    // A press made before a network battle cannot become its first entry.
    // Direct entries that did not arm a request are separate.
    if(!entry_scope190.battle)return !entry_scope190.began || !network181::online;
    const auto view=network181::read();
    return now>=entry_scope190.began && now-entry_scope190.began<1500 &&
           view.epoch==entry_scope190.epoch && view.battle==entry_scope190.battle &&
           (!entry_scope190.cohort||entry_scope190.cohort==view.world.cohort) &&
           coop_native_route::current_battle()==view.battle;
}
static bool network_entry190(){
    const bool ok=entry_same190(GetTickCount64()) && (!entry_scope190.battle ||
        (GetForegroundWindow()==input_window&&!native_modal214()&&!camera_cancel_held190()));
    entry_scope190={};
    return ok;
}
static void network_idle190(HWND window,uint64_t now){
    if(!state||!enabled||state->stop||(!state->release&&state->mode!=ARMED)||
       !window||input_window!=window||GetCurrentThreadId()!=GetWindowThreadProcessId(window,nullptr)||
       !network181::online||camera_callback_depth||network_actor_active()||possessed||
       possession_lease.active||network_actor_stream.moving)return;
    __try{
        const auto view=network181::read();
        if(!view.battle||!(coop_native_route::current_battle()==view.battle))return;
        if(state->mode==ARMED){
            if(!state->release&&entry_same190(now))return;
            InterlockedExchange(&entry_attempted,1);
            InterlockedExchange(&entry_pending,0);
            entry_scope190={};
            if(!state->release)state->acquisition_error=181;
            InterlockedExchange(&state->acquire,0);
            InterlockedCompareExchange(&state->mode,IDLE,ARMED);
        }
        // Only an idle flag is disposable. The active sender owns any
        // pending Stop / Release packet and its retry if the queue is full.
        if(state->mode==IDLE&&!state->acquire&&!state->stop)
            InterlockedCompareExchange(&state->release,0,1);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static bool network_actor_allowed(uintptr_t battle, uintptr_t native_unit) {
    unsigned local{}, owner{};
    if (!network_authority181::local_slot(battle, local) ||
        !network_authority181::holder(battle, native_unit, owner) || owner != local) return false;
    // Both camera entry and subsequent frames must be able to send for
    // this same seat. The legacy unpaired path uses the native unit grant.
    unsigned connection_slot{};
    if (network181::paired(battle) &&
        (!network_authority181::transport_slot(battle, connection_slot) || connection_slot != local)) return false;
    __try {
        const auto root = field<uintptr_t>(base, 0x1bc8180);
        if (!root || field<uintptr_t>(root, 0x110) != battle) return false;
        // Keep Shogun's own permission check as the final authority.
        using Permission = bool(__thiscall*)(void*, void*);
        return reinterpret_cast<Permission>(base + 0x11011c0)(reinterpret_cast<void*>(root + 0x10c),
                                                             reinterpret_cast<void*>(native_unit));
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Pin the session and local seat separately from the actor's camera lease.
static uintptr_t network_session181;
static unsigned network_slot181;
static bool network_joined181(uintptr_t env){return network181::paired(env);}
static bool network_play181(){
    const auto view=network181::read();
    return bool(view.world) && view.battle.session==network_session181 && network_slot181<coop181::seats;
}
static bool network_in_exchange181(){
    return state && state->lease_generation && unsigned(InterlockedCompareExchange(
        &network181::visible_lease,0,0))==state->lease_generation;
}
static bool network_pin181(uintptr_t battle,uintptr_t u){
    if(!network_actor_allowed(battle,u) || !network_authority181::local_slot(battle,network_slot181))return false;
    network_session181=field<uintptr_t>(battle,0x28248);
    return network_session181!=0;
}
static bool network_owner181(){
    const auto& id=possession_lease.identity;
    unsigned slot{};
    return possession_lease.active && id.environment && id.unit &&
           network_authority181::local_slot(id.environment,slot) && slot==network_slot181 &&
           network_session181==field<uintptr_t>(id.environment,0x28248) &&
           network_actor_allowed(id.environment,id.unit);
}
// The fallback native actor sender has only a plain-ground destination.
// A wall posting can survive on the formation, the actor or a peer's slot
// after combat clears the other references. Do not drive it to ground while
// the ordered simulation channel is negotiating or being torn down.
static bool network_ground_only181(const PossessionIdentity& id){
    if(!id.actor||!id.actor_id||!id.unit||id.mount||network_approach181::claimed(id.actor)||
       field<uintptr_t>(id.actor,0x10)||
       field<uintptr_t>(id.actor,0x18)||wall_subject97(id.actor)||
       protected_formation159(id.unit,id.actor))return false;
    if(!field<unsigned>(id.unit,0x384)&&!field<unsigned>(id.unit,0x2bc))return true;
    Proximity147 observation{};
    observation.unit=id.unit;observation.environment=id.environment;
    return !has_surface_members159(observation);
}
// Read the same short-lived F/A request as solo. A saturated command stream
// may retry within the original 250 ms, without extending the button press.
static void network_climb_input181(const PossessionIdentity& id,unsigned lease,uint64_t now,
                                  bool blocked,bool approaching){
    auto& request=climb_request199;
    AcquireSRWLockShared(&request.lock);
    const auto edge=request.generation;
    const auto at=request.tick;
    ReleaseSRWLockShared(&request.lock);
    const bool fresh=edge&&edge==lease&&now>=at&&now-at<=250;
    const bool available=!blocked&&!id.mount&&(approaching||
        (!state->aiming&&state->weapon_phase==WEAPON_IDLE&&field<unsigned>(id.actor,0x1f0)<18));
    if(approaching)climb_publish97(climb97::Approaching);
    else if(fresh||now>=climb_scan97){
        climb_scan97=now+100;
        Wall97 wall{};
        const bool close=available&&network_approach181::nearest(id.actor,state->yaw,wall);
        if(fresh&&!close)climb_feedback_until199=now+1200;
        climb_publish97(close?climb97::NearbyUp:now<climb_feedback_until199?climb97::Blocked:climb97::Off);
    }
    if(!edge)return;
    if(fresh&&available){
        const auto& sender=network181::sender;
        const auto view=network181::read();
        // Climb is shorter than Pose. A full queue can admit the button
        // while rejecting the heading that selects its wall. Keep the original
        // edge briefly in that case. A second press only cancels an active route.
        if(!approaching&&(!std::isfinite(state->yaw)||view.tick-sender.sent_pose>=5||
            (sender.last_flags&(coop181::Aim|coop181::HeldCharge))||
            std::abs(std::remainder(float(state->yaw),6.283185307f)-sender.yaw)>.01f))return;
        if(sender.generation!=lease||!sender.begun||!sender.have_pose||
           !network181::send(view,coop181::Kind::Climb))return;
    }
    AcquireSRWLockExclusive(&request.lock);
    if(edge==request.generation&&at==request.tick){request.generation=0;request.tick=0;}
    ReleaseSRWLockExclusive(&request.lock);
}
static void network_actor_unit_actions(uintptr_t camera) {
    if(commander76::exchange.state().formation && state->follow){
        InterlockedExchange(&state->follow,0);command_follow100.reset();
        command_mode100=command100::MoveMode::None;
    }
    process_orders(camera);
    // Initialize only local input and HUD state. The original mode command
    // performs the unit switch. No personal motion code runs on this thread.
    const auto generation=state->lease_generation;
    const auto kind=native_personal_kind(bow_record(unit));
    const bool personal=kind!=PersonalWeaponKind::Unsupported;
    const bool melee=field<unsigned char>(unit,0xead)!=0;
    const float remaining=field<float>(possessed,0x390);
    state->weapon_reload_remaining=std::isfinite(remaining)?std::max(0.f,remaining):1.f;
    equipment_generation81=generation;
    InterlockedExchange(&equipment_lease81,LONG(generation));
    InterlockedExchange(&equipment_personal152,personal?1:0);
    // Online control bypasses the solo equipment tick. Populate capability
    // here so Ctrl/B can reach the existing ordered Crouch bit on either seat.
    InterlockedExchange(&equipment_crouch_supported81,personal_kneel_supported194(kind)?1:0);
    InterlockedExchange(&equipment_ranged81,unit_projectile152(unit)?1:0);
    InterlockedExchange(&equipment_unit_melee134,melee?1:0);
    InterlockedExchange(&equipment_slot81,personal&&!melee?equipment81::Ranged:equipment81::Melee);
    InterlockedExchange(&equipment_personal_override214,personal&&state->aiming&&network_play181()?1:0);
    InterlockedExchange(&bow_family142,!personal?-1:kind==PersonalWeaponKind::Bow?1:0);
    const auto request=equipment_toggle134();
    equipment_mode_poll131(request,true);
    if(request.slot && equipment_mode_approved131(generation,request.slot))
        equipment_consume81(generation,request.slot,false);
    ability_process141(camera);
    publish_equipment81(true);
}

static void network_actor_frame(HWND window) {
    if (!state || window != input_window ||
        GetCurrentThreadId() != GetWindowThreadProcessId(window, nullptr)) return;
    bool done = false;
    __try {
        if(network181::online)network181::hello();
        if(!network_actor_active()){network_idle190(window,GetTickCount64());return;}
        const auto id = possession_lease.identity;
        const auto generation = possession_lease.generation;
        // A native mount/dismount creates a new physical generation. A
        // queued foot stop from the previous one cannot target the new body.
        if(network_actor_stream.moving && network_actor_stream.generation!=generation){
            network_actor_stream={};
            network_actor_steering={};
        }
        if(!state->release && !state->stop && possession_lease.active && id.actor &&
           network_owner181() && GetForegroundWindow()==window && network_play181()){
            // No local unit or actor action while the native camera is showing
            // a casualty, or the same human is changing to/from a horse.
            if(dead_view() || field<unsigned char>(id.actor,0xf0)==0){
                if(followed(possessed,false)&&dead_view())return;
            }else if(dismount_native_motion143() && followed(possessed,false))return;
        }
        if (!possession_lease.active || !id.actor || !network_owner181() ||
            ((id.mount || !id.actor_id) && !network_play181()) ||
            field<unsigned>(id.unit, 4) != id.unit_id || field<uintptr_t>(id.actor, 0x214) != id.unit ||
            field<uintptr_t>(id.actor, 0x28) != id.environment || field<uintptr_t>(id.actor, 0x20c) != id.config ||
            field<unsigned>(id.actor, 0x1c8) != id.actor_id || field<unsigned char>(id.actor, 0xf0) != 1) {
            done = true;
        } else if (state->release || state->stop || GetForegroundWindow() != window || !followed(possessed, false)) {
            // On a full native queue leave the release pending and retry on
            // the window thread. Never clear the shared task by a local write.
            done = network_actor_stream.update(id.environment, id.actor, generation, nullptr) &&
                   network181::release();
            if (!done) InterlockedExchange(&state->release, 1);
        } else {
            // Only the authorized local owner produces orders. These routines
            // publish local UI state and submit native formation/ability packets.
            const bool climbing=network_play181()&&!id.mount&&
                (wall_subject97(id.actor)||native_airborne_subject99(id.actor));
            const bool approaching=!climbing&&network_play181()&&network_approach181::personal(id.actor);
            if(climbing){
                climb_request199.clear();
                InterlockedExchange(&state->aiming,0);
                InterlockedExchange(&state->fire_request,0);
                climb_observe98(id.actor);
            }else if(approaching){
                InterlockedExchange(&state->aiming,0);
                InterlockedExchange(&state->fire_request,0);
            }else if(keyboard_wall98){
                InterlockedExchange(&native_air_active99,0);
                climb_publish97(climb97::Off);
            }
            const bool blocked = native_modal214() || network_in_exchange181();
            const auto now = GetTickCount64();
            if (!blocked && now >= network_unit_actions_next) {
                network_actor_unit_actions(id.camera);
                network_unit_actions_next = now + 16;
            }
            auto input=personal_travel_input91(unsigned(state->input) & network181::controls_mask,
                walk_only173(),id.mount!=0);
            if(network_play181()){
                if(network_actor_stream.moving &&
                   !network_actor_stream.update(id.environment,id.actor,generation,nullptr))return;
                network_actor_steering={};
                network181::outgoing(blocked||approaching,climbing?(unsigned(state->input)&(FORWARD|BACKWARD)):input,climbing);
                if(!climbing)network_climb_input181(id,generation,now,blocked,approaching);
                return;
            }
            if((input&RUN) && !reinterpret_cast<UnitRunAllowed>(base+0x15cb80)(reinterpret_cast<void*>(id.unit)))
                input&=~RUN;
            input&=FORWARD|BACKWARD|LEFT|RIGHT|RUN;
            const float yaw = state->yaw;
            const auto direction = std::isfinite(yaw) ? steering_view(input, yaw, 1, 1) : Intent{};
            if (blocked || !root_motion_subject(id.actor, false) || (!direction.x && !direction.z) ||
                !network_ground_only181(id)) {
                network_actor_stream.update(id.environment, id.actor, generation, nullptr);
                network_actor_steering = {};
            } else {
                const float actor_x = field<float>(id.actor, 0x48), actor_z = field<float>(id.actor, 0x50);
                // Original 350af0 installs the MOVE task; its base marks
                // completion at task+0x10 (actor+0x57c).
                const bool task_present = field<uintptr_t>(id.actor, 0x56c) == base + 0x15dd7ac &&
                                          field<unsigned char>(id.actor, 0x57c) == 0;
                unsigned tick{}, online{};
                uintptr_t battle{};
                if (!coop_trace_clock(tick, online, &battle) || !online || battle != id.environment) __leave;
                if (network_actor_steering.renew(input, yaw, actor_x, actor_z, task_present, now, tick)) {
                    network_actor_steering.begin_attempt(tick);
                    const float x = actor_x + direction.x * actor_orders::Steering::lead;
                    const float z = actor_z + direction.z * actor_orders::Steering::lead;
                    const float speed = field<float>(id.config, input & RUN ? 0x20 : 0x1c);
                    const auto result = network_actor_stream.move_on_ground(id.environment, id.common, id.actor,
                                                                          generation, x, z, speed);
                    if (coop_adapter_trace.on()) {
                        coop_trace::Event event{};
                        event.tick = tick;
                        event.kind = coop_trace::MovementOrder;
                        event.network = 1;
                        event.value[0] = id.actor_id;
                        event.value[1] = generation;
                        event.value[2] = input;
                        event.value[3] = unsigned(result);
                        event.value[4] = task_present;
                        event.value[5] = state->orders_sent;
                        coop_adapter_trace.write(event);
                    }
                    if (result == actor_orders::MoveResult::Sent) {
                        network_actor_steering.accepted(input, yaw, x, z, now);
                        state->order_error = 0;
                        ++state->orders_sent;
                    } else state->order_error = result == actor_orders::MoveResult::InvalidGround ? 192 : 193;
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&state->release, 1);
        state->order_error = 191;
    }
    if (done) {
        network_actor_stream = {};
        network_actor_steering = {};
        network_unit_actions_next = 0;
        InterlockedExchange(&state->release, 0);
        InterlockedExchange(&state->acquire, 0);
        relinquish();
    }
}
