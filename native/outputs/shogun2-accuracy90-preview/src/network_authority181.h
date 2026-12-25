#pragma once

// A campaign role is not an ownership grant. The local seat and the unit's
// current holder must agree, including while a gift is changing hands.
namespace network_authority181 {
constexpr unsigned no_slot = UINT_MAX;

static uintptr_t roster(uintptr_t battle, unsigned& count) {
    const auto root = field<uintptr_t>(base, 0x1bc8180);
    if (!battle || !root || field<uintptr_t>(root, 0x110) != battle ||
        field<unsigned char>(battle, 0x28254)) return 0;
    const auto session = field<uintptr_t>(battle, 0x28248);
    if (!session) return 0;
    const auto players = session + 0x58ef4;
    count = field<unsigned>(players, 0x7c0);
    return count && count <= 8 ? players : 0;
}

// Transport is available before local army identity or gifts are assigned.
// Both native ef2040 (cached local index) and f27ab0 (A6 sender) pass the
// controller's own connection ID to eec830 on the session's player roster.
// A connection may introduce itself. It never grants possession authority.
static bool transport_slot(uintptr_t battle, unsigned& slot) {
    slot = no_slot;
    __try {
        unsigned count{};
        const auto players = roster(battle, count);
        if (!players) return false;
        const auto session = field<uintptr_t>(battle, 0x28248);
        const auto controller = field<uintptr_t>(session, 0x2be50);
        if (!controller) return false;
        const auto connection = field<unsigned>(controller, 0);
        using Resolve = unsigned(__thiscall*)(const void*, const unsigned*);
        const auto found = reinterpret_cast<Resolve>(base + 0xeec830)(
            reinterpret_cast<const void*>(players), &connection);
        if (found >= count) return false;
        // eec830 returns the first matching participant. Require one unique,
        // non-disabled record just as the receive-side attribution does.
        for (unsigned i = 0; i < count; ++i) {
            const auto player = players + i * 0xf8;
            const auto flags = field<unsigned char>(player, 0xf5);
            const bool matches = (flags & 6) == 6 && field<unsigned>(player, 8) == connection;
            if (matches != (i == found) || (matches && (flags & 0x10))) return false;
        }
        slot = found;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static bool local_slot(uintptr_t battle, unsigned& slot) {
    slot = no_slot;
    __try {
        unsigned count{};
        const auto players = roster(battle, count);
        if (!players) return false;
        const bool spectator = field<unsigned char>(battle, 0x281e9) != 0;
        unsigned local_key{};
        if (!spectator) {
            const auto identity = field<uintptr_t>(battle, 0x281e4);
            if (!identity) return false;
            const auto high = field<unsigned>(identity, 0), low = field<unsigned>(identity, 4);
            if (high > 15 || low > 15) return false;
            local_key = high << 4 | low;
        }
        unsigned found = no_slot;
        for (unsigned i = 0; i < count; ++i) {
            const auto player = players + i * 0xf8;
            const auto flags = field<unsigned char>(player, 0xf5);
            const auto key = field<unsigned char>(player, 0xf4);
            // 11011c0 uses 10de530 -> ef3060 for ordinary seats and
            // 10de560 -> ef3150 -> f00c60 for a co-op spectator.
            const bool selected = spectator ? (flags & 0x16) == 6 && (key & 0x88) == 0x88 :
                                              (flags & 0x14) == 4 && key == local_key;
            if (!selected) continue;
            if (found != no_slot) return false;
            found = i;
        }
        slot = found;
        return found != no_slot;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

using Identity = unsigned(__thiscall*)(const void*);
static Identity identity_method(uintptr_t object) {
    const auto table = field<uintptr_t>(object, 0);
    const auto method = table ? field<uintptr_t>(table, 0) : 0;
    // Both supported images have the same executable .text range.
    if (method < base + 0x1000 || method - (base + 0x1000) >= 0x159fc3e) return nullptr;
    return reinterpret_cast<Identity>(method);
}

// Resolve independently of local camera/selection so incoming native orders
// and local entry can use the same rule. Never infer ownership from an army,
// the host bit, a connection ordinal, or a previous frame.
static bool holder(uintptr_t battle, uintptr_t native_unit, unsigned& slot) {
    slot = no_slot;
    __try {
        unsigned count{};
        const auto players = roster(battle, count);
        if (!players || !native_unit || field<uintptr_t>(native_unit, 0x14) != battle) return false;
        const auto identity = identity_method(native_unit + 0x10);
        if (!identity) return false;
        const auto wanted = identity(reinterpret_cast<const void*>(native_unit + 0x10));
        if (wanted == UINT_MAX) return false;
        unsigned found = no_slot;
        const auto held_id = reinterpret_cast<Identity>(base + 0xf332a0);
        for (unsigned i = 0; i < count; ++i) {
            const auto player = players + i * 0xf8;
            const auto flags = field<unsigned char>(player, 0xf5);
            if (!(flags & 4)) continue; // f14e30 skips empty records.
            const auto capacity = field<unsigned>(player, 0x98), size = field<unsigned>(player, 0x9c);
            const auto held = field<uintptr_t>(player, 0xa0);
            if (size > capacity || capacity > 4096 ||
                (size && (!held || size > (UINTPTR_MAX - held) / 0x68))) return false;
            for (unsigned n = 0; n < size; ++n) {
                const auto record = held + n * 0x68;
                // f332a0 resolves the land or ship identity. Empty entries
                // have neither pointer and the native lookup returns -1.
                const auto land = field<uintptr_t>(record, 0x60);
                const auto ship = field<uintptr_t>(record, 0x64);
                if (!land && !ship) continue;
                if (!identity_method(land ? land + 0x10 : ship + 0x1e0)) return false;
                if (held_id(reinterpret_cast<const void*>(record)) != wanted) continue;
                if (found != no_slot || (flags & 0x10)) return false;
                found = i;
                break;
            }
        }
        slot = found;
        return found != no_slot;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
} // namespace network_authority181
