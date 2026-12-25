#include "../../../common/coop_protocol181.h"
#pragma once

// The stock BCQ registry resolves actors by engine ID. Use the native writer
// and the normal outgoing battle queue. The local camera never applies orders.
namespace actor_orders {
struct Point {
    float x{}, y{}, z{};
    uintptr_t surface{};
    unsigned surface_id{};
};
static_assert(sizeof(Point) == 20, "Native actor order point layout");

static bool ground_point(uintptr_t battle, uintptr_t common, float x, float z, Point& point) {
    if (!battle || !common || !command100::finite({x, 0, z})) return false;
    const auto manager = field<uintptr_t>(common, 0xb8);
    if (!manager || field<uintptr_t>(manager, 0) != battle) return false;
    const float target[]{x, z};
    // Native 37c010 calls 359070 with no surface for plain ground. Both
    // surface fields are zero on success. The native writer encodes those zeros.
    reinterpret_cast<MoveParameters>(base + 0x37c010)(reinterpret_cast<void*>(manager), &point, target, 0, 1, 0);
    return command100::finite({point.x, point.y, point.z});
}
using WriteActor = void*(__cdecl*)(void*, const void*);
using WriteScalar = void(__thiscall*)(void*, unsigned, const void*, int);

static bool submit(uintptr_t battle, uintptr_t actor, const Point* destination, float speed = 0) {
    if (!actor || !field<unsigned>(actor, 0x1c8) || !native_battle_has_network(battle)) return false;
    const auto queue = field<uintptr_t>(battle, 0x28048);
    const auto key = field<unsigned>(base, destination ? 0x192d448 : 0x193159c);
    const auto handler = base + (destination ? 0x2a75c0 : 0x2a7400);
    const auto table = field<uintptr_t>(base, 0x18d9000);
    const auto count = field<unsigned>(base, 0x18d9004);
    if (!queue || !key || !table || !count || count > 4096) return false;
    unsigned flags = 0;
    bool found = false;
    for (unsigned i = 0; i < count; ++i) {
        const auto entry = table + i * 28;
        if (field<unsigned>(entry, 0) != key) continue;
        if (found || field<uintptr_t>(entry, 0x14) != handler) return false;
        flags = field<unsigned char>(entry, 0x10);
        found = true;
    }
    if (!found || (destination && (!std::isfinite(speed) || speed <= 0 || speed > 100 ||
        !command100::finite({destination->x, destination->y, destination->z})))) return false;

    alignas(16) unsigned char packet[QUEUE_CAPACITY + 4]{}, context[16]{};
    reinterpret_cast<ContextConstructor>(base + 0x1cc200)(context, packet, key, flags);
    reinterpret_cast<WriteActor>(base + 0x285b30)(context, reinterpret_cast<const void*>(actor));
    if (destination) {
        const unsigned mode = 1;
        const auto scalar = reinterpret_cast<WriteScalar>(base + 0x3428c0);
        reinterpret_cast<WriteActor>(base + 0x285990)(context, destination);
        scalar(context, 4, &mode, sizeof mode);
        scalar(context, 8, &speed, sizeof speed);
    }
    reinterpret_cast<NativeCleanup>(base + 0x1d0d40)(context);
    auto& used = field<unsigned>(queue + 4, QUEUE_CAPACITY);
    // The network envelope is smaller than the local command queue.
    const auto bytes=field<unsigned>(reinterpret_cast<uintptr_t>(packet),QUEUE_CAPACITY);
    if(used>coop181::wire_bytes || bytes>coop181::wire_bytes-used)return false;
    return append_packet(reinterpret_cast<unsigned char*>(queue + 4), used, packet,
                         field<unsigned>(reinterpret_cast<uintptr_t>(packet), QUEUE_CAPACITY), key);
}
struct Steering {
    static constexpr float lead = 3.f;
    static constexpr float renew_distance = lead * .5f;
    // Allow several native battle ticks for a newly queued task to arrive.
    static constexpr uint64_t missing_task_retry_ms = 400;

    unsigned input{};
    float yaw{}, target_x{}, target_z{};
    uint64_t retry_at{};
    unsigned attempted_tick{};
    bool attempted{};

    bool renew(unsigned next_input, float next_yaw, float x, float z,
               bool task_present, uint64_t now, unsigned tick) const {
        // Commands queued faster than the simulation can consume them only
        // replace the same native task. Keep the latest input for the next tick.
        if (attempted && attempted_tick == tick) return false;
        if (!input || input != next_input ||
            std::abs(std::remainder(next_yaw - yaw, 6.2831853f)) > .2f) return true;
        const float dx = target_x - x, dz = target_z - z;
        return dx * dx + dz * dz <= renew_distance * renew_distance ||
               (!task_present && now >= retry_at);
    }

    void begin_attempt(unsigned tick) {
        attempted_tick = tick;
        attempted = true;
    }

    void accepted(unsigned next_input, float next_yaw, float x, float z, uint64_t now) {
        input = next_input;
        yaw = next_yaw;
        target_x = x;
        target_z = z;
        retry_at = now + missing_task_retry_ms;
    }
};

enum class MoveResult { Sent, InvalidGround, QueueRejected };

// Only the sender on the owning window thread changes this state. A rejected
// packet leaves it untouched so a stop or release can be retried.
struct Stream {
    unsigned generation{};
    bool moving{};

    bool update(uintptr_t battle, uintptr_t actor, unsigned lease, const Point* destination, float speed = 0) {
        if (!lease || (moving && lease != generation)) return false;
        if (!destination && !moving) return true;
        if (!submit(battle, actor, destination, speed)) return false;
        generation = lease;
        moving = destination != nullptr;
        return true;
    }

    MoveResult move_on_ground(uintptr_t battle, uintptr_t common, uintptr_t actor,
                             unsigned lease, float x, float z, float speed) {
        Point point{};
        if (!ground_point(battle, common, x, z, point)) return MoveResult::InvalidGround;
        return update(battle, actor, lease, &point, speed) ? MoveResult::Sent : MoveResult::QueueRejected;
    }
};
} // namespace actor_orders
