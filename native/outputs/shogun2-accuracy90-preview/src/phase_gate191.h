#pragma once
#include <array>
#include <cstdint>
#include <cwchar>

// This is a Testing-only opt-in. Ordinary Shogun gives us an ordered result,
// never an independently committable half-result. Neither an environment
// variable nor a Hello in the existing possession protocol is proof of one.
namespace phase191 {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using Digest = std::array<unsigned char, 32>;
constexpr U32 version = 19101;
constexpr U64 period_us = 50000;
constexpr U32 world_ms = 100;
enum class Request : U32 { Off, Observe, Experiment };
enum class Gate : U32 { Original, ObserveOnly, NoCarrier, Unsupported, Disagreement, Offline };
inline Request request(const wchar_t* name) noexcept {
    if (name && !std::wcscmp(name,L"observe")) return Request::Observe;
    if (name && !std::wcscmp(name,L"request")) return Request::Experiment;
    return Request::Off;
}
constexpr Gate installed_gate(Request r) noexcept {
    return r==Request::Experiment ? Gate::NoCarrier :
           r==Request::Observe ? Gate::ObserveOnly : Gate::Original;
}
static_assert(installed_gate(Request::Experiment)==Gate::NoCarrier,
              "A request must never activate the unproved live transport");
enum Field : U32 {
    Engine, Loader, Adapter, Payloads, Scripts, Map, Rules, Seats, Start, Policy, FieldCount
};
struct Offer {
    U64 epoch{};
    U32 protocol{}, seat{}, roster{}, rate{}, session{}, support{};
    // Explicit consent and scope. Campaign turns, naval and replay are
    // separate modes. An unknown state cannot opt itself in.
    bool opted_in{}, testing{}, private_match{}, multiplayer_land{}, normal_speed{};
    Digest id[FieldCount]{};
    bool eligible() const noexcept {
        if (!epoch || protocol!=version || seat>1 || roster!=3 || rate!=1 || !session ||
            support!=version || !opted_in || !testing || !private_match ||
            !multiplayer_land || !normal_speed) return false;
        for (const auto& field : id) if (field==Digest{}) return false;
        return true;
    }
};
inline Gate offline_gate(const Offer& a,const Offer& b) noexcept {
    if (!a.eligible() || !b.eligible()) return Gate::Unsupported;
    if (a.epoch!=b.epoch || a.session!=b.session || a.seat==b.seat)
        return Gate::Disagreement;
    for (unsigned i=0;i<FieldCount;++i) if (a.id[i]!=b.id[i]) return Gate::Disagreement;
    return Gate::Offline;
}
} // namespace phase191
