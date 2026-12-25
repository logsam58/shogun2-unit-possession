#pragma once

// Original 29fd50 binds the battle command provider to this network session.
// Solo simulation and native replay playback use different providers.
static bool native_battle_has_network(uintptr_t battle) {
    return battle && field<uintptr_t>(battle,0x28248)!=0;
}
