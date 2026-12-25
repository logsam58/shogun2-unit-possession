#pragma once
#include <xmmintrin.h>

// Both peers call apply on the same ordered, authenticated lease event. The
// outer command ledger owns replay protection, gift revocation and serials.
// Only intent/current run on the owner's window thread.
namespace ranged181 {
constexpr unsigned words = 8;
struct Shot {
    uint32_t index;
    float direction[3], offset[3], power;
};
struct Mount {
    unsigned id{};
    bool active{};
};
static_assert(sizeof(Shot) == words * sizeof(uint32_t), "Fixed shot payload");

static bool valid(const Shot& shot, PersonalWeaponKind kind) {
    if (kind != PersonalWeaponKind::Bow && kind != PersonalWeaponKind::Firearm &&
        kind != PersonalWeaponKind::Thrown) return false;
    if (shot.index >= 4096 || !std::isfinite(shot.power) || shot.power < .35f || shot.power > 1.f ||
        (kind != PersonalWeaponKind::Bow && shot.power != 1.f)) return false;
    float norm = 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (!std::isfinite(shot.direction[i]) || std::abs(shot.direction[i]) > 1.001f ||
            !std::isfinite(shot.offset[i]) || std::abs(shot.offset[i]) > 3.f) return false;
        norm += shot.direction[i] * shot.direction[i];
    }
    return std::abs(norm - 1.f) <= .001f && std::abs(shot.direction[1]) < .99999f && shot.offset[1] > 0 &&
           shot.offset[0]*shot.offset[0] + shot.offset[2]*shot.offset[2] <= 2.25f;
}

// Use the same weapon selection as bow_record, without consulting the local
// camera or the global possessed/unit. The AI draw gate also needs this
// identity while the personal reload timer is running.
static uintptr_t equipped(uintptr_t actor, uintptr_t formation) {
    uintptr_t record{};
    if (actor152::individual(base, field<uintptr_t>(actor, 0))) {
        const auto actions = field<uintptr_t>(actor, 0x23c);
        const auto root = actions ? field<uintptr_t>(actions, 0) : 0;
        const auto definitions = root ? field<uintptr_t>(root, 0x28) : 0;
        if (!definitions || !field<unsigned>(definitions, 0xc44)) return 0;
        record = field<uintptr_t>(actor, 0x6cc);
    }
    if (!record) record = unit_projectile152(formation, true);
    const auto kind = native_personal_kind(record);
    return kind == PersonalWeaponKind::Unsupported ? 0 : record;
}

// A surface under the soldier (+10), including a deployed wall position,
// is valid. A climb pipe (+18), crest, jump or mount transition is not.
static bool platform(uintptr_t battle, uintptr_t actor, uintptr_t formation, Mount ride) {
    const auto mount = field<uintptr_t>(actor, 0x210);
    if (network_mount_transition181(actor, formation, battle) || network_approach181::personal(actor) ||
        field<uintptr_t>(actor, 0x18) ||
        field<unsigned char>(actor, 0xf0) != 1 || !field<uintptr_t>(actor, 0x20c) ||
        !personal_weapon_mode(field<unsigned>(actor, 0x1f0), ride.active) ||
        field<uintptr_t>(actor, 0x688) || native_recovery103(actor) || charge_native_task146(actor)) return false;
    if (!ride.active) return !mount && root_motion_subject(actor, false) && !wall_subject97(actor) &&
                          !native_airborne_subject99(actor);
    return network_mount_link181(mount, actor, formation, battle, ride.id) && root_motion_subject(mount, false) &&
           !native_mounted_jump140(mount) && !native_recovery103(mount) &&
           !field<uintptr_t>(mount, 0x688) && !charge_native_task146(mount);
}

// Same authored release marker as 3d2ef0 and start_mounted_draw. Holding
// immediately before it leaves room to resume the native clip on release.
static bool rider_marker(uintptr_t actor, unsigned& hold) {
    const auto db = field<uintptr_t>(actor, 0x23c);
    const auto clips = db ? field<uintptr_t>(db, 0xc) : 0;
    const auto clip = clips ? field<uintptr_t>(clips, MOUNTED_FORWARD_LEVEL * 4) : 0;
    if (!clip || field<unsigned>(clip, 0) != MOUNTED_FORWARD_LEVEL) return false;
    const auto asset = field<uintptr_t>(clip, 4);
    if (!asset || field<unsigned char>(asset, 0x94) != 1) return false;
    const auto frames = field<unsigned>(asset, 0x64);
    const float marker = field<float>(asset, 0x90), step = field<float>(base, 0x15b2448);
    if (frames < 4 || frames > 30000 || !std::isfinite(marker) || !std::isfinite(step) ||
        step < .001f || step > .2f || marker < step*3 || marker > 30.f) return false;
    const auto sse = _mm_getcsr();
    _mm_setcsr(0x1f80);
    hold = unsigned(std::ceil(marker/step))-2;
    _mm_setcsr(sse);
    return hold < frames-1;
}
static bool drawn(uintptr_t actor, bool released = false) {
    unsigned hold{};
    const auto clip = field<uintptr_t>(actor, 0x474);
    return clip && field<unsigned>(actor, 0x1d4) == MOUNTED_FORWARD_LEVEL &&
           rider_marker(actor, hold) &&
           field<uintptr_t>(field<uintptr_t>(field<uintptr_t>(actor, 0x23c), 0xc), MOUNTED_FORWARD_LEVEL*4) == clip &&
           (released ? field<unsigned>(actor, 0x1d8) >= hold+2 : field<unsigned>(actor, 0x1d8) == hold);
}

// A unit fighting elsewhere may still have a free marksman.
// Only that soldier's own engagement blocks the shot.
static uintptr_t record_for(uintptr_t battle, uintptr_t actor, uintptr_t formation, Mount ride = {}) {
    if (!actor || !formation || !native_battle_has_network(battle) ||
        field<unsigned char>(battle, 0x28254) || field<uintptr_t>(formation, 0x14) != battle ||
        !field<unsigned>(formation, 4) || !field<uintptr_t>(formation, 0x10) ||
        field<uintptr_t>(actor, 0x214) != formation ||
        field<uintptr_t>(actor, 0x28) != battle ||
        !actor152::human(base, field<uintptr_t>(actor, 0)) ||
        !platform(battle, actor, formation, ride)) return 0;
    const float ammo = field<float>(formation, 0xf78), reload = field<float>(actor, 0x390);
    if (!std::isfinite(ammo) || ammo < 1 || !std::isfinite(reload) || reload > 0) return 0;
    return equipped(actor, formation);
}

static bool lookup(uintptr_t battle, uintptr_t record, uint32_t& index) {
    const auto db = database(battle);
    if (!record || !db) return false;
    const unsigned size = field<unsigned>(db, 8);
    const auto rows = field<uintptr_t>(db, 0xc);
    if (!size || size > 4096 || !rows) return false;
    for (unsigned i = 0; i < size; ++i) {
        if (field<uintptr_t>(rows, i*4) == record) { index = i; return true; }
    }
    return false;
}

static uintptr_t local_record() {
    if (!state || !enabled || !network_actor_active() || state->stop || state->release ||
        state->mode != POSSESSED || !state->aiming || state->fire_ticket || state->weapon_phase ||
        command_placing100 || equipment_ammo_inflight81 || dead_view() || network_in_exchange181() ||
        !possession_lease.active || state->lease_generation != possession_lease.generation ||
        state->actor_id != possession_lease.identity.actor_id || state->unit_id != possession_lease.identity.unit_id ||
        possessed != possession_lease.identity.actor || unit != possession_lease.identity.unit ||
        environment != possession_lease.identity.environment ||
        GetCurrentThreadId() != state->window_thread || !followed(possessed, false, false)) return 0;
    // followed() validates the camera, roster and exact primary unit. Only
    // formation orders need the other RTS selection lists to be empty. The
    // window and writer independently check the seat and native unit grant.
    // Use the same effective gait as the ordered pose. Holding Shift during
    // aim produces a walk. A real RUN pose is still rejected on delivery.
    if (personal_travel_input91(unsigned(state->input), walk_only173(),
                                possession_lease.identity.mount != 0) & RUN) return 0;
    const float step = field<float>(base, 0x15b2448);
    if (!std::isfinite(step) || step < .001f || step > .2f) return 0;
    return record_for(environment, possessed, unit,
                      {possession_lease.identity.mount_id, possession_lease.identity.mount != 0});
}

// Revalidate an unsent queue retry. Its caller retains the original owner
// identity, generation and age and retires it on a change of lease or focus.
static bool current(const uint32_t* data) {
    __try {
        if (!data) return false;
        const auto record = local_record();
        if (!record) return false;
        Shot shot{};
        std::memcpy(&shot, data, sizeof shot);
        uint32_t index{};
        return (!possession_lease.identity.mount || drawn(possessed)) &&
               valid(shot, native_personal_kind(record)) && lookup(environment, record, index) &&
               index == shot.index;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The owner is the only peer with the actual rendered Weapon3 attachment.
// Encode its small actor-relative offset using the same words as the eye
// fallback. Never consult any renderer, camera, view or holder on receipt.
static bool socket(PersonalWeaponKind kind, bool mounted, float* origin) {
    const auto actor = possessed;
    const auto id = field<unsigned>(actor, 0x1d4);
    const auto clips = field<uintptr_t>(field<uintptr_t>(actor, 0x23c), 0xc);
    if (!clips) return false;
    const bool held = (mounted ? id == MOUNTED_FORWARD_LEVEL : id == 124 || id == 127) &&
        field<uintptr_t>(actor, 0x474) && field<uintptr_t>(actor, 0x474) == field<uintptr_t>(clips, id*4);
    float point[3]{};
    const bool bow = kind == PersonalWeaponKind::Bow;
    const bool attachment = !third_person152 && held && bow && posed_arrow_origin(point);
    if (!attachment) {
        const unsigned clip = mounted ? MOUNTED_FORWARD_LEVEL : id==127 && valid_weapon_clip(actor,132) ? 132 : 130;
        if (!valid_weapon_clip(actor, clip)) return false;
        const auto asset = field<uintptr_t>(field<uintptr_t>(clips, clip*4), 4);
        const bool marked = field<unsigned char>(asset, 0x104) == 1;
        if (marked) {
            reinterpret_cast<WeaponOrigin>(base+0x3e0b10)(reinterpret_cast<void*>(actor), point, clip, 0);
        } else {
            if (!held || third_person152 || !mounted || bow) return false;
            // Only a captured carbine socket can supply a complete world
            // point without a valid native marker to transform.
            point[0] = point[1] = point[2] = NAN;
        }
        if (!third_person152 && held && !bow) pose_manual_origin(point);
    }
    float offset[3]{};
    for (unsigned i=0; i<3; ++i) {
        offset[i] = point[i]-field<float>(actor,0x48+4*i);
        if (!std::isfinite(offset[i]) || std::abs(offset[i]) > 3.f) return false;
    }
    if (offset[1] <= 0 || offset[0]*offset[0]+offset[2]*offset[2] > 2.25f) return false;
    std::memcpy(origin, point, sizeof point);
    return true;
}

// Owner window only. Never turn an old camera sample into an aim direction.
// Hold the existing request (including its original draw duration) for at
// most one camera freshness interval while the renderer catches up.
struct ViewWait {
    bow142::Key key{};
    uintptr_t actor{}, record{};
    uint64_t serial{}, started{};
};
static ViewWait waiting_view;
static bool intent(uint32_t* out) {
    if (!out || !state || !network_actor_active() ||
        GetCurrentThreadId() != state->window_thread) return false;
    const auto prior = waiting_view;
    waiting_view = {};
    if (!state->fire_request) return false;
    const auto release = pending_release171();
    __try {
        const auto record = local_record();
        const auto now = GetTickCount64();
        const bool waiting = prior.record && prior.serial == release.serial;
        if (!record || (waiting && (prior.record != record || prior.actor != possessed ||
            !bow142::same(prior.key, bow_key142()) || now - prior.started > 250))) {
            take_request171(release);
            return false;
        }
        const bool mounted = possession_lease.identity.mount != 0;
        if (mounted && !drawn(possessed)) {
            unsigned hold{};
            if (waiting || !rider_marker(possessed, hold)) take_request171(release);
            return false;
        }
        ViewRay ray{};
        ModelEye eye{};
        bool retry{};
        const bool view = read_aim_frame(ray, false, &retry);
        // view_camera152 publishes its final shoulder position to the owned
        // eye channel. Keep that camera's crosshair, but take the fallback
        // launch point from the soldier's native eye before the camera boom.
        const bool model = read_model_eye(third_person152 ? native_eye_channel78 : owned_eye_channel, eye);
        if ((!view && !retry) || (model && !leased_model_eye(eye))) {
            take_request171(release);
            return false;
        }
        if (!view || !model || GetTickCount64() - eye.tick > 250) {
            waiting_view = waiting ? prior : ViewWait{bow_key142(), possessed, record, release.serial, now};
            return false;
        }
        if (!take_request171(release)) return false;
        const auto kind = native_personal_kind(record);
        Shot shot{};
        if (!lookup(environment, record, shot.index)) return false;
        if (kind == PersonalWeaponKind::Bow) {
            if (!release.serial || !bow142::same(release.key, bow_key142()) ||
                !std::isfinite(release.seconds) || release.seconds < 0 || release.seconds > 60) return false;
            const auto timing = bow_timing142(mounted);
            if (!timing.untimed && !(timing.duration > 0)) return false;
            shot.power = timing.untimed ? 1.f : bow142::factor(release.seconds, timing.duration);
        } else {
            if ((kind != PersonalWeaponKind::Firearm && kind != PersonalWeaponKind::Thrown) ||
                release.serial) return false;
            shot.power = 1.f;
        }

        // Aim at the center of the final camera. Keep the origin on the
        // soldier even with a long third-person boom or delayed delivery.
        float sight[3]{}, origin[3]{};
        crosshair_target(ray, sight, 6000.f);
        const bool from_socket = socket(kind, mounted, origin);
        for (unsigned i = 0; i < 3; ++i) {
            if (!from_socket) origin[i] = eye.eye.view[i] + .4f * ray.direction[i];
            shot.offset[i] = origin[i] - field<float>(possessed, 0x48 + 4*i);
        }
        ViewRay launch_ray{};
        if (!camera_ray(origin, sight, launch_ray)) return false;
        std::memcpy(shot.direction, launch_ray.direction, sizeof shot.direction);
        if (!valid(shot, kind)) return false;
        std::memcpy(out, &shot, sizeof shot);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Native 420050 checks facing and uses the caller's x87/SSE rounding modes.
// Normalize only around this synchronous transaction and restore on all exits.
static unsigned short x87_control() {
    unsigned short control{};
    __asm fnstcw control
    return control;
}
static void set_x87_control(unsigned short control) {
    __asm fldcw control
}

struct Fired {
    uintptr_t common{}, pool{};
    unsigned first{};
    bool bow{};
    uintptr_t record{};
    accuracy90::Envelope accuracy{};
    float before{}, after{}, origin[3]{}, velocity[3]{}, delta{};
};

static bool release_shot(uintptr_t battle, uintptr_t actor, uintptr_t formation, Mount mount,
                         const Shot& shot, Fired& fired) {
    const auto record = record_for(battle, actor, formation, mount);
    if (!record || !valid(shot, native_personal_kind(record))) return false;
    if (mount.active) {
        const auto horse = field<uintptr_t>(actor, 0x210);
        const float yaw = std::atan2(shot.direction[0], shot.direction[2]);
        const float angle = mountedlook85::relative(yaw, field<unsigned short>(horse, 0x64));
        if (!drawn(actor, true) || std::abs(angle) > mountedlook85::half_arc + .01f) return false;
    }
    uint32_t index{};
    if (!lookup(battle, record, index) || index != shot.index) return false;
    const auto common = field<uintptr_t>(battle, 8);
    if (!common || field<uintptr_t>(common, 0) != battle) return false;
    const auto accuracy = field<uintptr_t>(common, 0x9c), pool = field<uintptr_t>(common, 0xe8);
    const auto events = field<uintptr_t>(common, 0x98);
    if (!accuracy || !pool || !events ||
        field<uintptr_t>(accuracy, 0) != battle || field<uintptr_t>(pool, 0) != battle) return false;
    // Registration emits its native event. The last-round branch of 1a9290
    // also dereferences the squad and ammo listener *after* debiting the unit.
    const auto launched = field<uintptr_t>(events, 0x114);
    if (!launched || !field<uintptr_t>(launched, 8)) return false;
    // These are unconditional native dependencies of 4324f0 (difficulty),
    // 43d250 (control) and 3c86e0 (current reload modifiers).
    const auto abilities = field<uintptr_t>(formation, 0xed4);
    if (!field<uintptr_t>(formation, 0x2a4) || !field<uintptr_t>(formation, 0xb9c) ||
        !abilities || !field<uintptr_t>(abilities, 4)) return false;
    const auto before = field<float>(formation, 0xf78);
    if (before < 2.f) {
        const auto spent = field<uintptr_t>(events, 0x674);
        if (!spent || !field<uintptr_t>(spent, 8)) return false;
    }
    const unsigned pellets = field<unsigned>(record, 0x4c);
    const unsigned magazine = revolver_record65(record) ? 6u : field<unsigned>(record, 0xa0);
    const float speed = field<float>(record, 0x6c), damage = field<float>(formation, 0x164);
    const float aux = field<float>(formation, 0x170);
    if (!field<uintptr_t>(record, 0x24) || !pellets || pellets > 128 || !magazine || magazine > 1024 ||
        !std::isfinite(speed) || speed <= 0 || speed > 10000 || !std::isfinite(damage) || !std::isfinite(aux)) return false;
    float origin[3]{}, sight[3]{};
    for (unsigned i = 0; i < 3; ++i) {
        origin[i] = field<float>(actor, 0x48 + 4*i) + shot.offset[i];
        sight[i] = origin[i] + 6000.f * shot.direction[i];
        if (!std::isfinite(origin[i]) || std::abs(origin[i]) > 100000 || std::abs(sight[i]) > 100000) return false;
    }
    alignas(16) unsigned char parameters[0x48]{}, launch[0x80]{};
    reinterpret_cast<Parameters>(base + 0x40ebe0)(parameters, origin, mountedshot87::native_arc(mount.active),
        reinterpret_cast<void*>(actor), damage, aux, nullptr, nullptr, nullptr);
    parameters[0x44] = personal_direct_projectile(record) ? 1 : 0;
    reinterpret_cast<Launch>(base + 0x40e9d0)(launch, reinterpret_cast<void*>(common),
        reinterpret_cast<void*>(record), parameters, speed * shot.power);
    if (!reinterpret_cast<Ballistic>(base + 0x420050)(launch, sight)) return false;
    for (unsigned offset : {0x50u, 0x54u, 0x58u, 0x6cu})
        if (!std::isfinite(field<float>(reinterpret_cast<uintptr_t>(launch), offset))) return false;
    accuracy90::Envelope envelope{};
    if (!measure_accuracy90(actor, common, record, launch, envelope)) return false;
    using ReloadDuration = float(__thiscall*)(void*, void*);
    const auto duration = reinterpret_cast<ReloadDuration>(base + 0x3c86e0)(
        reinterpret_cast<void*>(actor), reinterpret_cast<void*>(record));
    if (!std::isfinite(duration) || duration < 0 || duration > 300) return false;
    float solved[3]{};
    std::memcpy(solved, launch + 0x50, sizeof solved);

    // Match the solo mod's solve-before-debit transaction. No camera, input,
    // wall-clock or possession lookup from this point, including on the host.
    if (!reinterpret_cast<Consume>(base + 0x1a9290)(reinterpret_cast<void*>(formation))) return false;
    manual_accuracy(reinterpret_cast<void*>(accuracy), launch, envelope.half_angle);
    fired = {common, pool, field<unsigned>(pool, 0x10), is_bow_projectile(record), record, envelope, before};
    std::memcpy(fired.origin, origin, sizeof origin);
    std::memcpy(fired.velocity, launch + 0x50, sizeof fired.velocity);
    for (unsigned i = 0; i < 3; ++i)
        fired.delta = std::max(fired.delta, std::abs(fired.velocity[i]-solved[i]));
    reinterpret_cast<Register>(base + 0x41c760)(reinterpret_cast<void*>(pool), launch);
    schedule_personal_reload65(reinterpret_cast<NativeReloadSchedule65>(base + 0x3ea970),
                               actor, record, duration);
    fired.after = field<float>(formation, 0xf78);
    return true;
}

// Presentation is a local observer only, after all simulation calls finish.
// A late echo cannot attach to a new camera lease on the same person.
static void observe(uintptr_t actor, uintptr_t formation, unsigned lease, const Fired& fired) {
    if (!lease || !network_actor_active() || actor != possessed || formation != unit) return;
    __try {
        PossessionIdentity shot{};
        if (lease != possession_lease.generation || !friendly_owned109(shot) ||
            shot.common != fired.common || shot.actor != actor || shot.unit != formation) return;
        state->shot_thread = GetCurrentThreadId();
        state->ammo_before = fired.before;
        state->ammo_after = fired.after;
        state->direct_fire = personal_direct_projectile(fired.record);
        state->spread_removed = manual_spread_removed;
        state->conical_shots = static_cast<unsigned>(cone_shot_total);
        state->cone_errors = static_cast<unsigned>(cone_error_total);
        state->cone_half_angle = cone_metrics.half_angle;
        state->native_spread_horizontal = cone_metrics.horizontal;
        state->native_spread_vertical = cone_metrics.vertical;
        state->launch_delta = fired.delta;
        for (unsigned i = 0; i < 3; ++i) {
            state->shot_origin[i] = fired.origin[i];
            state->shot_velocity[i] = fired.velocity[i];
        }
        ++state->shots_spawned;
        state->shot_error = 0;
        publish_accuracy90(&fired.accuracy, fired.record, 0, lease);
        unsigned arrow = arrowcam107::no_projectile;
        friendly_tag109(fired.pool, fired.first, shot, lease, fired.bow ? &arrow : nullptr);
        if (arrow != arrowcam107::no_projectile)
            arrow_capture107(fired.common, fired.pool, arrow, lease);
    } __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&friendly_errors109); }
}

static bool apply(uintptr_t battle, uintptr_t actor, uintptr_t formation, unsigned tick,
                  unsigned serial, const uint32_t* data, unsigned lease = 0, Mount mount = {}) {
    if (!battle || !serial || !data) return false;
    const auto sse = _mm_getcsr();
    const auto x87 = x87_control();
    bool accepted = false;
    Fired fired{};
    __try {
        _mm_setcsr(0x1f80);
        set_x87_control(0x027f);
        if (field<unsigned>(battle, 0x282bc) == tick) {
            Shot shot{};
            std::memcpy(&shot, data, sizeof shot);
            accepted = release_shot(battle, actor, formation, mount, shot, fired);
        }
    } __finally {
        set_x87_control(x87);
        _mm_setcsr(sse);
    }
    if (accepted) observe(actor, formation, lease, fired);
    return accepted;
}
} // namespace ranged181
