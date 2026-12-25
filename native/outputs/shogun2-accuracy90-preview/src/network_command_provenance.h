#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

// A tagged view of the engine's own command bytes. Only a verified native
// append can mint a source. Native copies carry the token, not a new source.
namespace coop_route {
constexpr unsigned buffers_per_batch = 8;
constexpr unsigned batch_stride = 0x5004;
constexpr unsigned wire_capacity = 0x1800;

struct Battle {
    uintptr_t environment{}, session{}, common{};

    bool operator==(const Battle& right) const {
        return environment == right.environment && session == right.session && common == right.common;
    }
    explicit operator bool() const { return environment && session && common; }
};

struct Source {
    unsigned connection{}, ordinal{};
};

class Ledger {
    struct Record {
        uint64_t token{};
        unsigned connection{}, size{};
        std::array<unsigned char, wire_capacity> data{};
    };

    struct Batch {
        uintptr_t address{};
        unsigned count{};
        std::array<uint64_t, buffers_per_batch> tokens{};
    };

    static constexpr unsigned record_capacity = 32;
    static constexpr unsigned views_capacity = 8;
    Battle battle_{};
    uint64_t token_{};
    unsigned next_view_{};
    std::array<Record, record_capacity> records_{};
    std::array<Batch, views_capacity> batches_{};

    Batch* locate(uintptr_t address) {
        for(auto& batch : batches_) if(batch.address == address) return &batch;
        return nullptr;
    }

    Batch& begin(uintptr_t address) {
        if(auto* existing = locate(address)) {
            *existing = {address};
            return *existing;
        }
        auto& batch = batches_[next_view_++ % views_capacity];
        batch = {address};
        return batch;
    }

public:
    void reset(Battle battle) {
        if(battle_ == battle) return;
        battle_ = battle;
        batches_ = {};
        next_view_ = 0;
    }

    void erase(Battle battle, uintptr_t address) {
        if(!(battle_ == battle) || !address) return;
        if(auto* batch = locate(address)) *batch = {};
    }

    bool append(Battle battle, uintptr_t address, unsigned slot, unsigned connection,
                const void* bytes, unsigned size) {
        if(!battle || !address || slot >= buffers_per_batch) return false;
        reset(battle);
        auto* batch = slot ? locate(address) : &begin(address);
        if(!batch || batch->count != slot) return false;
        ++batch->count;
        if(!bytes || !size || size > wire_capacity) return false;
        if(++token_ == 0) ++token_;
        auto& record = records_[token_ % record_capacity];
        record.token = token_;
        record.connection = connection;
        record.size = size;
        std::memcpy(record.data.data(), bytes, size);
        batch->tokens[slot] = token_;
        return true;
    }

    bool copy(Battle battle, uintptr_t destination, uintptr_t source, unsigned count) {
        if(!(battle_ == battle) || !destination || !source || destination == source) return false;
        auto* prior = locate(source);
        if(!prior || prior->count != count || !count || count > buffers_per_batch) {
            erase(battle, destination);
            return false;
        }
        const auto snapshot = *prior;
        auto& copy = begin(destination);
        copy.count = count;
        copy.tokens = snapshot.tokens;
        return true;
    }

    bool take(Battle battle, uintptr_t batch, unsigned slot, const void* bytes, unsigned size, Source& source, bool consume=true) {
        if(!(battle_ == battle) || !batch || !bytes || slot >= buffers_per_batch) return false;
        const auto* view = locate(batch);
        if(!view || slot >= view->count) return false;
        const auto token = view->tokens[slot];
        if(!token) return false;
        auto& record = records_[token % record_capacity];
        if(record.token != token || record.size != size || std::memcmp(record.data.data(), bytes, size)) return false;
        source = {record.connection, slot};
        if(consume) record.token = 0;
        return true;
    }
};
} // namespace coop_route
