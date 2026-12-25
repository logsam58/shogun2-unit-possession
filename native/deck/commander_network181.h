#pragma once
// Included inside commander76. The window thread resolves cards into a set of
// serials. Only an authenticated simulation packet can change a delegation.
// Each alliance has ONE native planner, even with several human armies.
// Scoping the existing hooks to that planner keeps the solo controller separate.
inline __declspec(thread) Controller* borrowed181;
inline Controller& active_controller181() { return borrowed181 ? *borrowed181 : controller; }
inline volatile LONG outstanding181, retry181;

inline bool ready181(uintptr_t battle) {
    __try {
        if (!installed || !engine || !battle_tick181 || !online181 || !holder181 ||
            !local_slot181 || !send181) return false;
        if (!battle) {
            const auto root = field<uintptr_t>(engine, 0x1bc8180);
            battle = root ? field<uintptr_t>(root, 0x110) : 0;
        }
        return battle && field<uintptr_t>(battle, 0x28248) &&
            !field<unsigned char>(battle, 0x28254) && online181(battle);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

struct Network181 {
    enum Action : unsigned { Recall = 1, Toggle = 2, ToggleUnit = 3 };
    struct Claim { uintptr_t army{}; unsigned slot{}; };
    struct Planner {
        Controller control;
        uintptr_t side{};
        Claim claims[128]{};
    };
    struct Held {
        Roster rows;
        uintptr_t side{}, ai{};
        int find(unsigned id) const {
            for (unsigned i = 0; i < rows.count; ++i) if (rows.ids[i] == id) return int(i);
            return -1;
        }
        uint64_t stamp() const {
            uint64_t value = 14695981039346656037ull;
            for (unsigned i = 0; i < rows.count; ++i)
                value = ((value ^ rows.ids[i]) * 1099511628211ull ^ rows.members[i]) * 1099511628211ull;
            return value ? value : 1;
        }
    };
    struct Frame { unsigned words[129]{}, count{}; };
    struct Pending {
        Battle battle{};
        uintptr_t session{};
        unsigned slot{}, first{}, count{};
        Frame frames[3]{}; // manual before confirmation, confirmation, manual after
    };

    // Simulation-only state. Never select a planner by local camera or host.
    Battle world{};
    uintptr_t session{};
    Planner planners[16]{};

    // Window-only state. A full outgoing queue leaves the same packet pending.
    Pending out{};
    bool sending{};

    static Battle read(uintptr_t env) {
        if (!env || !field<uintptr_t>(env, 0x28248)) return {};
        Battle b{env, field<uintptr_t>(env, 8)};
        if (!b.common) return {};
        b.simulation = field<uintptr_t>(b.common, 0xb4);
        if (!b.simulation || !Controller::live_world(engine, b)) return {};
        return b;
    }
    static bool enabled(const Battle& b) {
        const auto phase = field<unsigned>(b.simulation, 0x14);
        return phase >= 5 && phase <= 8 && ready181(b.environment);
    }
    static bool planner_for(const Battle& b, uintptr_t side, uintptr_t ai) {
        return side && ai && field<uintptr_t>(side, 0xc) == ai &&
            field<uintptr_t>(ai, 0) == b.environment && field<uintptr_t>(ai, 0x24) == side &&
            field<uintptr_t>(ai, 0x28) && field<uintptr_t>(ai, 0x34);
    }
    static bool held(const Battle& b, unsigned slot, Held& result) {
        if (slot >= 8) return false;
        const auto n = field<unsigned>(b.simulation, 0x88);
        const auto sides = field<uintptr_t>(b.simulation, 0x8c);
        if (!n || n > 16 || !sides) return false;
        auto& roster = result.rows;
        for (unsigned i = 0; i < n; ++i) {
            const auto side = field<uintptr_t>(sides, 4*i);
            if (!side) return false;
            const auto count = field<unsigned>(side, 0x20);
            const auto armies = field<uintptr_t>(side, 0x24);
            if (count > 16 || (count && !armies)) return false;
            for (unsigned j = 0; j < count; ++j) {
                const auto army = field<uintptr_t>(armies, 4*j);
                if (!army) return false;
                // 546630 restores flags only for a human parent. Never switch
                // army ownership to manufacture an AI or release a gift.
                if (field<unsigned char>(army, 0x270) != 1 || field<unsigned>(army, 0x12c)) continue;
                const auto size = field<unsigned>(army, 0x114);
                const auto units = field<uintptr_t>(army, 0x118);
                if (size > 128 || (size && !units)) return false;
                for (unsigned k = 0; k < size; ++k) {
                    const auto unit = field<uintptr_t>(units, 4*k);
                    if (!unit || field<uintptr_t>(unit, 0x2a4) != army ||
                        field<uintptr_t>(unit, 0x14) != b.environment) return false;
                    unsigned owner{};
                    if (!holder181(b.environment, unit, owner) || owner != slot) continue;
                    const auto id = field<unsigned>(unit, 4);
                    if (!id || roster.count == 128 || (result.side && result.side != side)) return false;
                    result.side = side;
                    unsigned pos = roster.count;
                    while (pos && roster.ids[pos-1] > id) {
                        roster.ids[pos] = roster.ids[pos-1];
                        roster.members[pos] = roster.members[pos-1];
                        --pos;
                    }
                    if (pos && roster.ids[pos-1] == id) return false;
                    roster.members[pos] = unit;
                    roster.ids[pos] = id;
                    ++roster.count;
                }
            }
        }
        if (!result.side) return false;
        result.ai = field<uintptr_t>(result.side, 0xc);
        return planner_for(b, result.side, result.ai) &&
            field<uintptr_t>(result.ai, 0x65c) == field<uintptr_t>(result.ai, 0x660);
    }
    static bool local(const Battle& b, unsigned& slot, Held& own) {
        return enabled(b) && local_slot181(b.environment, slot) && held(b, slot, own);
    }

    // Only touch a recorded member after finding the original human army and
    // exact live pointer/serial in this battle. Never dereference a retired row.
    static bool member(const Battle& b, uintptr_t army, Member m) {
        if (field<unsigned char>(army, 0x270) != 1) return false;
        const auto count = field<unsigned>(army, 0x114);
        const auto rows = field<uintptr_t>(army, 0x118);
        if (count > 128 || !rows) return false;
        for (unsigned i = 0; i < count; ++i)
            if (field<uintptr_t>(rows, i*4) == m.unit)
                return field<unsigned>(m.unit, 4) == m.id &&
                    field<uintptr_t>(m.unit, 0x2a4) == army &&
                    field<uintptr_t>(m.unit, 0x14) == b.environment;
        return false;
    }
    static void drop(Planner& p, unsigned i, bool release) {
        auto& c = p.control;
        const auto before = c.delegates_.count;
        if (release) c.remove(i);
        else c.forget(i);
        if (c.delegates_.count < before)
            for (unsigned j = i; j < c.delegates_.count; ++j) p.claims[j] = p.claims[j+1];
    }
    static void reconcile(Planner& p, uintptr_t side, bool negotiated, bool planner_live = true) {
        auto& c = p.control;
        const auto arms = field<uintptr_t>(side, 0x24);
        const auto size = field<unsigned>(side, 0x20);
        if (size > 16 || (size && !arms)) return;
        const bool allow = negotiated && planner_live && !c.scripted(c.ai_);
        for (unsigned k = c.delegates_.count; k; --k) {
            const auto i = k-1;
            const auto saved = p.claims[i];
            const Member m{c.members_[i], c.serials_[i]};
            bool found = false;
            for (unsigned j = 0; j < size; ++j)
                if (field<uintptr_t>(arms, j*4) == saved.army) {
                    found = member(c.battle_, saved.army, m);
                    break;
                }
            if (!found || (planner_live && c.script_owns(m.unit))) { drop(p, i, false); continue; }
            if (!Controller::transferred(m.unit)) {
                if (!field<unsigned>(m.unit, 0xea8) && !field<unsigned char>(m.unit, 0xc01) &&
                    !Controller::idle_authority(m.unit)) c.prune_pending_ = true;
                drop(p, i, false);
                continue;
            }
            unsigned now{};
            if (!allow || !holder181(c.battle_.environment, m.unit, now) || now != saved.slot)
                drop(p, i, true);
        }
    }
    Planner* lookup(uintptr_t ai) {
        if (!ai) return nullptr;
        for (auto& p : planners) if (p.control.ai_ == ai) return &p;
        return nullptr;
    }
    Planner* get(const Battle& b, uintptr_t ai) {
        if (auto* p = lookup(ai)) return p;
        const auto side = field<uintptr_t>(ai, 0x24);
        // A replacement planner must retire the previous ledger first.
        for (auto& p : planners) if (p.control.ai_ && p.side == side) return nullptr;
        for (auto& p : planners) if (!p.control.ai_) {
            p.control.configure(engine, 0);
            p.side = side;
            p.control.ai_ = ai;
            p.control.battle_ = b;
            return &p;
        }
        return nullptr;
    }
    void reset() {
        for (auto& p : planners) p.control.reset();
        session = 0;
        world = {};
        InterlockedExchange(&outstanding181, 0);
    }
    void bind(const Battle& b) {
        if (!world.same_world(b)) reset();
        world = b;
        const auto current = field<uintptr_t>(b.environment, 0x28248);
        if (session && session != current) maintain(false);
        session = current;
    }
    static void collect(Controller& c) {
        // Same roster/operation retirement boundary as solo, before the first
        // ordinary native command can reach a formation being returned.
        if (!c.retiring_ai() || scoped_ai) return;
        borrowed181 = &c;
        scoped_ai = c.ai_;
        __try { reinterpret_cast<Tick>(engine + 0x51f670)(c.ai_); }
        __finally { scoped_ai = 0; borrowed181 = nullptr; }
    }
    void maintain(bool negotiated) {
        const auto count = field<unsigned>(world.simulation, 0x88);
        const auto sides = field<uintptr_t>(world.simulation, 0x8c);
        if (!count || count > 16 || !sides) return;
        for (unsigned i = 0; i < count; ++i) {
            const auto side = field<uintptr_t>(sides, i*4);
            if (!side) continue;
            const auto ai = field<uintptr_t>(side, 0xc);
            for (auto& p : planners) {
                auto& c = p.control;
                if (!c.ai_ || p.side != side) continue;
                if (ai && (field<uintptr_t>(ai, 0) != world.environment ||
                    field<uintptr_t>(ai, 0x24) != side)) continue;
                const bool same = ai == c.ai_;
                if (ai) c.ai_ = ai;
                const bool live = planner_for(world, side, ai);
                // If an existing planner disappears, 546630 can still return
                // our exact human formations without reading the retired AI.
                // Defer collector work until a valid planner exists again.
                reconcile(p, side, negotiated && same && live, ai != 0);
                if (live) collect(c);
                if (!c.delegates_.count && !c.prune_pending_) c.reset();
            }
        }
        bool active = false;
        for (auto& p : planners)
            active |= p.control.delegates_.count || p.control.prune_pending_;
        InterlockedExchange(&outstanding181, active ? 1 : 0);
    }
    bool apply(uintptr_t env, unsigned slot, const unsigned* words, unsigned count) {
        if (!words || count < 2 || count > 129 || slot >= 8 ||
            words[0] < Recall || words[0] > ToggleUnit || (words[0] == ToggleUnit && count != 2))
            return false;
        const Battle b = read(env);
        Held own{};
        if (!b.environment || !enabled(b) || !held(b, slot, own)) return false;
        Selection confirmed;
        // A stale gift, forged mixed list, duplicate or changed roster is
        // rejected in full before touching the native transfer vector.
        for (unsigned i = 1; i < count; ++i) {
            const int pos = own.find(words[i]);
            if (pos < 0 || (i > 1 && words[i] <= words[i-1])) return false;
            confirmed.add({own.rows.members[pos], words[i]});
        }
        bind(b);
        auto* p = lookup(own.ai);
        if (!p && words[0] == Recall) return true;
        if (!p) p = get(b, own.ai);
        if (!p || p->side != own.side) return false;
        reconcile(*p, own.side, true);
        auto& c = p->control;
        bool give = words[0] != Recall;
        for (unsigned i = 0; i < confirmed.count; ++i) {
            const auto m = confirmed.units[i];
            const int n = c.owned(m.unit);
            if (n >= 0) {
                if (c.serials_[n] != m.id || p->claims[n].slot != slot) return false;
                give = false;
            }
        }
        if (give && confirmed.count > c.delegates_.capacity - c.delegates_.count) return false;
        for (unsigned i = 0; i < confirmed.count; ++i) {
            const auto m = confirmed.units[i];
            if (give) {
                const auto n = c.delegates_.count;
                c.enroll(m.unit, m.id);
                if (c.delegates_.count == n + 1)
                    p->claims[n] = {field<uintptr_t>(m.unit, 0x2a4), slot};
            } else {
                const int n = c.owned(m.unit);
                if (n >= 0) drop(*p, unsigned(n), true);
            }
        }
        if (c.delegates_.count || c.prune_pending_) InterlockedExchange(&outstanding181, 1);

        // Numbered groups are private UI widgets. Only the sender may ungroup
        // the just-recalled unit. This has no effect on native ownership.
        unsigned local_seat{};
        if (local_slot181(env, local_seat) && local_seat == slot) {
            if (give) {
                for (unsigned i = 0; i < confirmed.count; ++i) exchange.cancel_ungroup(confirmed.units[i]);
            } else if (words[0] == ToggleUnit && !Controller::transferred(confirmed.units[0].unit)) {
                const auto item = numbered_group(engine, b, confirmed.units[0]);
                if (item.group) exchange.queue_ungroup(b, item);
            }
        }
        return true;
    }
    static void wake() {
        if (input_window && controller.wake_) {
            auto window = input_window();
            if (window) PostMessageW(window, controller.wake_, 0, 0);
        }
    }
    void publish(const Battle& b, bool negotiated) {
        const auto want = exchange.wanted();
        if (!want.generation || !b.same_world(want)) return;
        const auto previous = exchange.state();
        State value{};
        value.network181 = true;
        value.generation = want.generation;
        value.possessed = want.formation != 0;
        unsigned slot{};
        Held own{};
        if (negotiated && local_slot181(b.environment, slot) && held(b, slot, own)) {
            auto* p = lookup(own.ai);
            auto owns = [&](uintptr_t u) {
                if (!p) return false;
                const auto n = p->control.owned(u);
                return n >= 0 && p->claims[n].slot == slot;
            };
            value.available = true;
            value.army_stamp181 = own.stamp();
            unsigned assigned = 0;
            for (unsigned i = 0; i < own.rows.count; ++i)
                if (owns(own.rows.members[i])) ++assigned;
            value.army = assigned && assigned == own.rows.count;
            value.army_mixed = assigned && !value.army;
            value.returning = assigned != 0;
            value.formation = want.formation && own.rows.find(want.formation, want.formation_id) >= 0 &&
                owns(want.formation);
            CardLookup lookup;
            for (unsigned i = 0; i <= group_count; ++i) {
                Selection selected;
                const auto stamp = target_members(engine, want, own.rows, i, selected, lookup);
                if (!stamp) continue;
                value.targets |= 1u << i;
                value.stamps[i] = stamp;
                for (unsigned j = 0; j < selected.count; ++j)
                    if (owns(selected.units[j].unit)) { value.ai |= 1u << i; break; }
            }
        } else exchange.suspend_requests(want.generation);
        exchange.publish(value);
        if (previous.formation != value.formation || previous.available != value.available ||
            previous.returning != value.returning || exchange.needs_ungroup_wake(GetTickCount64()) ||
            retry181 || exchange.pending(want)) wake();
    }
    bool tick(uintptr_t env) {
        bool network = false;
        __try {
            network = env && field<uintptr_t>(env, 0x28248);
            if (!network) {
                if (session) {
                    if (world.environment == env && Controller::live_world(engine, world)) maintain(false);
                    reset();
                }
                return false;
            }
            const auto b = read(env);
            if (b.environment) {
                bind(b);
                const bool negotiated = enabled(b);
                maintain(negotiated);
                publish(b, negotiated);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) { return network; }
        return true;
    }
    Controller* admit(uintptr_t ai) {
        __try {
            if (!ai || !session || !outstanding181) return nullptr;
            auto* p = lookup(ai);
            if (!p || !Controller::live_world(engine, world) ||
                field<uintptr_t>(world.environment, 0x28248) != session) return nullptr;
            const auto side = field<uintptr_t>(ai, 0x24);
            if (side != p->side || !planner_for(world, side, ai)) return nullptr;
            // A native gift can be delivered by the same batch just drained.
            // Release the old slot before the next native planning decision.
            reconcile(*p, side, enabled(world));
            return p->control.delegates_.count || p->control.prune_pending_ ? &p->control : nullptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    }
    bool schedule(uintptr_t ai) {
        auto* c = admit(ai);
        if (!c) return false;
        borrowed181 = c;
        scoped_ai = ai;
        __try { scheduler(ai); }
        __finally { scoped_ai = 0; borrowed181 = nullptr; }
        if (c->admitted()) eligibility(ai);
        c->admitted_ = false;
        return true;
    }

    // Window-side input. Convert the existing group/formation UI to stable
    // serials before sending. Never substitute an entire army for a bad group.
    static void select(const Battle& b, uintptr_t manager, uintptr_t rows, unsigned count,
                       bool group, bool (*chosen)(uintptr_t, uintptr_t)) {
        unsigned slot{};
        Held own{};
        if (!local(b, slot, own)) return;
        Selection selection;
        for (unsigned i = 0; i < own.rows.count; ++i) {
            const auto id = own.rows.ids[i];
            const auto card = card_for(manager, id);
            if (!card || (!group && !chosen(manager, card))) continue;
            for (unsigned j = 0; j < count; ++j)
                if (field<uintptr_t>(rows, 4*j) == card) {
                    selection.add({own.rows.members[i], id});
                    break;
                }
        }
        if (selection.count) exchange.select(b, selection);
    }
    void append(const Held& own, const Selection& selected, Action action) {
        if (!selected.count || out.count == 3) return;
        auto& f = out.frames[out.count];
        f.count = 1;
        f.words[0] = action;
        for (unsigned i = 0; i < own.rows.count; ++i)
            if (selected.contains({own.rows.members[i], own.rows.ids[i]}))
                f.words[f.count++] = own.rows.ids[i];
        if (f.count > 1 && (action == Recall || f.count == selected.count + 1)) ++out.count;
    }
    void encode(const Battle& b, const Held& own, const Request& request) {
        if (request.sector < 0) return;
        Selection selected;
        if (request.sector == army_sector) {
            if (request.stamp != own.stamp()) return;
            for (unsigned i = 0; i < own.rows.count; ++i)
                selected.add({own.rows.members[i], own.rows.ids[i]});
        } else if (request.sector == unit_sector) {
            if (request.unit.unit != b.formation || request.unit.id != b.formation_id) return;
            selected.add(request.unit);
        } else {
            const unsigned index = unsigned(request.sector - first_group);
            CardLookup cards;
            if (index >= group_count || !request.stamp ||
                request.stamp != target_members(engine, b, own.rows, index, selected, cards)) return;
        }
        append(own, selected, request.sector == unit_sector ? ToggleUnit : Toggle);
    }
    void pump(const Battle& b) {
        unsigned slot{};
        Held own{};
        if (!b.generation || !b.environment || !ready181(b.environment) ||
            !b.same_world(read(b.environment)) || !local(b, slot, own)) {
            out = {};
            return;
        }
        const auto current = field<uintptr_t>(b.environment, 0x28248);
        if (!out.battle.same_world(b) || out.session != current || out.slot != slot) out = {};
        out.battle = b;
        out.session = current;
        out.slot = slot;
        for (unsigned i = 0; i <= 32; ++i) {
            while (out.first < out.count) {
                const auto& f = out.frames[out.first];
                bool valid = true;
                for (unsigned n = 1; n < f.count; ++n)
                    if (own.find(f.words[n]) < 0) { valid = false; break; }
                if (valid && !send181(b.environment, f.words, f.count)) {
                    InterlockedExchange(&retry181, 1);
                    return;
                }
                ++out.first;
            }
            out.first = out.count = 0;
            if (i == 32 || !exchange.pending(b)) return;
            const auto next = exchange.receive(b.generation);
            append(own, next.before, Recall);
            encode(b, own, next.request);
            append(own, next.after, Recall);
        }
    }
    void flush() {
        const auto window = input_window ? input_window() : nullptr;
        if (!window || GetCurrentThreadId() != GetWindowThreadProcessId(window, nullptr) || sending) return;
        sending = true;
        InterlockedExchange(&retry181, 0);
        __try { pump(exchange.wanted()); }
        __except (EXCEPTION_EXECUTE_HANDLER) { out = {}; }
        sending = false;
    }
};
inline Network181 network181;
inline void flush181() { network181.flush(); }
inline bool apply181(uintptr_t battle, unsigned slot, const unsigned* words, unsigned count) {
    __try { return !scoped_ai && network181.apply(battle, slot, words, count); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
