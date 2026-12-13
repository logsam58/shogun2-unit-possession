// Deterministic clock interleaving and cross-thread Commander acknowledgements.
#include <windows.h>
#include <cassert>
#include <cstdio>
#include "../../native/deck/commander76.h"
static ULONGLONG first_tick, second_tick;
static unsigned clock_reads;
static ULONGLONG WINAPI fixture_tick() { return clock_reads++ ? second_tick : first_tick; }
#define GetTickCount64 fixture_tick
#include "../../native/deck/commander_display76.h"
#undef GetTickCount64

int main() {
    using namespace commander76;
    DisplayWriter writer;
    assert(writer.open());
    auto reads_frame = [&](uint64_t published, uint64_t opened, uint64_t copied) {
        clock_reads = 0;
        first_tick = second_tick = published;
        writer.publish(1, Available, -1);
        clock_reads = 0;
        first_tick = opened;
        second_tick = copied;
        Display result{};
        return read_display(GetCurrentProcessId(), result);
    };
    assert(reads_frame(1001, 1000, 1001));
    assert(reads_frame(1001, 1300, 1301));
    assert(!reads_frame(1001, 1301, 1302));
    assert(!reads_frame(1002, 1000, 1001));

    Exchange exchange;
    Battle battle{1, 2, 3, 4, 5};
    exchange.enter(battle);
    Member member{4, 5};
    GroupReturn group{member, 6, 0, 7, 1};
    exchange.queue_ungroup(battle, group);
    const auto first = exchange.pending_ungroup(battle);
    assert(first.count == 1 && exchange.needs_ungroup_wake(1000));
    assert(!exchange.needs_ungroup_wake(1149) && exchange.needs_ungroup_wake(1150));
    exchange.queue_ungroup(battle, group);
    exchange.finish_ungroup(first.items[0].ticket);
    assert(exchange.pending_ungroup(battle).count == 1);
    exchange.cancel_ungroup(member);
    assert(!exchange.pending_ungroup(battle).count);
    exchange.queue_ungroup(battle, group);
    exchange.leave_possession();
    assert(exchange.pending_ungroup(battle).count == 1);
    exchange.enter(Battle{10, 20, 30, 40, 50});
    assert(!exchange.pending_ungroup(battle).count && !exchange.needs_ungroup_wake(2000));
    std::puts("PASS wheel tick crossing, age limit, future state, group retry, replaced ticket, AI reassignment and battle lifetime");
}
