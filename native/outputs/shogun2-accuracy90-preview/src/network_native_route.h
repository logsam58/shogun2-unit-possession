#pragma once
#include "network_command_provenance.h"
#include "phase_trace191.h"

// Testing only. Keep native command provenance before authorizing any combat
// effect. These hooks never rewrite a stock command or a native checksum.
namespace coop_native_route {
using Unpack = void(__stdcall*)(void*, void*);
using Copy = void*(__thiscall*)(void*, const void*);
using Reset = void(__thiscall*)(void*);
using SlotFromConnection = unsigned(__thiscall*)(const void*, const unsigned*);

constexpr unsigned engine_image_size = 0x1d88000;
constexpr unsigned unpack_rva = 0xeeb360;
constexpr unsigned clone_rva = 0x1d16b0;
constexpr unsigned copy_rva = 0x245df0;
constexpr unsigned reset_rva = 0x1ea5e0;
constexpr unsigned session_offset = 0x28248;
constexpr unsigned provider_batch_offset = 0x2bec0;
constexpr unsigned roster_offset = 0x58ef4;
constexpr unsigned batch_count_offset = coop_route::batch_stride * coop_route::buffers_per_batch;

struct ReadStamp {
    coop_route::Battle battle{};
    uintptr_t batch{}, reader{};
    unsigned ordinal{}, connection{}, position{};
    bool valid{};
};

struct Sample {
    LONG sequence{};
    unsigned version{1};
    unsigned bytes{sizeof(Sample)};
    unsigned pid{}, tick{}, ordinal{}, slot{}, length{}, digest{};
    unsigned observed{}, unresolved{};
    unsigned actor{}, held_at_copy{};
};

static coop_route::Ledger ledger;
static SRWLOCK route_lock = SRWLOCK_INIT;
static Unpack original_unpack;
static Copy original_clone, original_copy;
static Reset original_reset;
static HANDLE mapping{};
static Sample* sample{};
static volatile LONG route_active{};

static coop_route::Battle current_battle() {
    const auto root = field<uintptr_t>(base, 0x1bc8180);
    if(!root) return {};
    const auto battle = field<uintptr_t>(root, 0x110);
    if(!battle) return {};
    const auto session = field<uintptr_t>(battle, session_offset);
    const auto common = field<uintptr_t>(battle, 8);
    return session && common ? coop_route::Battle{battle, session, common} : coop_route::Battle{};
}

static ReadStamp prepare_unpack(uintptr_t caller, void* cursor, void* destination) {
    ReadStamp pending{};
    if(!route_active || (caller != base + 0xf10a8a && caller != base + 0xf10ac3)) return pending;
    __try {
        pending.battle = current_battle();
        pending.batch = reinterpret_cast<uintptr_t>(destination) + 4;
        pending.reader = reinterpret_cast<uintptr_t>(cursor);
        if(!pending.battle || !cursor || reinterpret_cast<uintptr_t>(destination) !=
           pending.battle.session + provider_batch_offset) return pending;
        pending.ordinal = field<unsigned>(pending.batch, batch_count_offset);
        if(pending.ordinal >= coop_route::buffers_per_batch || field<unsigned char>(pending.reader, 8)) return pending;
        const auto wire = field<uintptr_t>(pending.reader, 0);
        pending.position = field<unsigned>(pending.reader, 4);
        if(!wire || pending.position < 8 || pending.position > coop_route::wire_capacity * 8) return pending;
        pending.connection = field<unsigned>(wire - 4, 0);
        pending.valid = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { pending.valid = false; }
    return pending;
}

static void complete_unpack(const ReadStamp& pending) {
    if(!pending.valid) return;
    unsigned observed191{};
    AcquireSRWLockExclusive(&route_lock);
    __try {
        const auto entry = pending.batch + pending.ordinal * coop_route::batch_stride;
        if(!(current_battle() == pending.battle) ||
           field<unsigned>(pending.batch, batch_count_offset) != pending.ordinal + 1 ||
           field<unsigned char>(pending.reader, 8)) __leave;
        const auto end = field<unsigned>(pending.reader, 4);
        const auto size = field<unsigned>(entry, coop_route::batch_stride - 4);
        if(end > coop_route::wire_capacity * 8 || end < pending.position ||
           end - pending.position != (size + 2) * 8 ||
           size > coop_route::wire_capacity - 3) __leave;
        ledger.append(pending.battle, pending.batch, pending.ordinal, pending.connection,
                      reinterpret_cast<const void*>(entry), size);
        observed191=size;
    } __finally { ReleaseSRWLockExclusive(&route_lock); }
    if(observed191 && phase191::diagnostic::recorder.on()){
        const auto entry=pending.batch+pending.ordinal*coop_route::batch_stride;
        phase191::diagnostic::recorder.packet(phase191::diagnostic::Unpacked,
            {pending.ordinal,observed191},reinterpret_cast<const unsigned char*>(entry),observed191);
    }
}

static void __stdcall unpack(void* cursor, void* destination) {
    const auto pending = prepare_unpack(reinterpret_cast<uintptr_t>(_ReturnAddress()), cursor, destination);
    original_unpack(cursor, destination);
    __try { complete_unpack(pending); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void __fastcall reset(void* provider, void*) {
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    original_reset(provider);
    if(!route_active || (caller != base + 0xf105e5 && caller != base + 0xf10ee4)) return;
    AcquireSRWLockExclusive(&route_lock);
    __try {
        const auto battle = current_battle();
        const auto batch = reinterpret_cast<uintptr_t>(provider);
        if(battle && batch == battle.session + provider_batch_offset)
            ledger.erase(battle, batch + 4);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    ReleaseSRWLockExclusive(&route_lock);
}

static void* __fastcall clone(void* destination, void*, const void* source) {
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    auto* result = original_clone(destination, source);
    if(!route_active || (caller != base + 0x321433 && caller != base + 0x3214a0 &&
                   caller != base + 0x3214db)) return result;
    AcquireSRWLockExclusive(&route_lock);
    __try {
        const auto battle = current_battle();
        const auto target = reinterpret_cast<uintptr_t>(destination);
        const auto previous = reinterpret_cast<uintptr_t>(source);
        if(battle && target == battle.environment + 0x18 && result == destination)
            ledger.copy(battle, target, previous, field<unsigned>(target, batch_count_offset));
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    ReleaseSRWLockExclusive(&route_lock);
    return result;
}

// Same identity lookup as native 2850a0, with bounded table traversal.
static uintptr_t actor_from_id(uintptr_t common, unsigned id) {
    const auto registry = field<uintptr_t>(common, 0xe0);
    if(!registry) return 0;
    const auto entries = field<uintptr_t>(registry, 0x48);
    const auto count = field<unsigned>(registry, 0x4c);
    const auto empty = field<unsigned>(registry, 0x50);
    if(!entries || !count || count > 1000000 || id == empty) return 0;
    unsigned index = id % count;
    for(unsigned checked = 0; checked < count; ++checked) {
        const auto entry = entries + index * 8;
        const auto key = field<unsigned>(entry, 0);
        if(key == id) return field<uintptr_t>(entry, 4);
        if(key == empty) return 0;
        if(++index == count) index = 0;
    }
    return 0;
}

static bool holds_actor(coop_route::Battle battle, unsigned slot, unsigned actor_id) {
    const auto roster = battle.session + roster_offset;
    const auto count = field<unsigned>(roster, 0x7c0);
    if(!count || count > coop_route::buffers_per_batch || slot >= count) return false;
    const auto actor = actor_from_id(battle.common, actor_id);
    if(!actor || !actor152::human(base, field<uintptr_t>(actor, 0)) ||
       field<unsigned>(actor, 0x1c8) != actor_id ||
       field<uintptr_t>(actor, 0x28) != battle.environment || field<unsigned char>(actor, 0xf0) != 1) return false;
    const auto formation = field<uintptr_t>(actor, 0x214);
    if(!formation || field<uintptr_t>(formation, 0x14) != battle.environment) return false;
    const auto unit_identity = formation + 0x10;
    using HeldId = unsigned(__thiscall*)(const void*);
    const auto table = field<uintptr_t>(unit_identity, 0);
    if(!table) return false;
    const auto id_method = field<uintptr_t>(table, 0);
    if(id_method < base || id_method - base >= engine_image_size) return false;
    const auto unit_id = reinterpret_cast<HeldId>(id_method)(reinterpret_cast<const void*>(unit_identity));
    if(unit_id == UINT_MAX) return false;

    using PlayerAt = uintptr_t(__thiscall*)(const void*, unsigned);
    const auto player_at = reinterpret_cast<PlayerAt>(base + 0xf14e30);
    unsigned holder = UINT_MAX;
    for(unsigned candidate = 0; candidate < count; ++candidate) {
        const auto player = player_at(reinterpret_cast<const void*>(roster), candidate);
        if(!player) continue;
        const auto capacity = field<unsigned>(player, 0x98);
        const auto size = field<unsigned>(player, 0x9c);
        const auto held = field<uintptr_t>(player, 0xa0);
        if(size > capacity || capacity > 4096 || (size && !held)) return false;
        for(unsigned i = 0; i < size; ++i) {
            const auto record = held + i * 0x68;
            const auto id = reinterpret_cast<HeldId>(base + 0xf332a0)(reinterpret_cast<const void*>(record));
            if(id != unit_id) continue;
            if(holder != UINT_MAX) return false;
            holder = candidate;
            break;
        }
    }
    return holder == slot;
}

// Read the original batch at the command tick. The diagnostics consumer can
// still take the token once. A copied batch cannot replay a decision because
// the per-sender serial has already advanced in the simulation.
static unsigned slot_at_tick(coop_route::Battle battle, uintptr_t batch, unsigned ordinal,
                             const unsigned char* data, unsigned size) {
    const auto local = battle.environment + 0x18;
    const auto provider = battle.session + provider_batch_offset + 4;
    if(!route_active || !battle || (batch!=local && batch!=provider) ||
       ordinal>=coop_route::buffers_per_batch ||
       uintptr_t(data)!=batch+ordinal*coop_route::batch_stride)return UINT_MAX;
    coop_route::Source source{};
    bool observed=false;
    AcquireSRWLockExclusive(&route_lock);
    __try {observed=ledger.take(battle,batch,ordinal,data,size,source,false);}
    __finally {ReleaseSRWLockExclusive(&route_lock);}
    if(!observed)return UINT_MAX;
    const auto roster = battle.session+roster_offset;
    const unsigned count=field<unsigned>(roster,0x7c0);
    if(!count || count>coop_route::buffers_per_batch)return UINT_MAX;
    const unsigned slot=reinterpret_cast<SlotFromConnection>(base+0xeec830)(
        reinterpret_cast<const void*>(roster), &source.connection);
    if(slot>=count)return UINT_MAX;
    // The native resolver picks the first match. Multiple active matches
    // cannot establish ownership for a possession command.
    for(unsigned i=0;i<count;++i) {
        const auto p=roster+i*0xf8;
        if(i!=slot && (field<unsigned char>(p,0xf5)&6)==6 &&
           field<unsigned>(p,8)==source.connection)return UINT_MAX;
    }
    return slot;
}

static unsigned native_actor_order(const unsigned char* data, unsigned count) {
    const unsigned move = field<unsigned>(base, 0x192d448);
    const unsigned halt = field<unsigned>(base, 0x193159c);
    for(unsigned position = 0; count - position >= 7;) {
        const auto* frame = data + position;
        const unsigned size = unsigned(frame[0]) | unsigned(frame[1]) << 8;
        if(size < 7 || size > count - position) return 0;
        const unsigned key = unsigned(frame[2]) << 24 | unsigned(frame[3]) << 16 |
                             unsigned(frame[4]) << 8 | unsigned(frame[5]);
        if(((move && key == move) || (halt && key == halt)) && size >= 12 && frame[7] == 0x22) {
            unsigned actor{};
            std::memcpy(&actor, frame + 8, sizeof actor);
            return actor;
        }
        position += size;
    }
    return 0;
}

static unsigned fingerprint(const unsigned char* data, unsigned count) {
    unsigned value = 2166136261u;
    for(unsigned i = 0; i < count; ++i) value = (value ^ data[i]) * 16777619u;
    return value;
}

static void sample_dispatch(const void* queue, const void* source) {
    if(!sample) return;
    AcquireSRWLockExclusive(&route_lock);
    __try {
        const auto battle = current_battle();
        if(!battle || !queue || !source) __leave;
        const auto data = reinterpret_cast<uintptr_t>(queue) + 4;
        const auto address = reinterpret_cast<uintptr_t>(source);
        const auto local_batch = battle.environment + 0x18;
        const auto provider_batch = battle.session + provider_batch_offset + 4;
        const auto batch = address >= local_batch && address - local_batch < batch_count_offset ? local_batch :
                           address >= provider_batch && address - provider_batch < batch_count_offset ? provider_batch : 0;
        if(!batch || (address - batch) % coop_route::batch_stride) __leave;
        const auto size = field<unsigned>(data, coop_route::batch_stride - 4);
        if(!size || size > coop_route::wire_capacity) __leave;
        const auto ordinal = unsigned((address - batch) / coop_route::batch_stride);
        coop_route::Source observed{};
        const auto roster = battle.session + roster_offset;
        const unsigned count = field<unsigned>(roster, 0x7c0);
        unsigned slot = UINT_MAX;
        if(count && count <= coop_route::buffers_per_batch &&
           ledger.take(battle, batch, ordinal, reinterpret_cast<const void*>(data), size, observed))
            slot = reinterpret_cast<SlotFromConnection>(base + 0xeec830)(
                reinterpret_cast<const void*>(roster), &observed.connection);
        const auto actor = native_actor_order(reinterpret_cast<const unsigned char*>(data), size);
        const bool holds = actor && slot < count && holds_actor(battle, slot, actor);
        const auto tick = field<unsigned>(battle.environment, 0x282bc);
        const auto digest = fingerprint(reinterpret_cast<const unsigned char*>(data), size);
        InterlockedIncrement(&sample->sequence);
        MemoryBarrier();
        sample->tick = tick;
        sample->ordinal = ordinal;
        sample->slot = slot < count ? slot : UINT_MAX;
        sample->length = size;
        sample->digest = digest;
        sample->actor = actor;
        sample->held_at_copy = holds ? 1u : 0u;
        ++sample->observed;
        if(slot >= count) ++sample->unresolved;
        MemoryBarrier();
        InterlockedIncrement(&sample->sequence);
        coop_trace::Event event{};
        event.tick = tick; event.kind = coop_trace::Batch; event.network = 1;
        event.value[0] = ordinal; event.value[1] = sample->slot; event.value[2] = size;
        event.value[3] = digest; event.value[4] = actor; event.value[5] = holds;
        coop_adapter_trace.write(event);
    } __finally { ReleaseSRWLockExclusive(&route_lock); }
}

static void* __fastcall copy(void* destination, void*, const void* source) {
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    auto* result = original_copy(destination, source);
    if(route_active && caller == base + 0x30357a && coop_adapter_trace.on()) {
        __try { sample_dispatch(destination, source); }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return result;
}

struct Hook {
    unsigned rva{};
    const unsigned char* prefix{};
    size_t length{};
    void* replacement{};
    void** original{};
};

static Hook route_hooks(unsigned index) {
    static constexpr unsigned char unpack_entry[]{0xb8,0x0c,0x50,0,0,0xe8,0x46,0x0e,0x61,0};
    static constexpr unsigned char clone_entry[]{0x53,0x55,0x8b,0xe9,0xe8,0xe7,0x8e,0x01,0};
    static constexpr unsigned char copy_entry[]{0x56,0xff,0x74,0x24,0x08,0x8b,0xf1,0x8d,0x4e,0x04};
    static constexpr unsigned char reset_entry[]{0x56,0x8b,0xf1,0x8b,0x86,0x28,0x80,0x02,0};
    const Hook hooks[]{
        {unpack_rva, unpack_entry, sizeof(unpack_entry), reinterpret_cast<void*>(&unpack), reinterpret_cast<void**>(&original_unpack)},
        {clone_rva, clone_entry, sizeof(clone_entry), reinterpret_cast<void*>(&clone), reinterpret_cast<void**>(&original_clone)},
        {copy_rva, copy_entry, sizeof(copy_entry), reinterpret_cast<void*>(&copy), reinterpret_cast<void**>(&original_copy)},
        {reset_rva, reset_entry, sizeof(reset_entry), reinterpret_cast<void*>(&reset), reinterpret_cast<void**>(&original_reset)}
    };
    return hooks[index];
}
constexpr unsigned hook_count = 4;

static void install() {
    for(unsigned i = 0; i < hook_count; ++i) {
        const auto hook = route_hooks(i);
        if(std::memcmp(reinterpret_cast<const void*>(base + hook.rva), hook.prefix, hook.length)) return;
    }
    wchar_t name[80];
    swprintf_s(name, L"Local\\Shogun2CoopCommandRoute1-%lu", GetCurrentProcessId());
    mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Sample), name);
    if(!mapping) return;
    if(GetLastError() != ERROR_ALREADY_EXISTS)
        sample = static_cast<Sample*>(MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, sizeof(Sample)));
    if(!sample) {
        CloseHandle(mapping);
        mapping = nullptr;
        return;
    }
    *sample = {};
    sample->pid = GetCurrentProcessId();
    sample->slot = UINT_MAX;

    unsigned installed = 0;
    for(; installed < hook_count; ++installed) {
        const auto hook = route_hooks(installed);
        if(MH_CreateHook(reinterpret_cast<void*>(base + hook.rva), hook.replacement, hook.original) != MH_OK) break;
    }
    if(installed == hook_count) {
        InterlockedExchange(&route_active, 1);
        return;
    }
    while(installed) MH_RemoveHook(reinterpret_cast<void*>(base + route_hooks(--installed).rva));
    UnmapViewOfFile(sample);
    CloseHandle(mapping);
    sample = nullptr;
    mapping = nullptr;
}

static bool stop() {
    if(!InterlockedExchange(&route_active, 0)) return true;
    bool ok = true;
    for(unsigned i = 0; i < hook_count; ++i) {
        const auto result = MH_DisableHook(reinterpret_cast<void*>(base + route_hooks(i).rva));
        if(result != MH_OK && result != MH_ERROR_DISABLED) ok = false;
    }
    // Readers and original trampolines share the adapter's process lifetime.
    return ok;
}
} // namespace coop_native_route
