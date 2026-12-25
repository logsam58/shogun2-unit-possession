// Production multiplayer release inside a private x86 fixture. The engine
// mapping is file-backed by one hash-admitted game. There is no game process.
#define main unrelated_native_commands181
#include "verify_native_commands100.cpp"
#undef main
#include "network_ranged181.h"
#include <limits>
namespace shot_test181 {
using P = NativeFixture100;
using Wire = std::array<uint32_t, ranged181::words>;
using Bytes = unsigned char;
static unsigned launched, depleted, event_random;
static uintptr_t records, current_record;
static unsigned __fastcall formation_id(void*, void*) { return 7; }
static uintptr_t __fastcall rows(void*, void*) { return records; }
static uintptr_t __fastcall projectile(void*, void*) { return current_record; }
static void* __fastcall wall_surface(void* surface, void*) { return surface; }
static bool __fastcall animation_event(void*, void*, void*, unsigned) { return false; }
static void __fastcall launch_event(void*, void*, const void* packet) {
    ++launched;
    // 41c92e takes ESP+1c before PUSH and 41c93b writes ESP+54 after it.
    event_random = field<unsigned>(reinterpret_cast<uintptr_t>(packet), 0x34);
}
static void __fastcall ammo_event(void*, void*, const void* packet) {
    if (field<unsigned>(reinterpret_cast<uintptr_t>(packet), 0x1c) == 0x2a) ++depleted;
}
static bool __fastcall kneel_available194(void*, void*, unsigned id) { return id == 57; }
static bool __fastcall inactive_ability(void*, void*, unsigned) { return false; }

static unsigned advance_rng(unsigned seed, unsigned n) {
    for (unsigned i = 0; i < n; ++i) seed = seed * 0x343fdU + 0x269ec3U;
    return seed;
}
static uint32_t bits(float value) {
    uint32_t n{};
    std::memcpy(&n, &value, sizeof n);
    return n;
}

struct World {
    P fixture;
    const uintptr_t battle = environment, common = P::ptr(fixture.common);
    const uintptr_t soldier = possessed, formation = unit;
    alignas(16) Bytes data[0x20]{}, db[0x20]{}, record[0x120]{}, family[0x100]{};
    alignas(16) Bytes signals[0x800]{}, station[0x800]{}, accuracy[0x100]{}, pool[0x60]{};
    alignas(16) Bytes slots[8][0x120]{}, actions[0x20]{}, raise[0x10]{}, asset[0xa0]{};
    alignas(16) Bytes horse[0x710]{}, seat_clip[0x10]{}, seat_asset[0x130]{};
    alignas(16) Bytes poise[0x10]{}, fire[0x10]{}, fire_asset[0x130]{};
    alignas(16) Bytes army[0x300]{}, climate[0x80]{}, configuration[0x200]{};
    uintptr_t ability[2]{0, reinterpret_cast<uintptr_t>(&inactive_ability)};
    std::vector<unsigned char> battle_session = std::vector<unsigned char>(0x59700);
    std::vector<unsigned char> holder = std::vector<unsigned char>(0x68);
    uintptr_t listeners[3]{}, ammo_listeners[3]{}, allocated[8]{}, row[3]{}, clips[0x4a3]{};
    uintptr_t rider{};
    unsigned horse_id{};
    uintptr_t wall_table[9]{};
    uintptr_t identity[1]{base + 0x8c2c0};
    const uintptr_t p = reinterpret_cast<uintptr_t>(pool);
    const uintptr_t r = reinterpret_cast<uintptr_t>(record);

    void provide(unsigned rva, void* function) {
        DWORD prior{}, ignored{};
        auto* code = reinterpret_cast<void*>(base + rva);
        require(VirtualProtect(code, 16, PAGE_EXECUTE_READWRITE, &prior) != 0, "Provider protection");
        fixture.jump(rva, function);
        require(VirtualProtect(code, 16, prior, &ignored) != 0, "Provider restore");
        FlushInstructionCache(GetCurrentProcess(), code, 16);
    }

    explicit World(const char* profile) : fixture(profile, true) {
        // Stock launch/solver, ammo/spent event, spread RNG, registration and
        // difficulty, marksmanship, chance, duration and reload scheduler.
        // Supply only the missing world, rig, identity and event providers.
        provide(0xbd6980, reinterpret_cast<void*>(&rows));
        provide(0x14ad40, reinterpret_cast<void*>(&projectile));
        provide(0x14f2b0, reinterpret_cast<void*>(&formation_id));
        provide(0x8c2c0, reinterpret_cast<void*>(&formation_id));
        provide(0x3f03d0, reinterpret_cast<void*>(&animation_event));
        original_play = reinterpret_cast<PlayAnimation>(base + 0x3e8b50);
        original_animation_stop82 = reinterpret_cast<RangedAction>(base + 0x3ca920);
        original_animation_clock = reinterpret_cast<RangedAction>(base + 0x3f0370);
        original_reload_tick = reinterpret_cast<RangedAction>(base + 0x3e1a20);
        require(MH_Initialize() == MH_OK, "Fixture hook initialization");
        create_dispersion_hook();
        require(MH_EnableHook(MH_ALL_HOOKS) == MH_OK, "Fixture dispersion hook");

        fixture.phase.resize(0x2b00);
        field<uintptr_t>(common, 0xb4) = P::ptr(fixture.phase);
        const auto weather = reinterpret_cast<uintptr_t>(climate);
        field<uintptr_t>(P::ptr(fixture.phase), 0x1c4) = weather;
        field<uintptr_t>(weather, 0xc) = weather+0x20;
        field<uintptr_t>(weather, 0x30) = weather+0x40;
        field<uintptr_t>(common, 0) = battle;
        field<uintptr_t>(battle, 0x28248) = P::ptr(battle_session);
        const auto roster = P::ptr(battle_session)+0x58ef4, controller = roster+0xf8;
        field<unsigned>(roster, 0x7c0) = 2;
        field<unsigned char>(roster, 0xf5) = field<unsigned char>(controller, 0xf5) = 6;
        field<unsigned>(controller, 0x98) = field<unsigned>(controller, 0x9c) = 1;
        field<uintptr_t>(controller, 0xa0) = P::ptr(holder);
        field<uintptr_t>(P::ptr(holder), 0x60) = formation;
        field<unsigned>(battle, 0x282bc) = field<unsigned>(common, 0x50) = 100;
        field<uintptr_t>(battle, 0x2804c) = reinterpret_cast<uintptr_t>(data);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(data), 0x10) = reinterpret_cast<uintptr_t>(db);
        records = reinterpret_cast<uintptr_t>(db);
        current_record = row[1] = r;
        field<uintptr_t>(records, 0xc) = reinterpret_cast<uintptr_t>(row);
        field<unsigned>(records, 8) = 3;
        const auto sig = reinterpret_cast<uintptr_t>(signals);
        field<uintptr_t>(common, 0x98) = sig;
        field<uintptr_t>(common, 0x9c) = reinterpret_cast<uintptr_t>(accuracy);
        field<uintptr_t>(common, 0xe8) = p;
        field<uintptr_t>(sig, 0x674) = reinterpret_cast<uintptr_t>(ammo_listeners);
        field<uintptr_t>(sig, 0x114) = reinterpret_cast<uintptr_t>(listeners);
        listeners[2] = reinterpret_cast<uintptr_t>(&launch_event);
        ammo_listeners[2] = reinterpret_cast<uintptr_t>(&ammo_event);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(accuracy), 0) = battle;
        field<uintptr_t>(formation, 0x10) = reinterpret_cast<uintptr_t>(identity);
        field<uintptr_t>(formation, 0x14) = battle;
        field<uintptr_t>(formation, 0x2c) = reinterpret_cast<uintptr_t>(configuration);
        field<uintptr_t>(formation, 0x2a4) = reinterpret_cast<uintptr_t>(army);
        army[0x270] = 1;
        field<unsigned>(formation, 0x234) = 73;
        field<unsigned>(formation, 0x23c) = 25;
        field<unsigned char>(formation, 0xcc4+0x4d) = 1;
        field<uintptr_t>(formation, 0xed4) = reinterpret_cast<uintptr_t>(ability);
        field<uintptr_t>(formation, 0xb9c) = reinterpret_cast<uintptr_t>(station);
        // 40ebe0 asks an actor's surface (+10) for its support record.
        // This fixture provides the surface, like the terrain/rig providers.
        wall_table[8] = reinterpret_cast<uintptr_t>(&wall_surface);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(station), 0) = reinterpret_cast<uintptr_t>(wall_table);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(station), 0x68) = reinterpret_cast<uintptr_t>(station+0x560);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(station), 0x574) = reinterpret_cast<uintptr_t>(station);
        station[0x219] = 1;
        field<uintptr_t>(formation, 0xf1c) = r;
        field<unsigned>(formation, 0x2bc) = 8;
        field<unsigned>(formation, 0xcbc) = 1;
        field<unsigned>(formation, 0xf7c) = 1;
        field<float>(formation, 0x164) = 40.f;
        field<float>(formation, 0x170) = 1.f;
        field<unsigned>(soldier, 0x1c8) = 23;
        field<uintptr_t>(soldier, 0x23c) = reinterpret_cast<uintptr_t>(actions);
        field<uintptr_t>(reinterpret_cast<uintptr_t>(actions), 0xc) = reinterpret_cast<uintptr_t>(clips);
        clips[126] = reinterpret_cast<uintptr_t>(raise);
        field<unsigned>(clips[126], 0) = 126;
        field<uintptr_t>(clips[126], 4) = reinterpret_cast<uintptr_t>(asset);
        field<unsigned>(reinterpret_cast<uintptr_t>(asset), 0x64) = 11;
        clips[124] = reinterpret_cast<uintptr_t>(poise);
        field<unsigned>(clips[124], 0) = 124;
        field<uintptr_t>(clips[124], 4) = reinterpret_cast<uintptr_t>(asset);
        clips[130] = reinterpret_cast<uintptr_t>(fire);
        field<unsigned>(clips[130], 0) = 130;
        field<uintptr_t>(clips[130], 4) = reinterpret_cast<uintptr_t>(fire_asset);
        field<unsigned>(reinterpret_cast<uintptr_t>(fire_asset), 0x64) = 8;
        field<float>(reinterpret_cast<uintptr_t>(fire_asset), 0x90) = .2f;
        field<unsigned char>(reinterpret_cast<uintptr_t>(fire_asset), 0x94) = 1;
        field<float>(soldier, 0x48) = 13.25f;
        field<float>(soldier, 0x4c) = 4.5f;
        field<float>(soldier, 0x50) = -22.75f;
        require(followed(soldier, true), "Bound fixture actor");
        InterlockedExchange(&network_actor_lease, 1);
        state->ready = 1;
        state->aiming = 1;
        field<uintptr_t>(r, 0x24) = reinterpret_cast<uintptr_t>(family);
        field<unsigned>(r, 0x64) = 1;
        field<unsigned>(r, 0x68) = 85;
        field<float>(r, 0xf4) = -9.81f;
        field<unsigned>(r, 0xa0) = 1;
        field<unsigned>(r, 0x98) = 10;
        field<float>(r, 0x74) = .06f;
        field<float>(r, 0xec) = 16.f;
    }
    ~World() {
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
    }

    void seat(bool owner) {
        const auto mount = reinterpret_cast<uintptr_t>(horse);
        horse_id = 722;
        rider = soldier;
        field<uintptr_t>(mount, 0) = base+0x15e8524;
        field<unsigned>(mount, 0x1c8) = horse_id;
        field<uintptr_t>(mount, 0x28) = battle;
        field<uintptr_t>(mount, 0x214) = formation;
        field<uintptr_t>(mount, 0x20c) = field<uintptr_t>(formation, 0xf9c);
        field<unsigned char>(mount, 0xf0) = field<unsigned char>(mount, 0xa1) = 1;
        field<unsigned>(mount, 0x6cc) = 1;
        field<uintptr_t>(mount, 0x6d0) = reinterpret_cast<uintptr_t>(&rider);
        field<uintptr_t>(P::ptr(fixture.peer_holder), 8) = mount;
        field<uintptr_t>(soldier, 0x210) = mount;
        field<unsigned>(soldier, 0x1f0) = 32;
        const auto descriptor = reinterpret_cast<uintptr_t>(seat_asset);
        clips[758] = reinterpret_cast<uintptr_t>(seat_clip);
        field<unsigned>(clips[758], 0) = 758;
        field<uintptr_t>(clips[758], 4) = descriptor;
        field<unsigned>(descriptor, 0x64) = 18;
        field<float>(descriptor, 0x90) = .5f;
        field<unsigned char>(descriptor, 0x94) = 1;
        field<uintptr_t>(soldier, 0x474) = clips[758];
        field<unsigned>(soldier, 0x1d4) = 758;
        field<unsigned>(soldier, 0x1d8) = 3;
        require(ranged181::drawn(soldier), "Real mounted pre-release marker");
        if (owner) {
            possession_lease.release();
            require(followed(soldier, true) && possession_lease.identity.mount_id == horse_id, "Mounted actor lease");
            state->aiming = 1;
        }
    }
    void name(const char* key) {
        field<unsigned>(r, 4) = field<unsigned>(r, 8) = unsigned(std::strlen(key));
        field<uintptr_t>(r, 0xc) = reinterpret_cast<uintptr_t>(key);
    }
    void setup(bool bow, unsigned seed, unsigned pellets = 1, float ammo = 2.f) {
        std::memset(pool, 0, sizeof pool);
        std::memset(slots, 0, sizeof slots);
        std::memset(allocated, 0, sizeof allocated);
        field<uintptr_t>(p, 0) = battle;
        field<unsigned>(p, 0xc) = 8;
        field<uintptr_t>(p, 0x14) = reinterpret_cast<uintptr_t>(allocated);
        field<uintptr_t>(p, 0x40) = reinterpret_cast<uintptr_t>(slots[0]);
        for (unsigned i = 0; i < 7; ++i)
            field<uintptr_t>(reinterpret_cast<uintptr_t>(slots[i]), 0) = reinterpret_cast<uintptr_t>(slots[i+1]);
        name(bow ? "shogun_arrow" : "shogun_matchlock");
        field<unsigned>(r, 0) = bow ? 3 : 60;
        field<unsigned>(r, 0x10) = 0;
        field<unsigned>(r, 0x4c) = pellets;
        field<unsigned>(r, 0x60) = bow ? 150 : 100;
        field<float>(r, 0x6c) = bow ? 50.f : 200.f;
        field<float>(r, 0xe8) = bow ? 150.f : 100.f;
        field<float>(formation, 0xf78) = ammo;
        field<unsigned char>(formation, 0xead) = 1; // Unit fighting, individual clear.
        field<float>(soldier, 0x390) = 0.f;
        field<unsigned>(soldier, 0x394) = 0;
        field<unsigned>(common, 0x48) = seed;
        launched = depleted = event_random = 0;
    }

    void camera(bool third) {
        state->heartbeat = GetTickCount64();
        third_person152 = third;
        const auto address = P::ptr(fixture.camera);
        const float eye[]{13.25f, 6.1f, -22.75f, 13.55f, 6.12f, -21.75f};
        std::memcpy(reinterpret_cast<void*>(address + 8), eye, sizeof eye);
        ViewRay ray{};
        require(camera_ray(eye, eye+3, ray) && level_camera_up(ray, reinterpret_cast<float*>(address+0x58)),
                "Orthonormal camera before the shoulder offset");
        remember_native_eye78(address);
        remember_owned_eye(address);
        if (third) {
            field<float>(address, 0x10) -= 8.f;
            field<float>(address, 0x1c) -= 8.f;
            // view_camera152 publishes the final shoulder camera over the
            // earlier owned eye. It is an aim ray, never a launch origin.
            remember_owned_eye(address);
        }
        capture_aim_frame(address);
    }
    void request(bool bow, double held) {
        state->fire_request = 1;
        bow_release142 = bow ? bow142::Release{bow_key142(), 11, held} : bow142::Release{};
    }
    void draw_bar() {
        EquipmentStatus81 hud{};
        auto* old = equipment_status81;
        equipment_status81 = &hud;
        const auto cam = P::ptr(fixture.camera);
        // A real click begins a draw. A held aim by itself never does.
        bow_sample142(false, false);
        network_actor_unit_actions(cam);
        require(hud.slot == equipment81::Ranged && hud.bow_power == 0, "No draw on aim alone");
        bow_sample142(true, true);
        bow_input142.began -= .5 * bow_timing142(false).duration;
        network_actor_unit_actions(cam);
        const float shown = hud.bow_power;
        require(shown >= .67f && shown <= 1.f && !state->fire_request,
                "Held shared bow must publish its draw before release");
        const auto session = network_session181;
        network_session181 = 0;
        publish_equipment81(true);
        require(!hud.bow_power, "No meter in unpaired presentation");
        network_session181 = session;
        ++state->lease_generation;
        publish_equipment81(true);
        require(!hud.bow_power, "A new lease cannot inherit the meter");
        --state->lease_generation;
        state->weapon_reload_remaining = .05f;
        publish_equipment81(true);
        require(!hud.bow_power, "No meter while reloading");
        state->weapon_reload_remaining = 0;
        bow_sample142(false, true);
        publish_equipment81(true);
        require(!hud.bow_power && state->fire_request, "Release hides the meter and retains the shot");
        Wire wire{};
        require(ranged181::intent(wire.data()) && !state->fire_request && !ranged181::intent(wire.data()),
                "One physical bow release must make one shot");
        float power{};
        std::memcpy(&power, &wire[7], sizeof power);
        require(power >= shown && power <= 1.f, "Shot lost the displayed draw power");
        equipment_status81 = old;
    }
    void preview() {
        auto& view = network181::published;
        view.world = {};
        view.world.battle = battle;
        view.world.common = common;
        view.world.cohort = 181;
        view.world.mask = 3;
        view.world.tick = 100;
        network_session181 = view.battle.session = P::ptr(battle_session);
        network_slot181 = 1;
        require(network_play181(), "Fixture negotiation");
        network_actor_unit_actions(P::ptr(fixture.camera));
        require(equipment_ranged_selected81() && equipment_personal_override214 &&
                equipment_unit_melee134, "Personal aim override on a melee formation");
        const auto environment_before = fixture.env, actor_before = fixture.actor, unit_before = fixture.actor_unit;
        const auto common_before = fixture.common, phase_before = fixture.phase;
        const auto session_before = battle_session;
        const auto mount_before = std::vector<Bytes>(horse, horse+sizeof horse);
        const auto pool_before = std::vector<Bytes>(pool, pool+sizeof pool);
        const auto accuracy_before = std::vector<Bytes>(accuracy, accuracy+sizeof accuracy);
        const auto providers_before = std::vector<Bytes>(army, army+sizeof army);
        const auto record_before = std::vector<Bytes>(record, record+sizeof record);
        const auto network_before = view.world;
        const auto attempts = cone_shot_total;
        for (unsigned n = 0; n < 3; ++n) {
            next_accuracy90 = 0;
            const auto seq = accuracy_shared90->sequence;
            refresh_accuracy90(soldier);
            require(accuracy_shared90->sequence == seq + 2 && accuracy_shared90->valid &&
                    accuracy_shared90->lease == state->lease_generation &&
                    accuracy_shared90->record == field<unsigned>(r, 0) && accuracy_shared90->half_angle > 0,
                    "Native pre-release cone preview");
        }
        require(fixture.env == environment_before && fixture.actor == actor_before &&
                fixture.actor_unit == unit_before && fixture.common == common_before &&
                fixture.phase == phase_before && session_before == battle_session &&
                !std::memcmp(mount_before.data(), horse, sizeof horse) &&
                !std::memcmp(pool_before.data(), pool, sizeof pool) &&
                !std::memcmp(accuracy_before.data(), accuracy, sizeof accuracy) &&
                !std::memcmp(providers_before.data(), army, sizeof army) &&
                !std::memcmp(record_before.data(), record, sizeof record) &&
                !std::memcmp(&network_before, &view.world, sizeof network_before) &&
                attempts == cone_shot_total && !launched && !depleted,
                "Preview touched gameplay, native RNG, projectiles or multiplayer state");
        view.world = {};
        network_session181 = view.battle.session = 0;
    }
    Wire input(bool bow, double held, bool third) {
        camera(third);
        ViewRay frame{};
        require(read_aim_frame(frame), "Fresh camera sample required");
        require(ranged181::local_record() == r, "Owned shot record required");
        preview();
        const auto before_actor = fixture.actor, before_unit = fixture.actor_unit;
        Wire wire{};
        request(bow, held);
        require(ranged181::intent(wire.data()), "Owner shot request");
        require(!state->fire_request && !ranged181::intent(wire.data()), "Consumed one physical edge");
        require(ranged181::current(wire.data()), "Still current for queue retry");
        state->aiming = 0;
        require(!ranged181::current(wire.data()), "Canceled pending retry on aim loss");
        state->aiming = 1;
        require(before_actor == fixture.actor && before_unit == fixture.actor_unit &&
                field<unsigned>(P::ptr(fixture.queue) + 4, QUEUE_CAPACITY) == 0,
                "Input did not change actor, formation or queue");
        return wire;
    }
    bool apply(const Wire& wire, unsigned tick = 100, unsigned serial = 4, unsigned lease = 0) {
        return ranged181::apply(battle, soldier, formation, tick, serial, wire.data(), lease,
                                {horse_id, field<uintptr_t>(soldier, 0x210) != 0});
    }

    void pistol(unsigned trial) {
        const bool single = trial >= 80 && trial < 86, dual = trial >= 86 && trial < 92;
        const auto rig = reinterpret_cast<uintptr_t>(asset);
        const auto recoil = reinterpret_cast<uintptr_t>(fire_asset);
        const auto aim = single ? L"animations/shogun_animation/battle/men/pistol/pistol_poise/pistol_poise.anim" :
                         dual ? L"animations/shogun_animation/battle/men/pistol/pistol_poise/dual_pistol_poise.anim" : L"";
        const auto shot = single ? L"animations/shogun_animation/battle/men/pistol/pistol_poise/pistol_fire.anim" :
                          dual ? L"animations/shogun_animation/battle/men/pistol/pistol_poise/dual_pistol_fire.anim" : L"";
        field<unsigned>(rig, 0x64) = single ? 41 : dual ? 43 : 11;
        field<unsigned>(recoil, 0x64) = single ? 37 : dual ? 33 : 8;
        field<float>(recoil, 0x90) = single ? .02f : dual ? .12f : .2f;
        field<unsigned>(rig, 8) = std::wcslen(aim);
        field<unsigned>(recoil, 8) = std::wcslen(shot);
        field<uintptr_t>(rig, 16) = reinterpret_cast<uintptr_t>(aim);
        field<uintptr_t>(recoil, 16) = reinterpret_cast<uintptr_t>(shot);
        if (single || dual) {
            ++field<unsigned>(rig, 0x64);
            require(!verified_revolver_profile181(soldier, clips[130], field<float>(recoil, 0x90), 124, 11).aim_clip,
                    "Custom pistol rig inherited stock cadence");
            --field<unsigned>(rig, 0x64);
        }
    }
    bool through_marker(const Wire& wire, unsigned trial, unsigned lease, unsigned cancel = 0) {
        network_pose181::reset();
        const bool single = trial >= 80 && trial < 86, dual = trial >= 86 && trial < 92;
        pistol(trial);
        auto& world = network181::published.world;
        world = {};
        world.battle = battle;
        world.common = common;
        world.cohort = 1100 + trial;
        world.mask = 3;
        auto& actor = world.players[1];
        actor.person = soldier;
        actor.formation = formation;
        const auto mount = field<uintptr_t>(soldier, 0x210);
        actor.locomotion = mount ? mount : soldier;
        const unsigned id = trial == 32 ? 0 : 23;
        const unsigned mount_number = trial == 104 ? 0 : horse_id;
        actor.lease = {id, 7, lease, mount_number, 100, mount && mount_number == 0};
        actor.flags = coop181::Aim;
        actor.controls = FORWARD;
        field<unsigned>(soldier, 0x1c8) = id;
        if (mount) field<unsigned>(mount, 0x1c8) = mount_number;
        auto& active = field<uintptr_t>(soldier, 0x474);
        auto& current_id = field<unsigned>(soldier, 0x1d4);
        auto& frame = field<unsigned>(soldier, 0x1d8);
        active = 0; current_id = frame = 0;
        network181::index_subjects189(world);
        InterlockedExchange(&network181::has_players, 1);
        auto tick = [&](unsigned time) {
            actor.lease.refreshed = actor.pose_tick = world.tick = time;
            field<unsigned>(battle, 0x282bc) = field<unsigned>(common, 0x50) = time;
        };
        auto clock = [&]() { weapon_animation_clock_hook(reinterpret_cast<void*>(soldier), nullptr); };
        unsigned time = 100;
        tick(time);
        // A quick release can arrive in the same native batch as Aim. The
        // stock bow raise spans 51 samples, longer than the 48-tick lease
        // window. The owner continues to refresh aim while the clip plays.
        const bool early = trial == 3 || trial == 4;
        auto& frames = field<unsigned>(uintptr_t(asset), 0x64);
        const auto original_frames = frames;
        if (early) frames = trial == 3 ? 51u : 17u;
        else {
            for (unsigned n = 0; n < 48; ++n) {
                network_pose181::after(actor.locomotion);
                if (mount ? ranged181::drawn(soldier) : active == clips[124]) break;
                clock(); tick(++time);
            }
            require(mount ? ranged181::drawn(soldier) : active == clips[124], "Reached native aim hold");
            if (trial == 5) {
                // A request arriving just as the aim clip cycles must be
                // honored on the newly acquired hold.
                for (unsigned n = 0; n <= frames && active; ++n) clock();
                require(!active, "Native aim hold returned to the rig");
            }
            tick(++time);
        }
        coop181::Action command{};
        command.slot = 1; command.cohort = world.cohort; command.serial = 4; command.tick = time;
        command.actor = id; command.unit = 7; command.lease = lease;
        command.kind = coop181::Kind::Shot; command.count = ranged181::words;
        std::memcpy(command.data, wire.data(), sizeof wire);
        command.tick -= 10; // Delayed, still within the ordered command window.
        actor.controls |= RUN;
        network_pose181::trigger(world, 1, command);
        require(!network_pose181::tracks[1].pending.serial, "Actual shared sprint must block a shot");
        actor.controls &= ~RUN;
        network_pose181::trigger(world, 1, command);
        ++command.serial;
        network_pose181::trigger(world, 1, command);
        network_pose181::resolve(world);
        network_pose181::after(actor.locomotion);
        if (early) {
            require(active == clips[126] && !frame && !launched, "Early trigger must play the raise first");
            for (unsigned n = 0; n < frames + 2 && active != clips[130]; ++n) {
                require(network_pose181::tracks[1].pending.serial == 4 && !launched, "Early trigger lost during raise");
                clock(); tick(++time);
                network_pose181::resolve(world);
                network_pose181::after(actor.locomotion);
            }
            frames = original_frames;
        }
        require(active == clips[mount ? 758 : 130] && frame == (mount ? 3u : 0u) &&
                !launched && !actor.shot_serial, "Single triggered native animation");
        if (!single) {
            clock(); tick(++time);
            network_pose181::resolve(world);
            network_pose181::after(actor.locomotion);
            require(!launched && !actor.shot_serial, "Do not consume before the authored release marker");
        }
        clock(); tick(++time);
        if (cancel == 1) actor.flags = 0;
        if (cancel == 2) actor.lease.generation++;
        if (cancel == 3) current_record = 0;
        if (cancel == 4) network_pose181::reset();
        if (cancel == 5) field<uintptr_t>(P::ptr(holder), 0x60) = 0;
        if (cancel == 6) field<unsigned char>(soldier, 0xf0) = 0;
        if (cancel == 7) field<uintptr_t>(soldier, 0x688) = soldier;
        if (cancel == 8) actor.pose_tick = time - 13;
        const auto at_marker = frame;
        network_pose181::resolve(world);
        network_pose181::trigger(world, 1, command);
        network_pose181::resolve(world);
        network_pose181::after(actor.locomotion);
        const bool ok = actor.shot_serial == 4 && actor.shot_tick == time && frame == at_marker;
        if (!cancel) {
            const auto visual = network_pose181::render_pose(soldier, lease);
            require(visual.released && !visual.drawing && !visual.held &&
                    !network_pose181::render_pose(soldier, lease+1).released,
                    "Only the current lease hides the arrow after a real shot");
            require(!network_pose181::tracks[1].pending.serial, "Recoil cannot queue another trigger");
            require(at_marker == (mount ? 5u : single ? 1u : 2u), "Preserved marker and released exactly once");
            if ((single || dual) && field<unsigned>(soldier, 0x394)) {
                const auto expected_ticks = single ? 25u : 22u;
                for (unsigned n = at_marker + 1; n <= expected_ticks; ++n) {
                    clock(); tick(++time);
                    if (n < expected_ticks)
                        require(active == clips[130] && frame == n + n*11/25,
                                "Verified recoil must keep the 36/25 native clock");
                    else require(active == clips[124] && frame == 0, "Stock poise missing at original recoil tail");
                    network_pose181::resolve(world);
                    network_pose181::after(actor.locomotion);
                }
                frame = single ? 40 : 42;
                clock();
                require(active == clips[124] && frame == 1 && launched == 1 && actor.shot_serial == 4,
                        "Wrap the duplicate poise sample without replaying the shot");
            }
        }
        field<unsigned>(soldier, 0x1c8) = 23;
        if (mount) field<unsigned>(mount, 0x1c8) = horse_id;
        if (cancel == 6) field<unsigned char>(soldier, 0xf0) = 1;
        if (cancel == 7) field<uintptr_t>(soldier, 0x688) = 0;
        field<uintptr_t>(P::ptr(holder), 0x60) = formation;
        field<unsigned>(battle, 0x282bc) = field<unsigned>(common, 0x50) = 100;
        current_record = r;
        InterlockedExchange(&network181::has_players, 0);
        world = {};
        network_pose181::reset();
        return ok;
    }
};

// Send the actual writer output through the shared receiver, native raise,
// release event and projectile pool. The roster, rig and delay are providers.
static void delayed_trigger189(World& w, unsigned seat, bool bow, unsigned count, unsigned gap, float seconds) {
    auto& active = network181::active;
    auto& group = network181::group;
    auto& ground = active.players[seat];
    coop181::Action pose{}, shot{};
    unsigned seq = network181::sender.serial;
    const float rounds = field<float>(w.formation,0xf78);
    auto& step = field<float>(base, 0x15b2448);
    const auto oldstep = step; step = seconds;
    for (unsigned n = 0; n < 90; ++n) {
        const unsigned next = 100 + gap + n;
        field<unsigned>(w.battle,0x282bc) = field<unsigned>(w.common,0x50) = next;
        group.advance(next, 3, 181);
        network181::clear_stale();
        if (!n) {
            bool seen = coop181::visit(w.fixture.queue.data()+4,count,[&](const coop181::Action& a) {
                if (a.kind == coop181::Kind::Pose)pose=a;
                if (a.kind == coop181::Kind::Shot)shot=a;
                network181::receive(seat,a);
            });
            require(seen && shot.serial && pose.serial &&
                network_pose181::tracks[seat].pending.serial == shot.serial,
                "production reader did not arm the owner's exact trigger");
        } else if (n % 3 == 0) {
            pose.tick = 100 + n; pose.serial = ++seq;
            network181::receive(seat,pose);
        }
        network181::travel189.advance(active);
        network_pose181::resolve(active);
        network181::publish();
        network_pose181::after(w.soldier);
        if (launched && ground.shot_tick == next) {
            require(launched==1 && ground.shot_serial == shot.serial && ground.shot_tick == next &&
                field<float>(w.formation,0xf78) == rounds - 1.f &&
                field<float>(w.soldier,0x390)>0, "missing or duplicate native projectile");
            std::cout << "ROUTE seat=" << seat << " weapon=" << (bow?"bow":"matchlock") <<
                " delay=" << gap << " first_batch=100 frame=" << n << " spawn_tick=" << next <<
                " elapsed_to_marker=" << n*step << " count=" << launched << " ammo=" << rounds <<
                "->" << field<float>(w.formation,0xf78) << " reload=" << field<float>(w.soldier,0x390) << "\n";
            // Subsequent heartbeat poses must not fire the same serial again.
        }
        if (launched && next-ground.shot_tick >= 3) break;
        weapon_animation_clock_hook(reinterpret_cast<void*>(w.soldier),nullptr);
    }
    require(launched == 1 && ground.shot_serial == shot.serial &&
            field<float>(w.formation,0xf78) == rounds-1.f,"Trigger did not yield exactly one shot");
    step = oldstep;
    field<unsigned>(w.battle,0x282bc) = field<unsigned>(w.common,0x50) = 100;
    field<uintptr_t>(w.common, 0xe0) = 0;
    field<uintptr_t>(w.soldier,0x474) = 0;
    field<unsigned>(w.soldier,0x1d4) = field<unsigned>(w.soldier,0x1d8) = 0;
    network181::reset();
}

// Use the real writer and grant checks for the local side of both weapons.
// The fixture has no player window, lobby or second process.
static void shared_clicks(World& w, unsigned gap = 0, float seconds = 0.f) {
    auto& view = network181::published;
    auto& writer = network181::sender;
    input_window = CreateWindowExW(0,L"STATIC",L"Shot fixture",0,0,0,0,0,
                                   HWND_MESSAGE,nullptr,GetModuleHandleW(nullptr),nullptr);
    require(input_window != nullptr, "Message-only owner fixture");
    unsigned identity[2]{}, local{};
    const auto session = P::ptr(w.battle_session), roster = session + 0x58ef4;
    field<uintptr_t>(session, 0x2be50) = uintptr_t(&local);
    field<uintptr_t>(w.battle, 0x281e4) = uintptr_t(identity);
    field<unsigned char>(roster, 0xf4) = 1;
    field<unsigned char>(roster + 0xf8, 0xf4) = 0x10;
    field<unsigned>(roster, 8) = 41;
    field<unsigned>(roster + 0xf8, 8) = 42;
    network_session181 = session;
    for (unsigned seat : {0u, 1u}) for (bool bow : {true, false}) {
        network_slot181 = identity[0] = seat;
        identity[1] = 1 - seat;
        local = 41 + seat;
        const auto owner = roster + seat * 0xf8;
        field<unsigned>(roster + (1-seat)*0xf8, 0x9c) = 0;
        field<unsigned>(owner, 0x98) = field<unsigned>(owner, 0x9c) = 1;
        field<uintptr_t>(owner, 0xa0) = P::ptr(w.holder);
        w.setup(bow, 23);
        w.camera(seat != 0);
        view = {}; writer = {};
        view.battle = writer.battle = coop_native_route::current_battle();
        view.mask = view.world.mask = writer.mask = 3;
        view.tick = view.world.tick = 100;
        view.digest = view.world.cohort = 55;
        view.build = 181;
        view.world.battle = w.battle;
        view.world.common = w.common;
        writer.slot = network_slot181; writer.nonce = 7;
        uintptr_t index[2]{state->actor_id, w.soldier}, table[0x54/4]{};
        const auto old = field<unsigned>(uintptr_t(w.asset), 0x64);
        if (gap) {
            table[0x48/4] = uintptr_t(index); table[0x4c/4] = 1; table[0x50/4] = UINT_MAX;
            field<uintptr_t>(w.common, 0xe0) = uintptr_t(table);
            auto& group = network181::group;
            auto& active = network181::active;
            network_pose181::reset();
            group = {}; active = {}; network181::travel189 = {};
            network181::session = view.battle;
            group.advance(100, 3, 181);
            for (unsigned turn : {1u,2u}) for (unsigned i : {0u,1u}) {
                coop181::Action hello{};
                hello.build = 181; hello.nonce = 7 + i; hello.cohort = group.digest;
                hello.slot = i; hello.serial = turn; hello.tick = 100;
                hello.kind = coop181::Kind::Hello; hello.count=2;
                hello.data[0] = coop181::version; hello.data[1] = 3;
                network181::receive(i,hello);
            }
            require(group.ready(),"symmetric native handshake failed");
            view.digest = view.world.cohort = group.digest;
            writer.nonce = 7 + seat; writer.serial = 2;
            field<unsigned>(uintptr_t(w.asset),0x64) = bow ? 51u : 17u;
            field<uintptr_t>(w.soldier,0x474) = 0;
            field<unsigned>(w.soldier,0x1d4) = field<unsigned>(w.soldier,0x1d8) = 0;
            field<unsigned short>(w.soldier,0x64) = 0;
        }
        if (seat) {
            // An old generation can still be on screen while our new Begin
            // is in flight. Only the current generation may be emitted.
            auto& stale = view.world.players[seat];
            stale.person = stale.locomotion = w.soldier;
            stale.formation = w.formation;
            stale.lease = {state->actor_id, state->unit_id, state->lease_generation + 1, 0, 90};
            writer.begun = true;
            writer.generation = state->lease_generation;
            writer.begin_tick = view.tick - 10;
        }
        network181::index_subjects189(view.world);
        InterlockedExchange(&network181::has_players, seat ? 1 : 0);
        require(network_play181() && network_owner181(), "Current native seat and controller");
        // An input-only rig supplies the four kneeling clips. The owner
        // uses the production button-to-command path on either native seat.
        const bool test_kneel = !gap && !bow;
        uintptr_t rig194[4][4]{};
        if (test_kneel) {
            w.provide(0x15c530, reinterpret_cast<void*>(&kneel_available194));
            unsigned i = 0;
            for (unsigned clip : {106u, 127u, 132u, 138u}) {
                rig194[i][0] = clip;
                rig194[i][1] = uintptr_t(w.asset);
                w.clips[clip] = uintptr_t(rig194[i++]);
            }
        }
        network_actor_unit_actions(P::ptr(w.fixture.camera));
        require(equipment_ranged_selected81(), "Ranged override while the formation is in melee");
        w.fixture.clear_queue();
        // The primary unit and camera are unchanged. An auxiliary RTS list
        // is not a second soldier. Shift is suppressed by personal aim.
        field<unsigned>(fixture_group100, 8) = seat;
        state->input = seat ? LEFT : LEFT | RUN;
        const auto walk = personal_travel_input91(unsigned(state->input), walk_only173(), false);
        require(walk == LEFT && followed(w.soldier, false, false), "Effective aim travel and lease");
        if (bow) w.draw_bar();
        // The window can observe both mouse buttons before the next equipment
        // publication switches the UI out of the formation's melee stance.
        state->aiming = 0;
        network_actor_unit_actions(P::ptr(w.fixture.camera));
        require(equipment_unit_melee134 && !equipment_personal_override214 && !equipment_ranged_selected81(),
                "Fixture requires a fighting formation before personal aim");
        network_session181 = 0;
        require(!equipment_fire_input189(), "Unpaired presentation must not activate a weapon");
        network_session181 = session;
        ++equipment_lease81;
        require(!equipment_fire_input189(), "Do not inherit an old selection");
        --equipment_lease81;
        equipment_ammo_inflight81 = 1;
        require(!equipment_fire_input189(), "An ammo switch must finish first");
        equipment_ammo_inflight81 = 0;
        network181::display(state->lease_generation, 1);
        require(!equipment_fire_input189(), "A QTE owns this click");
        network181::display(state->lease_generation, 0);
        state->aiming = 1;
        bow_sample142(false, false);
        weapon_mouse143(WM_LBUTTONDOWN, equipment_fire_input189());
        network_actor_unit_actions(P::ptr(w.fixture.camera));
        equipment_requests81 = {state->lease_generation, 0, 0, true};
        require(personal_sneak173() == test_kneel, "Online crouch capability did not follow the actor rig");
        bow_sample142(true, equipment_fire_input189());
        require(bow ? bow_input142.drawing : state->fire_request != 0,
                "Lost a simultaneous aim and trigger before equipment refresh");
        network181::outgoing(false, walk);
        if (bow) {
            aim_frame.tick -= 251;
            weapon_mouse143(WM_LBUTTONUP, true);
            network181::outgoing(false, walk);
            require(state->fire_request, "Retain bow power across a delayed view");
            w.camera(seat != 0);
        } else weapon_mouse143(WM_LBUTTONUP, true);
        network181::outgoing(false, walk);
        network181::outgoing(false, walk);
        unsigned begins{}, aims{}, shots{};
        const auto count = field<unsigned>(P::ptr(w.fixture.queue)+4, QUEUE_CAPACITY);
        const bool encoded = coop181::visit(w.fixture.queue.data()+4, count, [&](const coop181::Action& a){
            require(a.slot == writer.slot && a.actor == state->actor_id && a.unit == state->unit_id &&
                    a.lease == possession_lease.generation, "Native sender retained the wrong identity");
            if (a.kind == coop181::Kind::Begin) ++begins;
            if (a.kind == coop181::Kind::Pose && (a.data[3]&coop181::Aim)) {
                ++aims;
                require(bool(a.data[3]&coop181::Crouch) == test_kneel, "Missing or unsupported ordered crouch");
            }
            if (a.kind == coop181::Kind::Shot) {
                ++shots;
                require(ranged181::current(a.data), "Queued shot differs from the active weapon");
                local = 42 - seat;
                require(!network_owner181() && !network181::send(view, a.kind, a.data, a.count),
                        "Seat change must revoke weapon authority");
                local = 41 + seat;
                field<unsigned>(owner, 0x9c) = 0;
                require(!network_owner181() && !network181::send(view, a.kind, a.data, a.count),
                        "Grant transfer must revoke weapon authority");
                field<unsigned>(owner, 0x9c) = 1;
            }
        });
        require(encoded && begins == 1 && aims == 1 && shots == 1 && !state->fire_request,
                "One current Begin, Aim and ordered shot per click");
        equipment_requests81 = {};
        if (test_kneel) {
            for (unsigned clip : {106u, 127u, 132u, 138u}) w.clips[clip] = 0;
            network_actor_unit_actions(P::ptr(w.fixture.camera));
            require(!equipment_crouch_supported81, "Lost kneel rig retained old support");
        }
        if (gap) {
            delayed_trigger189(w, seat, bow, count, gap, seconds);
            field<unsigned>(uintptr_t(w.asset),0x64) = old;
        }
        w.fixture.clear_queue();
        field<unsigned>(fixture_group100, 8) = 0;
        state->input = 0;
    }
    view = {}; writer = {};
    network181::index_subjects189(view.world);
    InterlockedExchange(&network181::has_players, 0);
    network_session181 = 0;
    field<uintptr_t>(session, 0x2be50) = field<uintptr_t>(w.battle, 0x281e4) = 0;
    DestroyWindow(input_window);
    input_window = nullptr;
}

static void rejection(World& w) {
    w.setup(false, 23);
    const Wire good = w.input(false, 0, false);
    Wire scratch{};
    w.request(false, 0);
    state->aiming = 0;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Aim release cancels the shot");
    state->aiming = 1;
    w.request(false, 0);
    ++state->lease_generation;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Stale owner generation");
    --state->lease_generation;
    w.request(false, 0);
    w.fixture.units[0] = 0;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Foreign primary selection");
    w.fixture.units[0] = w.formation;
    w.request(false, 0);
    ++field<unsigned>(w.soldier, 0x1c8);
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Recycled soldier");
    --field<unsigned>(w.soldier, 0x1c8);
    w.request(false, 0);
    aim_frame.tick -= 251;
    require(!ranged181::intent(scratch.data()) && state->fire_request, "Stale view must wait for a fresh sample");
    w.camera(false);
    require(ranged181::intent(scratch.data()) && !state->fire_request, "Refresh resumes the same edge once");
    w.request(false, 0);
    ++aim_frame.lease101;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Wrong lease rejected");
    w.camera(false);
    w.request(false, 0);
    ++owned_eye_channel.value.actor;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Wrong eye rejected");
    w.camera(false);
    w.request(false, 0);
    owned_eye_channel.value.tick -= 251;
    require(!ranged181::intent(scratch.data()) && state->fire_request, "Do not fire from a stale eye");
    ranged181::waiting_view.started -= 251;
    w.camera(false);
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Do not replay an old click");
    w.request(false, 0);
    InterlockedIncrement(&aim_sequence);
    require(!ranged181::intent(scratch.data()) && state->fire_request, "Do not fire from an unfinished camera update");
    InterlockedIncrement(&aim_sequence);
    state->aiming = 0;
    require(!ranged181::intent(scratch.data()) && !state->fire_request, "Aim loss retires the waiting click");
    state->aiming = 1;
    w.camera(false);
    w.request(true, .5);
    require(!ranged181::intent(scratch.data()), "Bow release cannot become firearm attack");
    require(!w.apply(good, 99) && !w.apply(good, 100, 0), "Old tick or empty serial");
    for (auto pair : {std::pair<unsigned,unsigned>{0, 2}, {1, bits(4.f)}, {2, 0x7fc00000u},
                      {3, 0x7f800000u}, {4, bits(5.f)}, {5, bits(-1.f)}, {6, bits(3.f)},
                      {7, bits(.5f)}, {7, bits(1.1f)}, {7, 0xff800000u}}) {
        auto copy = good;
        copy[pair.first] = pair.second;
        require(!w.apply(copy), "Bad wire request admitted");
    }
    field<uintptr_t>(w.soldier, 0x688) = w.soldier;
    require(!w.apply(good), "Personal melee blocks fire");
    field<uintptr_t>(w.soldier, 0x688) = 0;
    field<uintptr_t>(w.soldier, 0x18) = w.soldier;
    require(!w.apply(good), "Climbing pipe cannot fire");
    field<uintptr_t>(w.soldier, 0x18) = 0;
    field<unsigned char>(w.soldier, 0xa2) = 1;
    require(!w.apply(good), "Airborne soldier cannot fire");
    field<unsigned char>(w.soldier, 0xa2) = 0;
    field<unsigned>(w.soldier, 0x1f0) = 12;
    require(!w.apply(good), "Recovery blocks fire");
    field<unsigned>(w.soldier, 0x1f0) = 0;
    field<unsigned short>(w.soldier, 0x64) = 0x8000;
    require(!w.apply(good), "Native solver rejected rearward shot");
    field<unsigned short>(w.soldier, 0x64) = 0;
    field<float>(w.formation, 0xf78) = 1;
    const auto station = field<uintptr_t>(w.formation, 0xb9c);
    field<uintptr_t>(w.formation, 0xb9c) = 0;
    require(!w.apply(good), "Missing last-round event subject before ammo debit");
    field<uintptr_t>(w.formation, 0xb9c) = station;
    field<float>(w.formation, 0xf78) = 2;
    for (const unsigned member : {0x2a4u, 0xb9cu, 0xed4u}) {
        auto& value = field<uintptr_t>(w.formation, member);
        const auto saved = value;
        value = 0;
        require(!w.apply(good), "Missing native accuracy or reload provider");
        value = saved;
    }
    require(!launched && !depleted && field<unsigned>(w.common, 0x48) == 23 &&
            field<float>(w.formation, 0xf78) == 2 && field<float>(w.soldier, 0x390) == 0,
            "Rejected release mutated simulation");
    w.setup(true, 23);
    w.request(true, .5);
    ++bow_release142.key.lease;
    require(!ranged181::intent(scratch.data()), "Stale bow release rejected");
    w.request(false, 0);
    require(!ranged181::intent(scratch.data()), "Bow press cannot fire an unbound shot");
}

static void matrix(World& w, std::istream* input, std::ostream* output) {
    accuracy90::Status view_status{};
    accuracy_shared90 = &view_status;
    if (input) {
        // The observing peer has no lease at all. Its input globals cannot
        // contribute to shared shot geometry, ownership, or effects.
        possession_lease.release();
        possessed = unit = environment = 0;
        InterlockedExchange(&network_actor_lease, 0);
        state = nullptr;
        enabled = 0;
    } else { shared_clicks(w); rejection(w); }
    unsigned accepted{};
    for (unsigned i = 0; i < 128; ++i) {
        const bool seated = i >= 96, thrown = i >= 64 && i < 80, revolver = i >= 80 && i < 92;
        const bool bow = (i < 64 || seated) && (i % 4) != 0;
        const unsigned seed = 181u + i*0x11111u;
        const unsigned pellets = bow || thrown || revolver || seated || !(i & 4) ? 1u : 3u;
        const float ammo = revolver ? float(6 - (i - 80)%6) : (i & 8) ? 1.f : 2.f;
        w.setup(bow, seed, pellets, ammo);
        field<unsigned>(w.r, 0xa0) = revolver ? 0 : 1;
        // A stationary siege surface differs from a live climbing pipe.
        const bool wall = i >= 32 && i < 64;
        const bool protected_position = wall && i < 48;
        w.station[0x219] = protected_position ? 0 : 1;
        field<unsigned>(reinterpret_cast<uintptr_t>(w.army), 0x280) = (i & 4) ? 1 : 0;
        field<uintptr_t>(w.soldier, 0x10) = wall ? reinterpret_cast<uintptr_t>(w.station) : 0;
        field<unsigned>(w.soldier, 0x1c) = wall ? 8 : 0;
        if (thrown) {
            const char* names[]{"blinding_grenade","shogun_fire_bomb","shogun_rocket","shogun_handmortar"};
            w.name(names[i%4]);
            field<unsigned>(w.r, 0x10) = (i%4 >= 2);
            field<float>(w.r, 0x6c) = i%4 >= 2 ? 70.f : 23.f;
            require(native_personal_kind(w.r) == PersonalWeaponKind::Thrown, "Personal throw family");
        }
        const auto rounds = revolver ? (i-80)%6 : 0;
        if (revolver) {
            w.name(i >= 86 ? "boshin_officer_revolver" : "boshin_revolver");
            field<unsigned>(w.soldier, 0x394) = rounds ? 6-rounds : 0;
        }
        if (i == 96) w.seat(!input);
        if (seated) {
            w.name(bow ? "shogun_arrow_rider" : "shogun_carbine");
            field<uintptr_t>(w.soldier, 0x474) = w.clips[758];
            field<unsigned>(w.soldier, 0x1d4) = 758;
            field<unsigned>(w.soldier, 0x1d8) = 3;
        }
        const auto camera_lease = possession_lease.generation;
        Wire wire{};
        if (input) {
            for (auto& word : wire) require(bool(*input >> word), "Read exact owner frame");
        } else {
            if (i == 96) {
                w.camera(false);
                w.request(false, 0);
                field<unsigned>(w.soldier, 0x1d8) = 2;
                require(!ranged181::intent(wire.data()) && state->fire_request, "Early mounted click waits for draw");
                field<unsigned>(w.soldier, 0x1d8) = 3;
            }
            const bool socket = i==1 || i==96 || i==97;
            const bool metadata = i==16;
            if (socket) {
                const unsigned held = seated ? 758 : 124;
                field<unsigned>(w.soldier, 0x1d4) = held;
                field<uintptr_t>(w.soldier, 0x474) = w.clips[held];
                pose_saved = true;
                pose_actor = w.soldier;
                pose_unit = w.formation;
                pose_actor_id = possession_lease.identity.actor_id;
                pose_unit_id = possession_lease.identity.unit_id;
                pose_environment = w.battle;
                pose_tick = GetTickCount64();
                pose_generation181 = camera_lease;
                pose_clip181 = held;
                pose_arrow_valid = bow;
                pose_carbine_valid = !bow;
                const float location[3]{13.5f, 6.f, -22.25f};
                std::memcpy(bow ? pose_arrow_world : pose_carbine_world, location, sizeof location);
                float point[3]{};
                third_person152 = 0;
                ++pose_generation181;
                require(!ranged181::socket(native_personal_kind(w.r), seated, point), "Old socket lease");
                --pose_generation181;
                ++pose_clip181;
                require(!ranged181::socket(native_personal_kind(w.r), seated, point), "Old socket animation");
                --pose_clip181;
                pose_tick -= 260;
                require(!ranged181::socket(native_personal_kind(w.r), seated, point), "Expired socket frame");
                pose_tick = GetTickCount64();
            }
            const auto asset = reinterpret_cast<uintptr_t>(w.fire_asset);
            if (metadata) {
                field<float>(asset,0xf8)=.25f;
                field<float>(asset,0xfc)=1.5f;
                field<float>(asset,0x100)=.5f;
                field<unsigned char>(asset,0x104)=1;
            }
            wire = w.input(bow, bow ? (i % 4 - 1u) * (seated ? .25 : .5) : 0., (i & 16) != 0);
            if (socket || metadata)
                require(wire[4]==bits(.25f) && wire[5]==bits(1.5f) && wire[6]==bits(.5f),
                        "Verified held socket or native third-person marker was not transmitted");
            pose_saved = pose_arrow_valid = pose_carbine_valid = false;
            field<unsigned char>(asset,0x104)=0;
            if (output) {
                for (auto word : wire) *output << word << ' ';
                *output << '\n';
            }
        }
        // Restore global numeric modes even after a rejected duplicate.
        const auto original_sse = _mm_getcsr();
        const auto original_x87 = ranged181::x87_control();
        const unsigned rounding = input ? 3u - i%4u : i%4u;
        const auto sse = (original_sse & ~0x6000u) | (rounding << 13);
        const auto x87 = static_cast<unsigned short>((original_x87 & ~0xc00u) | (rounding << 10));
        _mm_setcsr(sse);
        ranged181::set_x87_control(x87);
        const auto before = cone_shot_total;
        const auto old_tags = friendly_registry109.next;
        const auto old_shots = w.fixture.status.shots_spawned;
        const auto old_sequence = view_status.sequence;
        latest_arrow107 = {};
        const bool late = i < 64 ? (i & 32) != 0 : (i & 8) != 0;
        if (seated) {
            const auto mount = reinterpret_cast<uintptr_t>(w.horse);
            field<unsigned>(w.soldier, 0x1d8) = 5;
            w.rider = 0;
            require(!w.apply(wire), "Broken horse link");
            w.rider = w.soldier;
            field<unsigned short>(mount, 0x64) = 0x8000;
            require(!w.apply(wire), "Shot behind the horse");
            field<unsigned short>(mount, 0x64) = 0;
            field<unsigned>(w.soldier, 0x1d8) = 2;
            require(!w.apply(wire), "Mounted release must reach its marker");
            field<unsigned>(w.soldier, 0x1d8) = 5;
        }
        const unsigned lease = input ? 93 : camera_lease + unsigned(late);
        if (i == 0 || i == 3 || i == 97) for (unsigned reason = 1; reason <= 8; ++reason) {
            require(!w.through_marker(wire, i, lease, reason) && !launched && !depleted &&
                    field<unsigned>(w.common, 0x48) == seed && field<float>(w.formation, 0xf78) == ammo,
                    "Canceled, stale, dead, engaged or reassigned shooter consumed a shot");
        }
        const bool ok = w.through_marker(wire, i, lease);
        if (!ok) std::cerr << "Rejected shot " << i << " launches " << launched << " provider errors "
                           << accuracy_error_total90 << " spent " << field<float>(w.formation,0xf78)
                           << " remaining " << field<float>(w.soldier,0x390) << " rng "
                           << field<unsigned>(w.common,0x48) << '\n';
        require(ok, "Shot must be accepted");
        ++accepted;
        if (!revolver || rounds == 5) require(!w.apply(wire), "Reload blocks second shot");
        require(_mm_getcsr() == sse && ranged181::x87_control() == x87, "Restore caller numeric mode");
        _mm_setcsr(original_sse);
        ranged181::set_x87_control(original_x87);
        require(cone_shot_total == before + 1 && !cone_error_total, "Production dispersion hook");
        const bool local = !input && !late;
        const auto& display = w.fixture.status;
        require(display.shots_spawned == old_shots + unsigned(local) &&
                view_status.sequence == old_sequence + 2*int(local), "An observer received another camera's shot");
        if (local) require(!display.shot_error && display.direct_fire && display.shot_thread == GetCurrentThreadId() &&
                           display.ammo_before == ammo && display.ammo_after == ammo-1.f &&
                           view_status.valid && view_status.lease == camera_lease &&
                           view_status.record == field<unsigned>(w.r, 0) && view_status.half_angle > 0.f,
                           "Current owner's release did not publish its shot, actual ammunition and cone");
        const auto view = arrow_shot107();
        require(friendly_registry109.next == old_tags + (local ? pellets : 0) && !friendly_errors109,
                "Tag only the current camera's accepted native projectiles");
        require(local && bow ? view.lease == camera_lease && view.pool == w.p &&
                view.id == field<unsigned>(w.allocated[0], 4) : !view.lease,
                "Follow the native arrow only for its current owner");
        require(field<unsigned>(w.common, 0x48) == advance_rng(seed, 3 + pellets*2), "Native RNG path");
        const auto draw = field<unsigned>(w.common, 0x48) >> 16;
        require(event_random == bits(float(draw) * field<float>(base, 0x15c25e0)),
                "Event used the native final draw");
        const float power = bow ? bow142::factor((i % 4 - 1u) * .5, 1.f) : 1.f;
        require(wire[7] == bits(power), "Draw power must match the solo curve");
        const float duration = (protected_position ? 5.f : 7.5f) - ((i & 4) ? 1.5f : 0.f);
        const float reload = !revolver ? duration : rounds == 5 ? duration + 3.f : 0.f;
        require(field<float>(w.formation, 0xf78) == ammo - 1.f &&
                std::abs(field<float>(w.soldier, 0x390) - reload) < .0001f &&
                field<unsigned>(w.soldier, 0x394) == (revolver?5-rounds:0),
                "Native debit and reload schedule");
        require(launched == 1 && depleted == unsigned(ammo == 1.f) &&
                field<unsigned>(w.p, 0x10) == pellets && field<unsigned>(w.p, 0x4c) == pellets,
                "Native events or projectiles differ");
        std::cout << i << ' ' << field<unsigned>(w.common, 0x48) << ' ' << event_random << ' '
                  << field<unsigned>(w.formation, 0xf78) << ' ' << field<unsigned>(w.soldier, 0x390);
        for (unsigned k = 0; k < pellets; ++k) {
            const auto slot = w.allocated[k];
            require(slot == reinterpret_cast<uintptr_t>(w.slots[k]) &&
                    field<uintptr_t>(slot, 0x1c) == w.soldier, "Owner ID and pool order");
            float squared = 0;
            for (unsigned axis = 0; axis < 3; ++axis) {
                const auto speed = field<float>(slot, 0x8c + 4*axis);
                squared += speed * speed;
            }
            require(std::abs(std::sqrt(squared) - field<float>(w.r, 0x6c)*power) < .01f,
                    "Shot strength must reach the native projectile");
            for (unsigned axis = 0; axis < 3; ++axis)
                std::cout << ' ' << field<unsigned>(slot, 0x74 + 4*axis)
                          << ' ' << field<unsigned>(slot, 0x8c + 4*axis);
        }
        std::cout << '\n';
    }
    accuracy_shared90 = nullptr;
    std::cout << "PASS " << accepted << " shared shot transactions\n";
}
} // namespace shot_test181

#ifndef S2_REPLAY_VIEW_FIXTURE193
#ifndef S2UP_REPLAY_RANGED_FIXTURE185
int main(int argc, char** argv) {
    SetUnhandledExceptionFilter(&fault100);
    try {
        require(argc == 1 || argc == 4, "Optional arguments are stock|reviewed write|read path");
        const bool paired = argc == 4;
        const std::string profile = paired ? argv[1] : "";
        const std::string mode = paired ? argv[2] : "";
        require(!paired || profile == "stock" || profile == "reviewed", "Unknown game profile");
        require(!paired || mode == "read" || mode == "write", "Unknown peer role");
        shot_test181::World world(!paired ? nullptr : profile == "stock" ? engine170::stock_sha : engine170::bugfix_sha);
        std::ifstream in;
        std::ofstream out;
        if (mode == "read") { in.open(argv[3]); require(bool(in), "Read saved frame plan"); }
        if (mode == "write") { out.open(argv[3]); require(bool(out), "Write frame plan"); }
        shot_test181::matrix(world, in.is_open() ? &in : nullptr, out.is_open() ? &out : nullptr);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
#endif
#endif
