#pragma once
#include "personal_input199.h"
#include "possession_lease.h"
static PossessionLease possession_lease{};
// Explicit unavailable audio/dismount providers for isolated legacy firing
// fixtures. These do not model a full adapter. Production sound/input and
// native dismount ownership execute in verify_audio/input/dismount143 instead.
static bool dismount_native_motion143(){return false;}
static bool network_actor_active(){return false;}
static bool locomotion_has_static_idle(uintptr_t){return false;}
static bool inherited_idle187(uintptr_t,unsigned,uintptr_t,unsigned){return false;}
static volatile LONG bow_family142=-1;
static bool equipment_ranged_selected81(){return equipment_slot81==equipment81::Ranged;}
// These four isolated weapon fixtures have no charge task or charge input.
// Charge ownership is exercised separately with the full adapter.
static bool charge_input_locked146(){return false;}
static bool charge_native_task146(uintptr_t){return false;}
