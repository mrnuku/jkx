// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/WeaponIdentity.h"

namespace jkx {

// PM_DoChargedWeapons suppresses primary charge audio on NPCs, notably
// Weequay bowcasters. The alternate channel is audible on both titles.
constexpr bool NPCChargeSound( bool alternate ) {
	return alternate;
}

constexpr bool NPCChargeValid( bool forced, bool stillForced, int targetId, int currentId, bool alive ) {
	return forced ? stillForced : !stillForced && targetId >= 0 && currentId == targetId && alive;
}

// A controlled NPC's disruptor has no player scope. An alternate rocket
// delays until button-up for lock acquisition without a damage multiplier.
constexpr bool ControlChargesSP( weapon_t weapon, bool alternate, bool charges ) {
	return weapon == weapon_t::WP_ROCKET_LAUNCHER ? alternate : weapon != weapon_t::WP_DISRUPTOR && charges;
}

constexpr int ControlledThrowDelaySP( bool academy, weapon_t weapon ) {
	return academy && weapon == weapon_t::WP_THERMAL ? 300 : 0;
}

} // namespace jkx
