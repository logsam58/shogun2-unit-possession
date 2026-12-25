#pragma once
#include "phase_queue191.h"

// Paired command order for mutable plans. Hold the first opportunity intact,
// recheck all permissions at the second boundary, then deliver the combined
// list once. No partial grant on a group. No synthesized simulation steps.
namespace phase191 {
struct Contribution {
    U32 phase{},seat{};
    Item item;
};
using Ordered=std::vector<Contribution>;
class FullStep {
    Ordered pending_;
    U32 phase_{};
    bool failed_{};
public:
    const Ordered& pending() const { return pending_; }
    template<class Authorize,class Advance>
    bool apply(const Pair& batch,Authorize authorize,Advance advance) {
        if (failed_) return false;
        failed_=true;
        if (batch.phase()!=phase_+1 || batch.by_seat[1].phase!=batch.phase()) return false;
        for (U32 seat=0;seat<2;++seat) {
            const auto& source=batch.by_seat[seat];
            if (source.seat!=seat || source.orders.size()>max_items) return false;
            for (const Item& item:source.orders) pending_.push_back({source.phase,seat,item});
        }
        const auto& all=static_cast<const Ordered&>(pending_);
        if (!authorize(all)) return false;
        if (batch.full()) {
            if (!advance(all)) return false;
            pending_.clear();
        }
        ++phase_;
        failed_=false;
        return true;
    }
    void append_state(Bytes& out) const {
        put(out,phase_); put(out,U32(pending_.size()));
        for (const auto& order:pending_) {
            put(out,order.phase); put(out,order.seat); put(out,order.item.serial);
            put(out,U32(order.item.records.size()));
            out.insert(out.end(),order.item.records.begin(),order.item.records.end());
        }
    }
};
}
