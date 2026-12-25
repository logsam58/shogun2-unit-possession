#pragma once
// These helpers read only the native rig or the verified animation table.
static bool locomotion_idle204(unsigned);
static bool locomotion_stance_idle(unsigned, unsigned);
static uintptr_t locomotion_clip62(uintptr_t, unsigned);

namespace network_pose181 {
// The native animation table has a 24-byte stride. These are the on-foot
// entries next to COMBAT_READY, AIM and RELOAD, plus CELEBRATE_1..5.
// Play a rig's own clip with force=0. Never run a draw/release task here.
enum Clip : unsigned {
    KneelIdle = 106, Aim = 124, Lower = 125, Raise = 126,
    KneelAim = 127, KneelLower = 128, KneelRaise = 129,
    Fire = 130, KneelFire = 132, Reload = 133, ReloadAlt = 134, KneelReload = 138,
    RiderLower = 750, RiderReload = 755, RiderFire = MOUNTED_FORWARD_LEVEL,
    Celebrate = 0x485, RiderCelebrate = Celebrate + 5, EndCelebrate = RiderCelebrate + 5
};
struct Track {
    uintptr_t battle{}, person{}, formation{}, clip{};
    unsigned cohort{}, lease{}, actor_id{}, unit_id{}, tick{};
    unsigned id{}, shot{}, cheer{};
    ranged181::Mount mount{};
    bool aiming{}, reloading{}, integrated{};
    struct Trigger {
        uintptr_t record{}, clip{};
        unsigned serial{}, requested{}, started{}, marker{};
        uint32_t data[ranged181::words]{};
        bool busy{};
    } pending{};
    unsigned released{}, requested_tick{};
    bool requested{}, cancel{};
    FootRevolverCycle revolver{};
    bool cycling{};
    mountedblend88::Clock blend{};
    bool matches(const coop181::World& w, const coop181::Actor& row) const {
        return battle == w.battle && cohort == w.cohort && person == row.person &&
            formation == row.formation && actor_id == row.lease.actor && unit_id == row.lease.unit &&
            lease == row.lease.generation && mount.id == row.lease.mount && mount.active == row.lease.mounted();
    }
};
static Track tracks[coop181::seats];
struct ReloadClock { Track owner{}; bool completed{}; };
static ReloadClock reloads[coop181::seats];
static SRWLOCK track_lock = SRWLOCK_INIT;

static Track binding(const coop181::World& w, const coop181::Actor& row, unsigned tick) {
    Track t{w.battle, row.person, row.formation, 0, w.cohort, row.lease.generation,
            row.lease.actor, row.lease.unit, tick};
    t.mount = {row.lease.mount, row.lease.mounted()};
    return t;
}
static bool current(const coop181::World& w, const coop181::Actor& row, unsigned seat) {
    unsigned owner{};
    const auto actor = row.person;
    return (w.mask & (1u << seat)) && row.lease.generation && row.lease.unit &&
        w.tick - row.lease.refreshed <= coop181::lease_ticks &&
        actor && row.locomotion && row.formation && native_battle_has_network(w.battle) &&
        field<uintptr_t>(w.battle, 8) == w.common && !field<unsigned char>(w.battle, 0x28254) &&
        field<unsigned>(row.formation, 4) == row.lease.unit && field<uintptr_t>(row.formation, 0x14) == w.battle &&
        actor152::human(base, field<uintptr_t>(actor, 0)) && field<uintptr_t>(actor, 0x20c) &&
        field<uintptr_t>(actor, 0x28) == w.battle && field<uintptr_t>(actor, 0x214) == row.formation &&
        field<unsigned>(actor, 0x1c8) == row.lease.actor && field<unsigned char>(actor, 0xf0) == 1 &&
        !network_mount_transition181(actor, row.formation, w.battle) && !network_approach181::personal(actor) &&
        (row.lease.mounted() ? network_mount_link181(row.locomotion, actor, row.formation, w.battle, row.lease.mount)
                         : row.locomotion == actor && !field<uintptr_t>(actor, 0x210)) &&
        network_authority181::holder(w.battle, row.formation, owner) &&
        owner == seat;
}

// These hooks see the whole army. Copy the world only on an actual match.
// The lock covers published data only, never a native read or a callback.
static bool subject(uintptr_t actor, coop181::World& w, unsigned& seat, uintptr_t volley_unit = 0) {
    if (!actor || !network181::has_players) return false;
    AcquireSRWLockShared(&network181::lock);
    const auto& view = network181::published.world;
    for (seat = 0; seat < coop181::seats; ++seat) {
        const auto& row = view.players[seat];
        const bool controlled = row.person == actor || row.locomotion == actor;
        if (!volley_unit ? controlled :
            row.volley && row.formation == volley_unit && row.person && !controlled) {
            w = view;
            break;
        }
    }
    ReleaseSRWLockShared(&network181::lock);
    return seat < coop181::seats && bool(w) && current(w, w.players[seat], seat);
}

// A manually driven soldier cannot also be expected to complete the AI's
// formation destination. This question applies to all classes, including a
// melee soldier, and does not grant permission to fire.
static bool formation_member(uintptr_t actor) {
    if(!network181::possibly_controlled189(actor))return false;
    coop181::World w{};unsigned seat{};
    return subject(actor,w,seat);
}
static bool owns_ranged(uintptr_t actor) {
    if (!network181::possibly_controlled189(actor)) return false;
    __try {
        coop181::World w{};
        unsigned seat{};
        if (!subject(actor, w, seat)) return false;
        const auto& row = w.players[seat];
        const auto person = row.person;
        unsigned hold{};
        if (row.lease.mounted() && (!ranged181::rider_marker(person, hold) ||
            (actor != person && field<unsigned>(actor, 0x6cc) != 1))) return false;
        return !native_airborne_subject99(person) && !wall_subject97(person) &&
               personal_weapon_mode(field<unsigned>(person, 0x1f0), row.lease.mounted()) &&
               ranged181::equipped(person, row.formation);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Fire on Command belongs to the actual formation, not the local camera.
// Eligibility starts with the next successful personal shot after mode entry.
// A native task may visit release before its marker and again for a second
// marker. A new draw on the same task must never reuse that continuation.
struct Peer {
    Track owner{};
    uintptr_t actor{}, config{}, task{};
    unsigned seat{}, mode{}, shot{}, id{}, draw_tick{}, clip{}, markers{};
};
static bool peer_for(void* task, Peer& out) {
    if (!network181::has_players || !task) return false;
    __try {
        const auto address = reinterpret_cast<uintptr_t>(task);
        auto actor = field<uintptr_t>(address, 4);
        const auto formation = actor ? field<uintptr_t>(actor, 0x214) : 0;
        unsigned seat{};
        coop181::World w{};
        if (!formation || !subject(actor, w, seat, formation)) return false;
        const auto& row = w.players[seat];
        // Horse tasks and rider tasks share a single personal volley slot.
        const auto horse = field<uintptr_t>(actor, 0) == base+0x15e8524 ? actor : field<uintptr_t>(actor, 0x210);
        if (horse) {
            if (horse == actor) {
                const auto links = field<uintptr_t>(horse, 0x6d0);
                if (!links || field<unsigned>(horse, 0x6cc) != 1) return false;
                actor = field<uintptr_t>(links, 0);
            }
            if (!network_mount_link181(horse, actor, formation, w.battle, field<unsigned>(horse, 0x1c8))) return false;
        }
        if (!actor152::human(base, field<uintptr_t>(actor, 0)) ||
            field<uintptr_t>(actor, 0x28) != w.battle || field<unsigned char>(actor, 0xf0) != 1 ||
            !field<uintptr_t>(actor, 0x20c) || network_mount_transition181(actor, formation, w.battle) ||
            network_approach181::personal(actor) ||
            !ranged181::equipped(row.person, row.formation)) return false;
        out = {binding(w, row, 0), actor, field<uintptr_t>(actor, 0x20c), address, seat, row.volley,
               row.shot_serial, field<unsigned>(actor, 0x1c8), field<unsigned>(address, 0x78),
               field<unsigned>(address, 0x88), field<unsigned short>(address, 0x6c)};
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

struct Permit {
    uintptr_t actor{}, config{}, task{};
    unsigned id{}, used{}, draw_tick{}, clip{}, generation{};
    bool in_release{};
    bool continuing(const Peer& p) const {
        return task == p.task && draw_tick == p.draw_tick && clip == p.clip;
    }
};
struct Volley {
    Track owner{};
    unsigned mode{};
    // The same unit bound used by native formation validation is 1000.
    static constexpr unsigned capacity = 2048;
    Permit members[capacity]{};
    bool matches(const Peer& p) const {
        return mode == p.mode && owner.cohort == p.owner.cohort && owner.battle == p.owner.battle &&
               owner.person == p.owner.person && owner.formation == p.owner.formation &&
               owner.actor_id == p.owner.actor_id && owner.unit_id == p.owner.unit_id && owner.lease == p.owner.lease &&
               owner.mount.id == p.owner.mount.id && owner.mount.active == p.owner.mount.active;
    }
    Permit* find(const Peer& p) {
        if (!matches(p)) {
            owner = p.owner;
            mode = p.mode;
            std::memset(members, 0, sizeof members);
        }
        unsigned key = p.id & (capacity - 1);
        for (unsigned n = 0; n < capacity; ++n, key = (key+1) & (capacity-1)) {
            auto& value = members[key];
            if (!value.actor) value = {p.actor, p.config, 0, p.id};
            if (value.actor == p.actor && value.config == p.config && value.id == p.id) return &value;
        }
        return nullptr;
    }
};
static Volley volleys[coop181::seats];
static SRWLOCK volley_lock = SRWLOCK_INIT;
static bool draw_permitted(void* task) {
    Peer p{};
    if (!peer_for(task, p)) return true;
    if (!coop181::newer(p.shot, p.mode)) return false;
    AcquireSRWLockExclusive(&volley_lock);
    const auto* value = volleys[p.seat].find(p);
    const bool ok = value && !value->in_release && value->used != p.shot;
    ReleaseSRWLockExclusive(&volley_lock);
    return ok;
}
static void draw_started(void* task) {
    Peer p{};
    if (!peer_for(task, p)) return;
    AcquireSRWLockExclusive(&volley_lock);
    if (auto* value = volleys[p.seat].find(p)) {
        value->task = 0;
        value->in_release = false;
        ++value->generation;
    }
    ReleaseSRWLockExclusive(&volley_lock);
}
static bool release_managed(void* task) {
    Peer p{};
    if (!peer_for(task, p)) return false;
    auto& volley = volleys[p.seat];
    AcquireSRWLockExclusive(&volley_lock);
    auto* value = volley.find(p);
    const bool nested = value && value->in_release;
    const bool continuing = value && value->continuing(p);
    const bool ok = value && (continuing || (coop181::newer(p.shot, p.mode) && value->used != p.shot));
    const auto generation = value ? value->generation : 0;
    if (ok) value->in_release = true;
    ReleaseSRWLockExclusive(&volley_lock);
    if (nested) return true;
    if (!ok) {
        acknowledge_skipped_ranged_release(task);
        return true;
    }
    bool marked = false, complete = true;
    __try {
        original_native_release(task);
        marked = field<unsigned short>(p.task, 0x6c) != p.markers;
        complete = field<unsigned char>(p.task, 0x6e) != 0;
    } __finally {
        AcquireSRWLockExclusive(&volley_lock);
        if (volley.matches(p) && value->generation == generation) {
            value->in_release = false;
            if (!continuing && marked) value->used = p.shot;
            if (marked || continuing) {
                value->task = complete ? 0 : p.task;
                value->draw_tick = p.draw_tick;
                value->clip = p.clip;
            }
        }
        ReleaseSRWLockExclusive(&volley_lock);
    }
    return true;
}

// AI ranged tasks call the native reload timer, but a controlled actor may
// have no such task. Reserve before entering the original, so an AI call,
// the motion callback and a nested call cannot advance the same clock twice.
static bool advance_reload(const coop181::World& w, const coop181::Actor& row, unsigned seat) {
    if (!original_reload_tick) return false;
    const auto tick = field<unsigned>(w.common, 0x50);
    const auto remaining = field<float>(row.person, 0x390);
    const auto step = field<float>(base, 0x15b2448);
    if (!std::isfinite(remaining) || !std::isfinite(step) || step < .001f || step > .2f) return false;
    // A newly possessed marksman may already be reloading. The AI draw task
    // can disappear on takeover. Adopt its positive countdown even before the
    // first personal shot, using the same single reservation for both callers.
    const bool inherited = !row.shot_serial;
    if (inherited && remaining > 0 && !ranged181::equipped(row.person, row.formation)) return false;
    AcquireSRWLockExclusive(&track_lock);
    auto& clock = reloads[seat];
    auto& t = clock.owner;
    if (!t.matches(w, row) || t.shot != row.shot_serial) {
        if (inherited ? remaining <= 0 : w.tick - row.shot_tick > 1) {
            ReleaseSRWLockExclusive(&track_lock);
            return false;
        }
        t = binding(w, row, tick);
        t.shot = row.shot_serial;
        clock.completed = remaining <= 0;
    } else if (t.tick == tick) {
        ReleaseSRWLockExclusive(&track_lock);
        return true;
    }
    if (clock.completed || remaining <= 0) {
        clock.completed = true;
        ReleaseSRWLockExclusive(&track_lock);
        return false;
    }
    t.tick = tick;
    ReleaseSRWLockExclusive(&track_lock);
    // Solo schedules its new reload after this tick's timer update.
    if (!inherited && row.shot_tick == w.tick) return true;
    const auto saved = _mm_getcsr();
    __try {
        _mm_setcsr(0x1f80);
        original_reload_tick(reinterpret_cast<void*>(row.person));
    } __finally { _mm_setcsr(saved); }
    if (field<float>(row.person, 0x390) <= 0) {
        AcquireSRWLockExclusive(&track_lock);
        if (t.matches(w, row) && t.shot == row.shot_serial && t.tick == tick) clock.completed = true;
        ReleaseSRWLockExclusive(&track_lock);
    }
    return true;
}

static bool reload_tick(uintptr_t actor) {
    if (!network181::possibly_controlled189(actor)) return false;
    __try {
        coop181::World w{};
        unsigned seat{};
        if (subject(actor, w, seat) && w.players[seat].person == actor)
            return advance_reload(w, w.players[seat], seat);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}

static bool present(const Track& t) {
    return t.clip && field<uintptr_t>(t.person, 0x474) == t.clip &&
           field<unsigned>(t.person, 0x1d4) == t.id && locomotion_clip62(t.person, t.id) == t.clip;
}
// A formation and its controlled member can use exactly the same clip.
// Check the shared action owner even after the aim button was released.
static bool action_owns_pose187(const coop181::World& w, const coop181::Actor& row, unsigned seat) {
    if ((row.flags & (coop181::Aim | coop181::HeldCharge)) ||
        ((row.flags & coop181::AimWalk) && !(row.flags & coop181::Crouch)) ||
        (row.shot_serial && w.tick - row.shot_tick <= 1)) return true;
    const float reload = field<float>(row.person, 0x390);
    if (!std::isfinite(reload) || reload > 0) return true;
    AcquireSRWLockShared(&track_lock);
    const auto t = tracks[seat];
    ReleaseSRWLockShared(&track_lock);
    // The old aiming flag can outlive its clip after a formation switch.
    // Held aim is already covered by the ordered input above.
    return t.matches(w, row) && (t.pending.serial || t.pending.clip || t.pending.busy ||
        t.reloading || t.cancel || t.cycling || present(t));
}
static bool celebrating(unsigned id) { return id >= Celebrate && id < EndCelebrate; }

static bool hold_rider(uintptr_t actor, uintptr_t event_clip) {
    if (!network181::possibly_controlled189(actor)) return false;
    __try {
        if (field<unsigned>(actor, 0x1d4) != RiderFire || !field<uintptr_t>(actor, 0x210)) return false;
        coop181::World w{};
        unsigned seat{};
        if (!subject(actor, w, seat)) return false;
        const auto& row = w.players[seat];
        if (!row.lease.mounted() || actor != row.person || w.tick-row.pose_tick > 12 ||
            !(row.flags & coop181::Aim) || !ranged181::drawn(actor) ||
            !ranged181::record_for(w.battle, actor, row.formation, {row.lease.mount, true})) return false;
        AcquireSRWLockShared(&track_lock);
        const auto t = tracks[seat];
        ReleaseSRWLockShared(&track_lock);
        return t.matches(w, row) && t.aiming && t.id == RiderFire && t.shot == row.shot_serial &&
               (!event_clip || t.clip == event_clip) && present(t);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The existing animation event hook removes the root displacement for a
// stationary cheer. Match the actual animation and the current shared lease.
static bool cheer_event(uintptr_t actor, uintptr_t clip) {
    if (!network181::possibly_controlled189(actor) || !clip) return false;
    __try {
        if (!celebrating(field<unsigned>(clip, 0))) return false;
        coop181::World w{};
        unsigned seat{};
        if (subject(actor, w, seat)) {
            const auto& row = w.players[seat];
            AcquireSRWLockShared(&track_lock);
            const auto t = tracks[seat];
            ReleaseSRWLockShared(&track_lock);
            return row.person == actor && t.matches(w, row) && t.clip == clip && celebrating(t.id) &&
                   t.cheer == row.cheer_serial && present(t);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}

static uintptr_t available(uintptr_t actor, unsigned id) {
    if (!id || id >= 0x4a3) return 0;
    const auto clip = locomotion_clip62(actor, id);
    const auto asset = clip ? field<uintptr_t>(clip, 4) : 0;
    const auto frames = asset ? field<unsigned>(asset, 0x64) : 0;
    return frames && frames <= 4096 ? clip : 0;
}
static bool play(Track& t, unsigned id) {
    const auto clip = available(t.person, id);
    if (!clip || field<uintptr_t>(t.person, 0x474)) return false;
    original_play(reinterpret_cast<void*>(t.person), id, 0, 0, 1.f);
    t.clip = clip;
    t.id = id;
    if (present(t)) return true;
    t.clip = 0;
    t.id = 0;
    return false;
}
static bool allowed(const Track& t) {
    return original_play && original_animation_stop82 &&
        !field<unsigned char>(t.person, 0x488) && !field<unsigned char>(t.person, 0x489) &&
        ranged181::platform(t.battle, t.person, t.formation, t.mount);
}

static void reset() {
    AcquireSRWLockExclusive(&track_lock);
    for (auto& t : tracks) t = {};
    for (auto& clock : reloads) clock = {};
    ReleaseSRWLockExclusive(&track_lock);
    AcquireSRWLockExclusive(&volley_lock);
    // find() clears the member table before admitting a new nonzero mode.
    for (auto& volley : volleys) { volley.owner = {}; volley.mode = 0; }
    ReleaseSRWLockExclusive(&volley_lock);
}

static bool aiming(const coop181::World& w, const coop181::Actor& row) {
    return w.tick-row.pose_tick <= 12 && (row.flags & coop181::Aim) &&
           !(row.controls & RUN) && !(row.flags & coop181::HeldCharge);
}

// Render only. Do not give the local camera a second animation clock or
// synthesize a solo weapon phase. The active clip must belong to this lease.
static Rig render_pose(uintptr_t actor, unsigned lease) {
    if (!lease || !network181::possibly_controlled189(actor)) return {};
    __try {
        coop181::World w{};
        unsigned seat{};
        if (!subject(actor, w, seat)) return {};
        const auto& row = w.players[seat];
        if (row.person != actor || row.lease.generation != lease) return {};
        AcquireSRWLockShared(&track_lock);
        const auto t = tracks[seat];
        ReleaseSRWLockShared(&track_lock);
        if (!t.matches(w, row) || !present(t) || t.cancel) return {};
        Rig out{};
        const bool fired = t.released && t.released == row.shot_serial;
        const bool rider = t.mount.active && t.id == RiderFire;
        out.reloading = t.reloading;
        out.released = fired && (t.reloading || t.id == Fire || t.id == KneelFire || (rider && !t.aiming));
        out.drawing = rider && !out.released && aiming(w,row) && (t.aiming || t.pending.clip);
        out.held = out.drawing && t.aiming && ranged181::drawn(actor);
        out.draw = t.blend.key.draw;
        out.settled = out.held && t.blend.ready({actor,t.clip,lease,out.draw});
        return out;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return {}; }
}

// A soldier in a fighting formation shows melee readiness until personal
// aim takes priority. The item lookup must still work with an empty pouch.
// Neither a peer's local slot nor the presence of a local camera is relevant.
static unsigned melee_ready(uintptr_t actor) {
    if (!network181::possibly_controlled189(actor)) return 0;
    __try {
        coop181::World w{};
        unsigned seat{};
        if (!subject(actor, w, seat)) return 0;
        const auto& row = w.players[seat];
        const auto rider = row.lease.mounted();
        if (actor != row.person || !field<unsigned char>(row.formation, 0xead) || aiming(w, row) ||
            !ranged181::platform(w.battle, actor, row.formation, {row.lease.mount, rider}) ||
            (!rider && !valid_weapon_clip(actor, 109))) return 0;
        AcquireSRWLockShared(&track_lock);
        const auto t = tracks[seat];
        ReleaseSRWLockShared(&track_lock);
        if (t.matches(w, row) && (t.pending.serial || t.reloading || (t.clip && present(t)))) return 0;
        const auto record = reinterpret_cast<uintptr_t>(
            reinterpret_cast<NativeGet>(base+0x14ad40)(reinterpret_cast<void*>(row.formation)));
        return native_personal_kind(record) == PersonalWeaponKind::Unsupported ? 0u : meleedisplay137::ready(rider);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

// Only the two stock poise/fire pairs have verified matching tail samples.
// Each seat carries its own 36/25 clock credit and its own held aim.
static void step_revolver(Track& t, const coop181::World& w, const coop181::Actor& row) {
    auto& cycle = t.revolver;
    auto* person = reinterpret_cast<void*>(t.person);
    auto& frame = field<unsigned>(t.person, 0x1d8);
    const bool firing = t.clip == cycle.fire_animation;
    const bool after_release = !t.pending.clip && t.released && t.released == row.shot_serial;
    const bool resume = after_release && aiming(w, row) &&
        field<float>(t.person, 0x390) <= 0 && field<float>(t.formation, 0xf78) >= 1 &&
        (!firing || field<unsigned>(t.person, 0x394)) && available(t.person, cycle.aim_clip) == cycle.aim_animation;
    if (t.clip == cycle.aim_animation) {
        if (resume && frame == cycle.aim_frames-1) frame = 0;
        original_animation_clock(person);
        return;
    }
    if (!resume || !firing || frame < cycle.return_frame) {
        original_animation_clock(person);
        if (firing && present(t) && !(resume && frame >= cycle.return_frame)) {
            const auto tick = field<unsigned>(w.common, 0x50);
            if (!cycle.has_clock_tick || tick != cycle.clock_tick) {
                cycle.has_clock_tick = true;
                cycle.clock_tick = tick;
                cycle.extra_frame_credit += 11;
            }
            if (cycle.extra_frame_credit >= 25 && (after_release || frame < t.pending.marker)) {
                cycle.extra_frame_credit -= 25;
                original_animation_clock(person);
            }
        }
    }
    if (!resume || (field<uintptr_t>(t.person, 0x474) &&
        (!firing || !present(t) || frame < cycle.return_frame))) return;
    original_play(person, cycle.aim_clip, 0, 0, 1.f);
    if (field<uintptr_t>(t.person, 0x474) == cycle.aim_animation &&
        field<unsigned>(t.person, 0x1d4) == cycle.aim_clip) {
        t.aiming = true;
        t.reloading = false;
        t.id = cycle.aim_clip;
        t.clip = cycle.aim_animation;
    }
}

static bool revolver_clock(uintptr_t actor) {
    if (!network181::possibly_controlled189(actor) || !original_animation_clock) return false;
    bool claimed = false;
    __try {
        const auto id = field<unsigned>(actor, 0x1d4);
        if (id != Aim && id != KneelAim && id != Fire && id != KneelFire &&
            id != Reload && id != ReloadAlt && id != KneelReload) return false;
        coop181::World w{};
        unsigned seat{};
        if (!subject(actor, w, seat)) return false;
        const auto& row = w.players[seat];
        if (row.lease.mounted() || row.person != actor) return false;
        AcquireSRWLockShared(&track_lock);
        auto t = tracks[seat];
        ReleaseSRWLockShared(&track_lock);
        if (!t.matches(w, row) || !t.revolver.aim_clip) return false;
        if (t.cycling) return true;
        if (t.pending.busy || t.cancel || !present(t) || !allowed(t) ||
            (!t.pending.clip && (!t.released || t.released != row.shot_serial)) ||
            !revolver_record65(ranged181::equipped(actor, row.formation))) return false;
        AcquireSRWLockExclusive(&track_lock);
        auto& live = tracks[seat];
        const bool nested = live.cycling;
        if (!nested && live.matches(w, row) && live.tick == t.tick && live.clip == t.clip &&
            live.pending.serial == t.pending.serial && !live.pending.busy && live.released == t.released) {
            live.cycling = claimed = true;
        }
        ReleaseSRWLockExclusive(&track_lock);
        if (!claimed) return nested;
        __try { step_revolver(t, w, row); }
        __finally {
            AcquireSRWLockExclusive(&track_lock);
            if (live.cycling && live.matches(w, row)) live = t;
            ReleaseSRWLockExclusive(&track_lock);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return claimed;
}

// A trigger changes no game state. Accept one pending edge per controlled
// person. Retain the native projectile identity, not just its interchangeable
// table index. The same clock and rig must still be present at release.
static void trigger(const coop181::World& w, unsigned seat, const coop181::Action& a) {
    if (!w || seat >= coop181::seats || a.kind != coop181::Kind::Shot || a.slot != seat ||
        !a.serial || a.count != ranged181::words || a.cohort != w.cohort ||
        w.tick-a.tick > coop181::max_age) return;
    const auto& row = w.players[seat];
    if (!row.lease.matches(a) || !aiming(w, row) || !current(w, row, seat) ||
        (row.shot_serial && row.shot_tick == w.tick)) return;
    const auto ride = ranged181::Mount{row.lease.mount, row.lease.mounted()};
    const auto record = ranged181::record_for(w.battle, row.person, row.formation, ride);
    if (!record || (ride.active && !ranged181::drawn(row.person))) return;
    ranged181::Shot shot{};
    std::memcpy(&shot, a.data, sizeof shot);
    uint32_t index{};
    if (!ranged181::valid(shot, native_personal_kind(record)) ||
        !ranged181::lookup(w.battle, record, index) || index != shot.index) return;
    AcquireSRWLockExclusive(&track_lock);
    auto& t = tracks[seat];
    if (!t.matches(w, row) || w.tick < t.tick) t = binding(w, row, w.tick);
    const bool recoil = t.clip && (t.id == Fire || t.id == KneelFire || (t.id == RiderFire && !t.aiming));
    if (!t.pending.serial && !recoil && !t.cancel && !t.cycling && !(t.requested && t.requested_tick == w.tick)) {
        t.requested = true;
        t.requested_tick = w.tick;
        t.pending.record = record;
        t.pending.serial = a.serial;
        t.pending.requested = w.tick;
        std::memcpy(t.pending.data, a.data, sizeof t.pending.data);
    }
    ReleaseSRWLockExclusive(&track_lock);
}

// 3d2ef0 reads a clip's +94 release-event flag and +90 marker. The native
// infantry task uses zero for an unmarked primary event. Mounted clips need
// a real marker because the player holds the same clip before release.
static bool start(Track& t, unsigned tick) {
    const bool rider = t.mount.active;
    const unsigned fire = rider ? RiderFire : t.id == KneelAim && available(t.person, KneelFire) ? KneelFire : Fire;
    const auto clip = available(t.person, fire);
    if (!clip) return false;
    const auto asset = field<uintptr_t>(clip, 4);
    const auto frames = field<unsigned>(asset, 0x64);
    const float step = field<float>(base, 0x15b2448);
    const float marker = field<unsigned char>(asset, 0x94)==1 ? field<float>(asset, 0x90) : 0.f;
    if (!std::isfinite(step) || step < .001f || step > .2f || !std::isfinite(marker) ||
        marker < 0 || marker > 30.f || (rider && !ranged181::drawn(t.person))) return false;
    const auto sse = _mm_getcsr();
    _mm_setcsr(0x1f80);
    unsigned frame = unsigned(std::ceil(marker/step));
    while (frame && float(frame-1)*step >= marker) --frame;
    while (frame < frames && float(frame)*step < marker) ++frame;
    _mm_setcsr(sse);
    if (frame >= frames) return false;
    t.revolver = !rider && revolver_record65(t.pending.record) ?
        verified_revolver_profile181(t.person, clip, marker, t.id, t.lease) : FootRevolverCycle{};
    if (!rider) {
        original_animation_stop82(reinterpret_cast<void*>(t.person));
        if (!play(t, fire)) return false;
    }
    t.aiming = false;
    t.released = 0;
    t.pending.clip = clip;
    t.pending.started = tick;
    t.pending.marker = frame;
    return true;
}

// The ordered batch consumer visits every seat in the same order before
// publishing the next world. A worker may play a clip, but must never
// consume ammunition, spawn a projectile or advance combat RNG.
static void resolve(coop181::World& w) {
    for (unsigned seat=0; seat < coop181::seats; ++seat) {
        AcquireSRWLockShared(&track_lock);
        const auto t = tracks[seat];
        ReleaseSRWLockShared(&track_lock);
        if (!t.pending.serial || t.pending.busy || t.cycling) continue;
        auto& row = w.players[seat];
        bool valid = w && t.matches(w, row) && current(w, row, seat) && aiming(w, row) &&
                     !(row.shot_serial && row.shot_tick == w.tick) && allowed(t) &&
                     ranged181::record_for(w.battle, t.person, t.formation, t.mount) == t.pending.record;
        if (valid && !t.pending.clip) {
            const unsigned age = w.tick - t.pending.requested;
            if (age <= coop181::lease_ticks) continue;
            // The bow's authored raise can outlast the lease refresh window.
            // current() and aiming() still require fresh owner input. Extend
            // only through this rig's active raise and its final transition.
            if (t.aiming && (t.id == Raise || t.id == KneelRaise) && t.clip &&
                available(t.person, t.id) == t.clip &&
                age <= field<unsigned>(field<uintptr_t>(t.clip, 4), 0x64) + 1) continue;
        }
        valid = valid && t.pending.clip && t.clip == t.pending.clip && present(t) &&
                w.tick-t.pending.started <= t.pending.marker + coop181::lease_ticks;
        if (valid && field<unsigned>(t.person, 0x1d8) < t.pending.marker) continue;
        AcquireSRWLockExclusive(&track_lock);
        auto& live = tracks[seat];
        const bool reserved = !live.pending.busy && !live.cycling && live.pending.serial == t.pending.serial &&
                              live.cohort == t.cohort && live.lease == t.lease && live.person == t.person;
        if (reserved) live.pending.busy = true;
        ReleaseSRWLockExclusive(&track_lock);
        if (!reserved) continue;
        const bool fired = valid && ranged181::apply(w.battle, t.person, t.formation, w.tick,
                              t.pending.serial, t.pending.data, t.lease, t.mount);
        if (fired) { row.shot_serial = t.pending.serial; row.shot_tick = w.tick; }
        AcquireSRWLockExclusive(&track_lock);
        if (live.pending.busy && live.pending.serial == t.pending.serial &&
            live.cohort == t.cohort && live.lease == t.lease && live.person == t.person) {
            live.released = fired ? t.pending.serial : 0;
            live.cancel = !fired && live.pending.clip && live.pending.clip == live.clip;
            live.pending = {};
        }
        ReleaseSRWLockExclusive(&track_lock);
    }
}

static void animate(Track& t, const coop181::World& w, const coop181::Actor& row) {
    const bool shot = row.shot_serial && row.shot_serial != t.shot && w.tick - row.shot_tick <= 1;
    const bool cheer = row.cheer_serial && row.cheer_serial != t.cheer && w.tick - row.cheer_tick <= 1;
    t.shot = row.shot_serial;
    t.cheer = row.cheer_serial;
    if (!allowed(t)) {
        t.id = 0; t.clip = 0; t.aiming = t.reloading = t.cancel = false;
        t.pending = {}; t.revolver = {};
        return;
    }
    const auto actor = t.person;
    const auto mode = field<unsigned>(actor, 0x1f0);
    const auto reload = field<float>(actor, 0x390);
    if (!std::isfinite(reload)) return;
    const bool rider = t.mount.active;
    const bool moving = manual_translation173(row.controls, rider);
    const bool fresh = w.tick - row.pose_tick <= 12;
    const bool kneel = !rider && fresh && (row.flags & coop181::Crouch) && !moving && available(actor, KneelAim);
    unsigned hold{};
    const bool aim = aiming(w, row) &&
                     reload <= 0 && (!rider || ranged181::rider_marker(actor, hold)) &&
                     ranged181::record_for(w.battle, actor, t.formation, t.mount);
    if (shot || (!row.shot_serial && reload > 0 && ranged181::equipped(actor, t.formation))) t.reloading = true;
    if (reload <= 0) t.reloading = false;
    const bool celebrate = !moving && !aim && !shot && reload <= 0 && !(row.flags & coop181::HeldCharge);
    const auto active = field<uintptr_t>(actor, 0x474);
    const bool owned = active && present(t);
    if (rider && owned && t.id == RiderFire && t.aiming)
        t.blend.advance({actor,t.clip,t.lease,t.blend.key.draw},field<unsigned>(w.common,0x50),field<float>(base,0x15b2448));
    if (t.cancel) {
        t.cancel = false;
        t.revolver = {};
        if (owned) original_animation_stop82(reinterpret_cast<void*>(actor));
        t.id = 0; t.clip = 0; t.aiming = false;
        return;
    }
    // Hold an early click through the original raise. A shot that has
    // crossed its native marker continues its current recoil without replay.
    if (t.pending.clip || (shot && t.released == row.shot_serial)) return;
    if (t.pending.serial && owned && aim && t.aiming &&
        (rider ? t.id == RiderFire && ranged181::drawn(actor) : t.id == Aim || t.id == KneelAim)) {
        if (start(t, w.tick)) return;
        t.pending = {};
    }
    if (rider && owned && t.id == RiderFire) {
        // A real shot resumes this same animation from the pre-release
        // hold. Never restart it or touch the horse's animation or timer.
        if (shot) t.aiming = false;
        if (shot || !t.aiming || aim) return;
    }
    if (owned && !shot) {
        if (t.id == Fire || t.id == KneelFire) return;
        if ((t.id == Reload || t.id == ReloadAlt || t.id == KneelReload || t.id == RiderReload) && t.reloading) return;
        if (celebrating(t.id) && celebrate) return;
        if ((t.id == Lower || t.id == KneelLower || t.id == RiderLower) && !moving && !aim && !cheer) return;
        if (aim && (t.id == (kneel ? KneelAim : Aim) || t.id == (kneel ? KneelRaise : Raise))) return;
    }
    // Both peers consume the same stationary request without a mode change,
    // which would advance native formation RNG. Only play the actor's rig.
    const bool rest_kneel = kneel && !aim && !shot && !cheer && !t.reloading &&
        !(row.flags & coop181::HeldCharge) && reload <= 0 && available(actor, KneelIdle);
    if (rest_kneel && owned && t.id == KneelIdle) return;
    const bool lower = owned && t.aiming && !aim && !moving && !shot && !t.reloading && !cheer;
    if (active && !owned) {
        t.id = 0; t.clip = 0;
        const auto id = field<unsigned>(active, 0);
        const bool rest = rider ? id == 589 || id == 748 || id == 749 || id == 753 || (id >= 769 && id <= 778) :
                          locomotion_idle204(id) || locomotion_stance_idle(mode, id);
        // A moving actor may have just committed a shot. Only borrow a
        // mismatched idle for an actual crouch or aim with a usable rig.
        // Release, recoil and reload retain their original ownership rules.
        const bool reclaim = !rider && !shot && !t.reloading &&
            (rest_kneel || (aim && available(actor, kneel ? KneelAim : Aim))) &&
            inherited_idle187(actor, mode, active, id);
        const bool idle = reclaim || (rest && field<unsigned>(actor, 0x1d4) == id &&
                                      locomotion_clip62(actor, id) == active);
        if (!idle || !((!rider && moving) || aim || shot || t.reloading || rest_kneel || (cheer && celebrate))) return;
        if (rest_kneel && id == KneelIdle) { t.id = id; t.clip = active; t.aiming = false; return; }
        // A completed infantry step checks measured travel and native
        // interruptibility. Do not force-stop its idle before that result.
        if (!rider && moving && !aim && !shot && !t.reloading &&
            network_motion181::completing_foot187(actor)) return;
    }
    // Never displace a native combat, impact or traversal clip. Static idle
    // yields to ordinary locomotion. Keep aim/reload on the native clock
    // while translating, including rigs without an authored walking version.
    if (active) {
        original_animation_stop82(reinterpret_cast<void*>(actor));
        if (field<uintptr_t>(actor, 0x474)) return;
    }
    t.id = 0; t.clip = 0;
    const bool raise = !t.aiming;
    t.aiming = aim;
    if (rider) {
        if (t.reloading) play(t, RiderReload);
        else if (aim && !shot) {
            if (play(t, RiderFire)) {
                const auto now=field<unsigned>(w.common,0x50);
                t.blend.begin({actor,t.clip,t.lease,now},now);
            }
        }
        else if (lower) play(t, RiderLower);
        else if (cheer && celebrate)
            for (unsigned id = RiderCelebrate; id < EndCelebrate; ++id) if (play(t, id)) break;
        return;
    }
    if (shot) {
        t.aiming = false;
        if (!kneel || !play(t, KneelFire)) play(t, Fire);
    } else if (t.reloading) {
        if ((!kneel || !play(t, KneelReload)) && !play(t, Reload)) play(t, ReloadAlt);
    } else if (aim) {
        if (raise && play(t, kneel ? KneelRaise : Raise)) return;
        if (!kneel || !play(t, KneelAim)) play(t, Aim);
        // A short hold can expire before the next integrator callback. Start
        // the fire clip now if a validated edge already survived the raise.
        if (t.pending.serial && t.clip && !start(t, w.tick)) t.pending = {};
    } else if (lower) {
        play(t, kneel ? KneelLower : Lower);
    } else if (rest_kneel) {
        play(t, KneelIdle);
    } else if (cheer && celebrate) {
        for (unsigned id = Celebrate; id < RiderCelebrate; ++id) if (play(t, id)) break;
    }
}

// One native integrator may run on a different worker on the next tick.
// Reserve only this seat and tick. No lock is held while entering the engine.
static void after(uintptr_t actor) {
    if (!network181::possibly_controlled189(actor)) return;
    __try {
        coop181::World w{};
        unsigned seat{};
        if (subject(actor, w, seat)) {
            const auto& row = w.players[seat];
            advance_reload(w, row, seat);
            AcquireSRWLockExclusive(&track_lock);
            auto& prior = tracks[seat];
            if (!prior.matches(w, row) || w.tick < prior.tick) {
                prior = binding(w, row, w.tick);
            } else if ((prior.integrated && prior.tick == w.tick) || prior.pending.busy || prior.cycling) {
                ReleaseSRWLockExclusive(&track_lock);
                return;
            }
            prior.tick = w.tick;
            prior.integrated = true;
            const auto pending = prior.pending.serial;
            auto track = prior;
            ReleaseSRWLockExclusive(&track_lock);
            animate(track, w, row);
            AcquireSRWLockExclusive(&track_lock);
            if (prior.matches(w, row) && prior.tick == w.tick && prior.pending.serial == pending &&
                !prior.pending.busy && !prior.cycling) prior = track;
            ReleaseSRWLockExclusive(&track_lock);
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
} // namespace network_pose181
