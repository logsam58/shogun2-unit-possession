// Deterministic clock interleaving and cross-thread Commander acknowledgements.
#include <windows.h>
#include <array>
#include <vector>
#include <cassert>
#include "../../native/deck/controls181.h"
#include <cstdio>
#include "../../native/deck/commander76.h"
static ULONGLONG first_tick, second_tick;
static unsigned clock_reads;
static ULONGLONG WINAPI fixture_tick() { return clock_reads++ ? second_tick : first_tick; }
#define GetTickCount64 fixture_tick
#include "../../native/deck/commander_display76.h"
#undef GetTickCount64


// Exercise the real Controller and the Deck generation gate without using a
// game process. No transfer is requested, so no native engine call is needed.
static void reinforcing_army176() {
    using namespace commander76;
    static_assert(sizeof(uintptr_t)==4);
    auto address=[](auto& data){return reinterpret_cast<uintptr_t>(data.data());};
    std::vector<unsigned char> world(0x1bc8184), root(0x600), env(0x28300), common(0xc0);
    std::vector<unsigned char> phase(0xa0), side(0x30), enemy(0x30), ai(0x700);
    std::vector<unsigned char> ally(0x300), player(0x300), own(0x1000);
    std::array<uintptr_t,2> sides{address(enemy),address(side)}, armies{address(ally),address(player)};
    std::array<uintptr_t,1> units{address(own)};
    const auto image=address(world), actor=address(ai);
    field<uintptr_t>(image,0x1bc8180)=address(root);
    field<uintptr_t>(address(root),0)=image+0x170d284;
    field<uintptr_t>(address(root),0x110)=address(env);
    field<uintptr_t>(address(env),8)=address(common);
    field<uintptr_t>(address(common),0xb4)=address(phase);
    field<unsigned>(address(phase),0x14)=5;
    field<unsigned>(address(phase),0x88)=2;
    field<uintptr_t>(address(phase),0x8c)=address(sides);
    field<uintptr_t>(actor,0)=address(env);
    field<uintptr_t>(actor,0x24)=address(side);
    field<uintptr_t>(actor,0x28)=field<uintptr_t>(actor,0x34)=actor;
    field<uintptr_t>(address(side),0xc)=actor;
    field<uintptr_t>(address(side),0x24)=address(armies);
    auto& count=field<unsigned>(address(side),0x20);
    field<unsigned char>(address(player),0x270)=1;
    field<unsigned>(address(own),4)=71;
    field<uintptr_t>(address(own),0x14)=address(env);
    field<uintptr_t>(address(own),0x2a4)=address(player);
    Controller local;
    local.configure(image,0);
    Battle rts{address(env),address(common),address(phase)};
    exchange.watch_rts(rts);
    auto step=[&]{
        if(local.prepare(actor,exchange.wanted(),nullptr))local.finish();
        return exchange.state();
    };
    count=1;
    assert(!step().available);
    count=2;
    assert(step().available && !exchange.state().targets);
    field<unsigned>(address(player),0x114)=1;
    field<uintptr_t>(address(player),0x118)=address(units);
    exchange.request(army_sector,exchange.state().generation);
    assert(exchange.pending(exchange.wanted()));
    field<unsigned>(address(own),0xea8)=2;
    assert(step().available && field<unsigned>(address(own),0xea8)==2);
    assert(!exchange.pending(exchange.wanted())); // arrivals invalidate unprocessed All
    field<unsigned>(address(own),0xea8)=0;
    const auto status=step();
    assert(status.available && !status.possessed && status.generation);
    deck181::Controls controls;
    deck174::Frame frame{};
    frame.source=deck174::Source::Simulation;
    frame.connected=frame.focused=frame.native_bindings=true;
    frame.active_buttons=deck174::all_buttons;
    frame.epoch=1;
    auto sample=[&](uint64_t buttons){
        frame.buttons=buttons;
        frame.sample_us=1000000+8000*++frame.sequence;
        return controls.sample(frame,deck174::Context::RTS,frame.sample_us,status.generation,status.targets);
    };
    sample(0);
    sample(deck174::bit(deck174::Button::L3));
    const auto wheel=sample(0);
    assert(wheel.commander_rts_generation==status.generation && wheel.held(deck183::WheelHeld) &&
           wheel.held(deck183::CommanderPage));
    std::swap(armies[0],armies[1]);
    assert(step().available);
    exchange.enter({rts.environment,rts.common,rts.simulation,address(own),71});
    assert((step().targets&unit_bit)!=0);
    // On possession exit authority can already be back with the player
    // while the native operation and tactical subgroup are still attached.
    exchange.leave_possession();
    field<uintptr_t>(address(own),0xbec)=address(common);
    field<uintptr_t>(address(own),0xbf0)=address(common);
    assert(step().available && !exchange.state().possessed);
    exchange.request(army_sector,exchange.state().generation);
    assert(step().available && !exchange.state().army);
    assert(!exchange.pending(exchange.wanted()));
    assert(field<uintptr_t>(address(own),0xbec)==address(common));
    assert(field<uintptr_t>(address(own),0xbf0)==address(common));
    field<uintptr_t>(address(own),0xbec)=field<uintptr_t>(address(own),0xbf0)=0;
    assert(step().available && !exchange.state().army);
    field<unsigned char>(address(ally),0x270)=1;
    assert(!step().available);
    field<unsigned char>(address(ally),0x270)=0;
    assert(step().available);
    std::array<uintptr_t,4> script{};
    field<uintptr_t>(actor,0x65c)=address(script);
    assert(!step().available);
    field<uintptr_t>(actor,0x65c)=0;
    assert(step().available);
    std::puts("PASS 178: Commander remains usable during a handback and recovers after restricted ownership");
    exchange.leave();
    step();
    field<unsigned char>(address(ally),0x270)=1;
    exchange.watch_rts(rts);
    assert(!step().available);
    exchange.leave();
    std::puts("PASS 176: ally first, delayed player arrival, authority, L3 Commander, reorder and possession");
}

int main() {
    reinforcing_army176();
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
