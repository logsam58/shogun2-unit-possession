#pragma once

// The native idle selector (3e4850) maps these unpaired foot stances to
// stationary actions. Its moving counterpart (3e44f0) has no walking case
// for them. Check action ownership and contact separately on each path.
namespace infantry187 {
inline bool formation_mode(unsigned mode) noexcept {
    return (mode>=8&&mode<=10)||(mode>=14&&mode<=17);
}
// COMBAT_READY, COMBAT_READY_KNEEL, COMBAT_READY_MELEE, AIM, KNEEL_AIM
// and the ten unpaired COMBAT_IDLE variations. Attack ends at 430,
// guard starts at 441. A pending melee commitment always has priority.
// Stance normalization can leave a standing soldier with a kneeling idle.
// Do not use interruptibility alone. Even FIRE can be interrupted by 3dd9b0.
inline bool stationary_clip(unsigned id) noexcept {
    return id==90||id==106||id==109||id==124||id==127||(id>=431&&id<=440);
}
// STAND[_TRAINED]_TO_COMBAT_READY[_MELEE]. These are entries into
// formation readiness, distinct from turns, steps, aim and weapon actions.
inline bool ready_entry(unsigned id) noexcept {
    return id==4||id==5||id==62||id==63;
}
}
