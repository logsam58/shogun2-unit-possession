#pragma once
#include <windows.h>
#include <cstdint>
#include <cstddef>
namespace deck174 {
enum RecoveryEvent169 : unsigned { RecoverySample169=1,RecoveryInitialize169=2,RecoverySelect169=3,RecoveryClose169=4,RecoveryBindings169=5 };
enum RecoveryReason169 : unsigned { RecoveryRegained169=1,RecoveryDevice169=2,RecoveryRemoteGap169=4,RecoverySetMismatch169=8,RecoveryManifest169=16,RecoveryReassert169=32,RecoveryShowBindings169=64 };
// In-memory observations only. No logger, worker, new Steam API calls or recovery policy.
struct alignas(8) RecoveryTrace169 {
 unsigned magic{0x39505244},version{1},bytes{sizeof(RecoveryTrace169)};volatile LONG sequence{};
 unsigned event{},owner_thread{},sampling_thread{},context{},state{},flags{};
 uint64_t sample_us{},wall_ms{},poll_sequence{},epoch{},controller{},desired_set{},observed_set{},cached_set{};
 unsigned observed_queried{},activation_reasons{},desired_valid{},availability_queried{};
 uint64_t current_queries{},activation_attempts{},manifest_attempts{},manifest_wall_ms{};
 unsigned manifest_result_valid{},manifest_result{};
 uint64_t raw_digital_available{},physical_digital{},invalid_digital_origins{},required_digital{};
 unsigned raw_analog_available{},valid_analogs{},required_analogs{},handles_present{};
 int analog_modes[6]{},connected_count{},bad_origin_expected{},bad_origin_observed{};
 uint64_t inactive_since{};unsigned manifest_refreshed{},manifest_pending{};
};
static_assert(offsetof(RecoveryTrace169,sequence)==12,"Recovery probe prefix drift");
}
