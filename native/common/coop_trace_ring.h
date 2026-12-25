#pragma once
#include <windows.h>
#include <cstdint>
#include <cstddef>
#include <cwchar>
#include <climits>
#include <cstring>

namespace coop_trace {
constexpr DWORD Magic = 0x31435453;
constexpr unsigned Capacity = 512;
enum Kind : unsigned { Batch = 1, Input = 2, Shot = 3, Witness = 4, Prompt = 5, Position = 6, Gameplay = 7, MovementOrder = 8, Agreement = 9, Participant = 10 };

struct Event {
    LONG sequence{};
    unsigned tick{}, kind{}, network{};
    unsigned value[12]{};
};

struct Channel {
    DWORD magic{};
    unsigned version{}, bytes{}, pid{}, event_bytes{}, capacity{};
    volatile LONG published{}, dropped{}, heartbeat{};
    unsigned reserved[7]{};
    Event events[Capacity]{};
};
static_assert(sizeof(Event) == 64 && offsetof(Channel, events) == 64, "Co-op trace ABI changed");

class Writer {
    SRWLOCK lock_ = SRWLOCK_INIT;
    Channel* channel_{};
    HANDLE handle_{};

public:
    void open(const wchar_t* component) {
        wchar_t name[96];
        swprintf_s(name, L"Local\\Shogun2CoopTrace1-%lu-%ls", GetCurrentProcessId(), component);
        handle_ = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Channel), name);
        if(!handle_) return;
        if(GetLastError() != ERROR_ALREADY_EXISTS)
            channel_ = static_cast<Channel*>(MapViewOfFile(handle_, FILE_MAP_WRITE, 0, 0, sizeof(Channel)));
        if(!channel_) {
            CloseHandle(handle_);
            handle_ = nullptr;
            return;
        }
        channel_->version = 1;
        channel_->bytes = sizeof(Channel);
        channel_->pid = GetCurrentProcessId();
        channel_->event_bytes = sizeof(Event);
        channel_->capacity = Capacity;
        MemoryBarrier();
        channel_->magic = Magic;
        // The game owns the mapping for the rest of its lifetime.
    }

    Channel* view() const { return channel_; }

    bool on() const {
        if(!channel_) return false;
        const auto stamp = static_cast<DWORD>(channel_->heartbeat);
        return stamp && GetTickCount() - stamp <= 2500;
    }

    void write(const Event& value) {
        if(!on()) return;
        if(!TryAcquireSRWLockExclusive(&lock_)) {
            InterlockedIncrement(&channel_->dropped);
            return;
        }
        const auto prior = channel_->published;
        if(prior < LONG_MAX) {
            const LONG next = prior + 1;
            auto& slot = channel_->events[unsigned(prior) % Capacity];
            InterlockedExchange(&slot.sequence, 0);
            slot.tick = value.tick;
            slot.kind = value.kind;
            slot.network = value.network;
            std::memcpy(slot.value, value.value, sizeof(slot.value));
            MemoryBarrier();
            InterlockedExchange(&slot.sequence, next);
            InterlockedExchange(&channel_->published, next);
        }
        ReleaseSRWLockExclusive(&lock_);
    }
};
}
