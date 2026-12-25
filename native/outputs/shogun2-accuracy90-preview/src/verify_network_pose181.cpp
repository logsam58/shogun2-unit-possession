// Two isolated camera states exercise the same published simulation rows.
// Use the mapped game's animation player, stop and clock. The rig and frame
// event sink are fixture providers. No game, lobby or Steam session needed.
#define main command_test_for_pose181
#include "verify_native_commands100.cpp"
#undef main
#include "network_pose181.h"

namespace pose_test181 {
using P = NativeFixture100;
static unsigned event_count;
static unsigned reload_calls, nested_denials;
static bool in_reload;
static unsigned __fastcall identity(void* value, void*) {
    return field<unsigned>(reinterpret_cast<uintptr_t>(value)-0x10, 4);
}
static void __fastcall reload_provider(void* actor, void*) {
    ++reload_calls;
    if (in_reload) return;
    in_reload = true;
    if (network_pose181::reload_tick(reinterpret_cast<uintptr_t>(actor))) ++nested_denials;
    reinterpret_cast<RangedAction>(base+0x3e1a20)(actor);
    in_reload = false;
}
static bool __fastcall moving_event(void* actor, void*, void*, unsigned) {
    field<float>(reinterpret_cast<uintptr_t>(actor), 0xd8) += 1.f;
    field<unsigned short>(reinterpret_cast<uintptr_t>(actor), 0xe4) += 17;
    return true;
}
static uintptr_t record;
static uintptr_t __fastcall record_for_unit(void*, void*) { return record; }
static bool __fastcall events(void*, void*, void*, unsigned) { ++event_count; return false; }
static unsigned ai_draws{}, ai_releases{}, nested_releases{};
static bool in_release{};
static bool __fastcall busy(void*, void*) { return false; }
static void __fastcall draw(void*, void*) { ++ai_draws; }
static void __fastcall release(void* task, void*) {
    ++ai_releases;
    if (in_release) return;
    if (release_stage100 == 1) {
        in_release = true;
        weapon_release_hook(task, nullptr);
        ++nested_releases;
        in_release = false;
    }
    release100(task, nullptr);
}

static void shared_leader(P& fixture, coop181::Actor& row, uintptr_t owner) {
    const auto saved_actor = fixture.actor, saved_formation = fixture.actor_unit;
    const auto actor = row.person, u = row.formation, battle = network181::published.world.battle;
    const auto caller = base + 0x3a61db;
    const auto roster = reinterpret_cast<uintptr_t>(&actor);
    field<uintptr_t>(actor, 0) = base+0x15dbd68;
    field<unsigned char>(actor, 0xa1) = field<unsigned char>(actor, 0xa2) = 1;
    field<unsigned>(u, 0x384) = 1;
    field<uintptr_t>(u, 0x388) = roster;
    std::vector<unsigned char> group(0x700);
    auto squad = P::ptr(group);
    field<uintptr_t>(squad, 0) = base + 0x15bb21c;
    field<uintptr_t>(squad, 4) = battle;
    field<unsigned>(squad, 8) = 2;
    field<unsigned>(squad, 0x18) = 1;
    field<uintptr_t>(squad, 0x1c) = roster;
    field<uintptr_t>(squad, 0x510) = u;
    field<unsigned>(u, 0xb70) = 1;
    field<uintptr_t>(u, 0xb74) = reinterpret_cast<uintptr_t>(&squad);
    field<uintptr_t>(actor, 0x3b4) = squad;
    network_approach181::Route route{};
    route.cohort = network181::published.world.cohort;
    route.phase = network_approach181::Phase::Attached;
    route.serial = 4;
    auto& p = route.member;
    p.environment = battle;
    p.generation = row.lease.generation;
    p.actor = actor; p.actor_id = row.lease.actor;
    p.unit = u; p.unit_id = row.lease.unit;
    p.independent = squad;
    projectile_impact_victim = actor;
    require(projectile_leader109(actor, caller, true), "Camera or arbitrary native squad changed a leader hit");
    network_approach181::put(1, route);
    require(network_approach181::personal(actor) && !projectile_leader109(actor, caller, true),
            "Shared independent general must use the solo projectile rule");
    require(projectile_leader109(actor, caller+1, true) && !projectile_leader109(actor, caller, false),
            "Unrelated leader calls must remain native");
    projectile_impact_victim = P::ptr(fixture.peer);
    require(projectile_leader109(actor, caller, true), "Another victim inherited the general's rule");
    projectile_impact_victim = actor;
    ++row.lease.generation;
    require(projectile_leader109(actor, caller, true), "A previous camera lease changed a leader hit");
    --row.lease.generation;
    field<unsigned>(owner, 0x9c) = 0;
    require(projectile_leader109(actor, caller, true), "After delegation the old owner altered a leader hit");
    field<unsigned>(owner, 0x9c) = 1;
    field<unsigned>(squad, 0x18) = 0;
    require(projectile_leader109(actor, caller, true), "Empty subgroup altered a leader hit");
    network_approach181::put(1, {});
    projectile_impact_victim = 0;
    std::memcpy(fixture.actor.data(), saved_actor.data(), saved_actor.size());
    std::memcpy(fixture.actor_unit.data(), saved_formation.data(), saved_formation.size());
}

static unsigned changed, played;
static void __fastcall capture_change(void*, void*, unsigned mode, unsigned skip, unsigned attached) {
    changed = mode + (skip<<8) + (attached<<16);
}
static void __fastcall capture_play(void*, void*, unsigned clip, unsigned, unsigned, float) {
    played = clip;
}
static void readiness(P& fixture, coop181::Actor& row, unsigned tick) {
    auto& w = network181::published.world;
    w.tick = row.pose_tick = tick;
    row.flags = row.controls = 0;
    const bool rider = row.lease.mounted();
    const auto actor = row.person;
    const unsigned native = rider ? 29 : 8, ready = rider ? 30 : 10, ranged = rider ? 32 : 14;
    const unsigned clip = rider ? 758 : 124;
    const auto saved_change = original_change;
    const auto saved_play = original_play;
    original_change = reinterpret_cast<ChangeState>(&capture_change);
    original_play = reinterpret_cast<PlayAnimation>(&capture_play);
    auto mode = [&](unsigned value, unsigned expected, unsigned attached=0) {
        changed = ~0u;
        weapon_change_hook(reinterpret_cast<void*>(actor), nullptr, value, 1, attached);
        require(changed == (expected == ~0u ? expected : expected + 256 + (attached<<16)),
                "Shared melee-ready request or attachment");
    };
    auto play = [&](unsigned id, bool passed, unsigned attached=0) {
        played = ~0u;
        weapon_play_hook(reinterpret_cast<void*>(actor), nullptr, id, 0, attached, 1.f);
        require(played == (passed ? id : ~0u), "Melee interrupted a foreign or personal animation");
    };
    mode(native, ready);
    if (!rider) mode(9, 10);
    mode(0, 0); mode(4, 4); mode(native, native, 1);
    mode(rider ? 8 : 29, rider ? 8 : 29);
    mode(ranged, ~0u);
    play(clip, false); play(clip, true, 1);
    for (auto id : {123u, 141u, 752u, 769u, 779u, 786u}) play(id, true);
    require(!network_pose181::melee_ready(P::ptr(fixture.peer)) &&
            (!rider || !network_pose181::melee_ready(row.locomotion)), "Unowned or horse readiness");
    field<unsigned>(row.formation, 0xf7c) = 0;
    field<float>(row.formation, 0xf78) = 0.f;
    mode(native, ready);
    field<unsigned>(row.formation, 0xf7c) = 10;
    field<float>(row.formation, 0xf78) = 10.f;
    const auto item = record;
    record = 0; mode(native, native); record = item;
    field<uintptr_t>(actor, 0x688) = actor;
    mode(native, native); play(clip, true);
    field<uintptr_t>(actor, 0x688) = 0;
    field<unsigned char>(row.formation, 0xead) = 0;
    mode(native, native);
    field<unsigned char>(row.formation, 0xead) = 1;
    ++row.lease.actor; mode(native, native); --row.lease.actor;
    row.flags = coop181::Aim;
    mode(native, native); mode(ranged, ranged); play(clip, true);
    row.pose_tick = tick-13;
    mode(native, ready);
    row.flags = 0; row.pose_tick = tick;
    original_change = saved_change;
    original_play = saved_play;
}

static void volley(P& fixture, bool observer, coop181::Actor& row, uintptr_t owner) {
    const auto actor = row.person, peer = P::ptr(fixture.peer);
    alignas(4) unsigned char task[0xa0]{};
    auto& subject = field<uintptr_t>(reinterpret_cast<uintptr_t>(task), 4);
    original_draw = reinterpret_cast<RangedAction>(&draw);
    original_native_release = reinterpret_cast<RangedAction>(&release);
    original_ready_gate = original_task_reload_gate = original_finish_gate =
        original_ranged_position128 = reinterpret_cast<RangedGate>(&busy);
    ai_draws = ai_releases = nested_releases = 0;
    subject = actor;
    require(network_pose181::owns_ranged(actor) && !network_pose181::owns_ranged(peer),
            "Only the matched infantry actor suppresses AI firing");
    require(weapon_ready_gate(task, nullptr) && weapon_task_reload_gate(task, nullptr) &&
            weapon_finish_gate(task, nullptr) && ranged_position128(task, nullptr), "Personal AI waits");
    weapon_draw_hook(task, nullptr);
    require(!ai_draws && task[0x84] && task[0x6e], "Personal AI draw acknowledgement");
    task[0x6c] = task[0x6d] = task[0x6e] = 0;
    weapon_release_hook(task, nullptr);
    require(!ai_releases && task[0x6c] && task[0x6d] && task[0x6e], "Personal AI release acknowledgement");
    if (!observer) {
        network_session181 = network181::published.battle.session =
            field<uintptr_t>(field<uintptr_t>(row.person, 0x28), 0x28248);
        const auto camera = P::ptr(fixture.camera);
        state->heartbeat = GetTickCount64();
        command_reset100();
        process_orders(camera);
        for (auto mode : {command100::FireMode::OnCommand, command100::FireMode::Hold, command100::FireMode::AtWill}) {
            fixture.clear_queue();
            command_enqueue100(command100::Input::Fire);
            process_orders(camera);
            require(packets100.size() == 1 && command_fire_mode100 == LONG(mode), "Shared fire order cycle");
        }
        network_session181 = 0;
        fixture.clear_queue();
        command_enqueue100(command100::Input::Fire);
        process_orders(camera);
        require(packets100.size() == 1 && command_fire_mode100 == LONG(command100::FireMode::Hold),
                "Without negotiation retain two native modes");
    }
    subject = peer;
    require(!weapon_ready_gate(task, nullptr) && !weapon_task_reload_gate(task, nullptr) &&
            !weapon_finish_gate(task, nullptr) && !ranged_position128(task, nullptr), "AI neighbors keep native waits");
    row.volley = 20;
    row.shot_serial = 19;
    task[0x6c] = task[0x6d] = task[0x6e] = 0;
    require(!weapon_draw_gate(task, nullptr), "A shot before mode entry cannot start a volley");
    weapon_release_hook(task, nullptr);
    require(!ai_releases && task[0x6e], "Cannot release without a personal shot");
    row.shot_serial = 21;
    require(weapon_draw_gate(task, nullptr), "One personal shot unlocks the squad");
    task[0x6c] = task[0x6d] = task[0x6e] = 0;
    weapon_draw_hook(task, nullptr);
    require(ai_draws == 1, "Squad AI draw must forward");
    release_stage100 = 0;
    weapon_release_hook(task, nullptr);
    require(ai_releases == 1 && weapon_draw_gate(task, nullptr), "Pre-marker call cannot consume the shot");
    release_stage100 = 1;
    weapon_release_hook(task, nullptr);
    require(ai_releases == 2 && nested_releases == 1 && !weapon_draw_gate(task, nullptr), "First native marker");
    release_stage100 = 2;
    weapon_release_hook(task, nullptr);
    require(ai_releases == 3 && task[0x6e], "Second native marker completes one accepted shot");
    task[0x6c] = task[0x6d] = task[0x6e] = 0;
    weapon_draw_hook(task, nullptr);
    weapon_release_hook(task, nullptr);
    require(ai_releases == 3 && task[0x6e], "Task reuse did not inherit permission");
    row.shot_serial = 22;
    require(weapon_draw_gate(task, nullptr), "New shot opens another volley");
    row.volley = 23;
    require(!weapon_draw_gate(task, nullptr), "Rearming after a shot resets the gate");
    field<unsigned>(owner, 0x9c) = 0;
    require(weapon_draw_gate(task, nullptr) && !network_pose181::owns_ranged(actor), "Authority loss restores native AI");
    field<unsigned>(owner, 0x9c) = 1;
    row.volley = row.shot_serial = 0;
    require(weapon_draw_gate(task, nullptr), "Leaving Fire on Command restores AI readiness");
}

static unsigned exercise(P& fixture, bool observer) {
    const auto actor = P::ptr(fixture.actor), formation = P::ptr(fixture.actor_unit);
    const auto battle = P::ptr(fixture.env), common = P::ptr(fixture.common);
    std::vector<unsigned char> session(0x59700), held(0x68);
    const auto roster = P::ptr(session) + 0x58ef4, owner = roster + 0xf8;
    field<uintptr_t>(battle, 0x28248) = P::ptr(session);
    field<unsigned>(roster, 0x7c0) = 2;
    field<unsigned char>(roster, 0xf5) = field<unsigned char>(owner, 0xf5) = 6;
    field<unsigned>(owner, 0x98) = field<unsigned>(owner, 0x9c) = 1;
    field<uintptr_t>(owner, 0xa0) = P::ptr(held);
    field<uintptr_t>(P::ptr(held), 0x60) = formation;
    field<uintptr_t>(formation, 0x14) = battle;
    field<unsigned>(actor, 0x1c8) = 71;
    field<unsigned>(formation, 0xf7c) = 10;
    field<float>(formation, 0xf78) = 10.f;
    field<unsigned char>(formation, 0xead) = 1;
    field<unsigned>(common, 0x48) = 104;
    field<unsigned>(actor, 0x1f0) = 8;

    uintptr_t symbol = base + 0x8c2c0;
    field<uintptr_t>(formation, 0x10) = reinterpret_cast<uintptr_t>(&symbol);
    unsigned char item[0x100]{}, db[0x40]{}, asset[0x110]{};
    record = reinterpret_cast<uintptr_t>(item);
    field<unsigned>(record, 0) = 60;
    field<unsigned>(record, 0x60) = 100;
    field<float>(record, 0x6c) = 200.f;
    const auto table = reinterpret_cast<uintptr_t>(db);
    const auto metadata = reinterpret_cast<uintptr_t>(asset);
    uintptr_t slots[0x4a3]{}, clips[0x4a3][4]{};
    for (unsigned i : {90u, 106u, 109u, 124u, 125u, 126u, 127u, 128u, 129u, 130u, 132u, 133u, 134u, 138u,
                       141u, 501u, 589u, 750u, 755u, 758u, 0x485u, 0x486u, 0x48au}) {
        clips[i][0] = i;
        clips[i][1] = metadata;
        slots[i] = reinterpret_cast<uintptr_t>(clips[i]);
    }
    field<uintptr_t>(actor, 0x23c) = table;
    field<uintptr_t>(table, 0xc) = reinterpret_cast<uintptr_t>(slots);
    field<unsigned>(metadata, 0x64) = 3;
    auto& active = field<uintptr_t>(actor, 0x474);
    auto& id = field<unsigned>(actor, 0x1d4);
    auto& frame = field<unsigned>(actor, 0x1d8);
    auto& reload = field<float>(actor, 0x390);
    active = slots[90]; id = 90; frame = 0; reload = 0;
    original_play = reinterpret_cast<PlayAnimation>(base + 0x3e8b50);
    original_animation_stop82 = reinterpret_cast<RangedAction>(base + 0x3ca920);
    original_animation_events = reinterpret_cast<AnimationEvents>(&moving_event);
    original_reload_tick = reinterpret_cast<RangedAction>(&reload_provider);
    const auto clock = reinterpret_cast<RangedAction>(base + 0x3f0370);
    if (observer) {
        possession_lease.release();
        unit = environment = possessed = 0;
        state = nullptr;
        InterlockedExchange(&network_actor_lease, 0);
    } else {
        require(followed(actor, true), "Camera fixture lease");
        InterlockedExchange(&network_actor_lease, 1);
        state->aiming = 0;
        state->input = RUN;
    }

    auto& world = network181::published.world;
    world = {};
    world.cohort = observer ? 78 : 77;
    world.mask = 3;
    world.battle = battle;
    world.common = common;
    auto& row = world.players[1];
    row.person = row.locomotion = actor;
    row.formation = formation;
    row.lease = {71, 7, 12, 0, 1};
    network181::index_subjects189(world);
    InterlockedExchange(&network181::has_players, 1);
    world.tick = 1;
    shared_leader(fixture, row, owner);
    readiness(fixture, row, 1);
    volley(fixture, observer, row, owner);
    // The player can take over an AI bowman or musketeer midway through a
    // reload. No new AI task or personal shot is required to finish that timer.
    event_count = reload_calls = nested_denials = 0;
    row.shot_serial = row.shot_tick = 0;
    reload = .25f;
    for (unsigned step = 0; step < 3; ++step) {
        field<unsigned>(common, 0x50) = 31 + step;
        row.lease.refreshed = row.pose_tick = world.tick = 1 + step;
        row.flags = coop181::Aim;
        if (step == 1) weapon_reload_tick_hook(reinterpret_cast<void*>(actor), nullptr);
        network_pose181::after(actor);
        network_pose181::after(actor);
        require(reload_calls == step + 1 && nested_denials == reload_calls &&
                std::abs(reload - std::max(.25f - .1f*(step+1), 0.f)) < .0001f,
                "Shared first-shot reload must finish once per game tick");
        require(network_pose181::reload_tick(actor), "AI and integrator must share the inherited clock");
        if (reload > 0) require(active == slots[133], "Take over the native reload pose before the first shot");
    }
    require(!reload && active == slots[126], "First aim begins when the inherited reload expires");
    network_pose181::reset();
    active = slots[90]; id = 90; frame = 0;
    row.lease.refreshed = row.pose_tick = world.tick = 1;
    row.flags = 0;
    event_count = reload_calls = nested_denials = 0;
    unsigned checksum = 0;
    auto visit = [&](unsigned tick, unsigned flags, unsigned controls, unsigned expected) {
        row.pose_tick = world.tick = tick;
        field<unsigned>(common, 0x50) = tick + 41;
        row.flags = flags;
        row.controls = controls;
        if (tick == 6 || tick == 9) {
            weapon_reload_tick_hook(reinterpret_cast<void*>(actor), nullptr);
            require(network_pose181::reload_tick(actor), "AI timer call must share the reservation");
        }
        network_pose181::after(actor);
        if (tick >= 5 && tick <= 9)
            require(network_pose181::reload_tick(actor), "Repeated native timer call was not recognized");
        if (active != slots[expected] || (expected && id != expected))
            std::cerr << "Pose mismatch at " << tick << " got " << (active ? id : 0)
                      << " expected " << expected << '\n';
        require(active == slots[expected] && (!expected || id == expected), "Native pose choice");
        const auto snapshot = fixture.actor;
        network_pose181::after(actor);
        require(snapshot == fixture.actor, "Repeated motion callback replayed a clip");
        require(field<float>(formation, 0xf78) == 10.f && field<unsigned>(common, 0x48) == 104 &&
                field<unsigned>(actor, 0x1f0) == 8 && !field<unsigned>(actor, 0x394),
                "Pose changed combat, ammunition, RNG or posture");
        checksum = checksum * 31 + id + frame;
    };
    auto finish = [&]() {
        for (unsigned i = 0; i < 3; ++i) clock(reinterpret_cast<void*>(actor));
        require(!active, "Native clock completed the current clip");
    };
    // Both seats use the ordered flag, including the observer with no
    // camera or local possession. A stale unit kneel can yield to aim.
    visit(1, coop181::Crouch, 0, 106);
    frame = 1;
    visit(2, coop181::Crouch, 0, 106);
    require(frame == 1, "Stationary kneel restarted");
    visit(3, coop181::Crouch | coop181::AimWalk, LEFT, 0);
    active = slots[106]; id = 106; frame = 0;
    visit(4, coop181::Aim, 0, 126);
    active = slots[501]; id = 501;
    row.pose_tick = world.tick = 5; row.flags = coop181::Crouch;
    network_pose181::after(actor);
    require(active == slots[501] && id == 501, "Crouch displaced a foreign action");
    active = slots[106]; id = 90;
    row.pose_tick = world.tick = 6; row.flags = coop181::Aim;
    network_pose181::after(actor);
    require(active == slots[106] && id == 90, "Mismatched animation identity was stopped");
    network_pose181::reset();
    active = 0; id = frame = 0;
    visit(1, 0, FORWARD, 0);
    active = slots[90]; id = 90;
    visit(2, coop181::Aim, FORWARD, 126);
    clock(reinterpret_cast<void*>(actor));
    visit(3, coop181::Aim, FORWARD, 126);
    require(frame == 1, "Walking did not rewind raise");
    finish();
    visit(4, coop181::Aim, FORWARD, 124);
    row.shot_serial = 25; row.shot_tick = 5; reload = .35f;
    visit(5, coop181::Aim, FORWARD, 130);
    require(reload == .35f && !reload_calls, "No timer decrement before the first new tick");
    clock(reinterpret_cast<void*>(actor));
    visit(6, 0, FORWARD, 130);
    require(!network_pose181::melee_ready(actor), "Melee interrupted personal recoil");
    require(frame == 1 && network_pose181::owns_ranged(actor), "Personal reload remains protected");
    finish();
    visit(7, 0, FORWARD, 133);
    require(!network_pose181::melee_ready(actor), "Melee interrupted personal reload");
    clock(reinterpret_cast<void*>(actor));
    visit(8, 0, FORWARD, 133);
    require(frame == 1 && std::abs(reload-.05f) < .0001f, "One native reload update each tick");
    visit(9, 0, FORWARD, 0);
    require(reload == 0 && reload_calls == 4 && nested_denials == reload_calls, "Native timer completion and re-entry");
    visit(10, coop181::Aim | coop181::Crouch, 0, 129);
    require(!network_pose181::reload_tick(actor), "Expired shot hijacked subsequent native timer");
    finish();
    visit(11, coop181::Aim | coop181::Crouch, 0, 127);
    visit(12, coop181::Crouch, 0, 128);
    finish();
    row.cheer_serial = 28; row.cheer_tick = 13;
    visit(13, 0, 0, 0x485);
    require(network_pose181::cheer_event(actor, active) &&
            !network_pose181::cheer_event(actor, slots[0x486]), "Only the mirrored cheer owns root correction");
    require(weapon_animation_events_hook(reinterpret_cast<void*>(actor), nullptr, reinterpret_cast<void*>(active), 1) &&
            !field<float>(actor, 0xd8) && !field<unsigned short>(actor, 0xe4), "Cheer root motion escaped");
    visit(14, 0, FORWARD, 0);
    require(!network_pose181::cheer_event(actor, slots[0x485]), "Canceled cheer still active");
    active = slots[501]; id = 501;
    visit(15, coop181::Aim, FORWARD, 501);
    active = slots[141]; id = 141;
    field<uintptr_t>(actor, 0x688) = actor;
    visit(16, coop181::Aim, FORWARD, 141);
    field<uintptr_t>(actor, 0x688) = 0;
    field<uintptr_t>(actor, 0x18) = actor;
    visit(17, coop181::Aim, FORWARD, 141);
    field<uintptr_t>(actor, 0x18) = 0;
    row.lease.generation++;
    visit(18, 0, 0, 141);
    row.shot_serial++; row.cheer_serial++;
    visit(19, 0, 0, 141);
    row.lease.mount = 60;
    visit(20, coop181::Aim, FORWARD, 141);
    row.lease.mount = 0;
    field<unsigned>(owner, 0x9c) = 0;
    row.shot_serial++; row.shot_tick = 21; reload = .35f;
    visit(21, coop181::Aim, FORWARD, 141);
    require(!network_pose181::reload_tick(actor) && reload == .35f, "Lost ownership must stop personal reload");
    field<unsigned>(owner, 0x9c) = 1;
    InterlockedExchange(&network181::has_players, 0);
    visit(22, coop181::Aim, FORWARD, 141);
    // Three frames each for raise, fire, kneeling raise and lower. Reload
    // advances once before the engine publishes its completed timer.
    require(event_count == 4*3 + 1, "Unexpected native animation event count");

    // Horse integration owns movement. The rider has a separate native
    // animation clock and is the sole recipient of the reload timer.
    std::vector<unsigned char> horse(0x710);
    const auto mount = P::ptr(horse);
    uintptr_t passenger = actor;
    field<uintptr_t>(mount, 0) = base+0x15e8524;
    field<unsigned>(mount, 0x1c8) = 60;
    field<uintptr_t>(mount, 0x28) = battle;
    field<uintptr_t>(mount, 0x214) = formation;
    field<uintptr_t>(mount, 0x20c) = field<uintptr_t>(formation, 0xf9c);
    field<unsigned char>(mount, 0xf0) = field<unsigned char>(mount, 0xa1) = 1;
    field<unsigned>(mount, 0x6cc) = 1;
    field<uintptr_t>(mount, 0x6d0) = reinterpret_cast<uintptr_t>(&passenger);
    const auto untouched = horse;
    field<uintptr_t>(actor, 0x210) = mount;
    field<unsigned>(actor, 0x1f0) = 29;
    unsigned char rider_asset[0x110]{};
    const auto rider_info = reinterpret_cast<uintptr_t>(rider_asset);
    clips[758][1] = rider_info;
    field<unsigned>(rider_info, 0x64) = 6;
    field<float>(rider_info, 0x90) = .5f;
    field<unsigned char>(rider_info, 0x94) = 1;
    original_animation_clock = clock;
    active = slots[589]; id = 589; reload = 0; frame = 0;
    ++row.lease.generation;
    row.locomotion = mount;
    row.lease.mount = 60;
    row.lease.refreshed = 23;
    row.shot_serial = row.cheer_serial = 0;
    network181::index_subjects189(world);
    InterlockedExchange(&network181::has_players, 1);
    auto ride = [&](unsigned tick, unsigned flags, unsigned expected) {
        row.pose_tick = world.tick = tick;
        row.controls = 0;
        row.flags = flags;
        field<unsigned>(common, 0x50) = 41+tick;
        network_pose181::after(mount);
        const auto once = fixture.actor;
        network_pose181::after(actor);
        require(once == fixture.actor && untouched == horse, "Rider update mutated horse or ran twice");
        if (active != slots[expected]) std::cerr << "Rider tick " << tick << " got " << (active?id:0)
                                               << " expected " << expected << '\n';
        require(active == slots[expected] && (!expected || id == expected), "Native rider pose choice");
        checksum = checksum*31 + id + frame;
    };
    readiness(fixture, row, 23);
    ride(23, coop181::Aim, 758);
    require(network_pose181::render_pose(actor,row.lease.generation).drawing &&
            !network_pose181::render_pose(actor,row.lease.generation).held,
            "The native rider raise must precede the held socket");
    require(network_pose181::owns_ranged(mount) && network_pose181::owns_ranged(actor),
            "One controlled shooter under both task principals");
    for (unsigned i = 0; i < 3; ++i) weapon_animation_clock_hook(reinterpret_cast<void*>(actor), nullptr);
    require(frame == 3 && ranged181::drawn(actor), "Reached pre-release marker");
    const auto held_events = event_count;
    ride(24, coop181::Aim, 758);
    const auto rig = network_pose181::render_pose(actor,row.lease.generation);
    require(rig.held && rig.drawing && !rig.released && rig.draw == 23+41 &&
            !network_pose181::render_pose(mount,row.lease.generation).held &&
            !network_pose181::render_pose(actor,row.lease.generation+1).held,
            "Only the current rider lease can present the shared held palette");
    for (unsigned i = 0; i < 12; ++i) weapon_animation_clock_hook(reinterpret_cast<void*>(actor), nullptr);
    require(frame == 3 && held_events == event_count &&
            !weapon_animation_events_hook(reinterpret_cast<void*>(actor), nullptr,
                                          reinterpret_cast<void*>(active), frame), "Held frame replayed movement");
    row.shot_serial = 33;
    row.shot_tick = 25;
    reload = 1.7f;
    for (unsigned tick = 25; tick <= 27; ++tick) {
        ride(tick, coop181::Aim, 758);
        require(frame == tick-22 && !network_pose181::hold_rider(actor, active), "Shot continues the same draw");
        weapon_animation_clock_hook(reinterpret_cast<void*>(actor), nullptr);
    }
    require(!active && event_count == held_events + 3, "One native rider release");
    ride(28, 0, 755);
    require(network_pose181::render_pose(actor,row.lease.generation).reloading,
            "Ambient aim cannot override personal reload");
    require(!network_pose181::reload_tick(mount), "Rider timer leaked to mount");
    reload = 0;
    ride(29, 0, 0);
    ride(30, coop181::Aim, 758);
    require(network_pose181::render_pose(actor,row.lease.generation).draw != rig.draw,
            "Reacquisition retained a prior palette");
    ride(31, 0, 750);
    finish();
    row.cheer_serial = 52; row.cheer_tick = 32;
    ride(32, 0, 0x48a);
    require(network_pose181::cheer_event(actor, active) &&
            !network_pose181::cheer_event(mount, active), "Mounted cheer root belongs to rider");
    passenger = 0;
    require(!network_pose181::owns_ranged(actor) && !network_pose181::owns_ranged(mount),
            "Lost mount link restores native control");
    field<uintptr_t>(actor, 0x210) = 0;
    active = 0;
    InterlockedExchange(&network181::has_players, 0);
    return checksum;
}
} // namespace pose_test181

int main() {
    SetUnhandledExceptionFilter(&fault100);
    try {
        NativeFixture100 fixture;
        DWORD before{}, ignored{};
        require(VirtualProtect(fixture.image, 0x1580000, PAGE_EXECUTE_READWRITE, &before) != 0,
                "Fixture provider scope");
        fixture.jump(0x14ad40, reinterpret_cast<void*>(&pose_test181::record_for_unit));
        fixture.jump(0x3f03d0, reinterpret_cast<void*>(&pose_test181::events));
        fixture.jump(0x8c2c0, reinterpret_cast<void*>(&pose_test181::identity));
        require(VirtualProtect(fixture.image, 0x1580000, before, &ignored) != 0, "Fixture restore");
        FlushInstructionCache(GetCurrentProcess(), fixture.image, 0x1580000);
        const auto owner = pose_test181::exercise(fixture, false);
        const auto observer = pose_test181::exercise(fixture, true);
        require(owner == observer, "Owner and observer used different pose clocks");
        std::cout << "PASS shared leader impacts, melee readiness, AI fire gates, volleys, infantry and mounted poses, 32 ticks per side, digest " << owner << '\n';
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "FAIL " << ex.what() << '\n';
        return 1;
    }
}
