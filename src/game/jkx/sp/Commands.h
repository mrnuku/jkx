// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// PmoveSingle clears PMF_RESPAWNED on the first living command without
// primary attack. Holding jump or use alone does not extend the lock.
enum class spawnCommand_t {
	Keep,
	Block,
	Release
};

constexpr spawnCommand_t SpawnCommandSP( int health, bool attack ) {
	return health <= 0 ? spawnCommand_t::Keep : attack ? spawnCommand_t::Block : spawnCommand_t::Release;
}

// ClientThink_real lets the dead keep their respawn command. Script locks
// leave the view free, whereas a held player faces the attacker.
struct campaignControl_t {
	bool scripted;
	bool held;

	constexpr bool Locked( ) const {
		return scripted || held;
	}
};

constexpr campaignControl_t CampaignControl( gameVariant_t variant, int health, bool scripted, int now, int gripUntil,
											 int drainUntil ) {
	if ( health <= 0 || ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) ) {
		return { };
	}
	return { scripted, now < gripUntil || ( variant == gameVariant_t::JK3SP && now < drainUntil ) };
}

// ClientThink_real drops the scope on movement before the campaign
// locks player input. Crouch movement and leaning are allowed.
constexpr bool DisruptorUnzoomSP( bool horizontal, int up, bool use ) {
	return up > 0 || ( horizontal && up >= 0 && !use );
}

// PM_AdjustAttackStates admits a fresh zoom command on a different
// condition. Leaning retains an existing scope but cannot start one.
constexpr bool DisruptorToggleSP( bool horizontal, int up, bool pressed, bool altFiring ) {
	return pressed && !altFiring && ( up < 0 || !horizontal );
}

struct useCommand_t {
	int	 remaining;
	bool emit;
};

// PM_Use debounces the request, even if TryUse finds no target. Releasing
// the key early does not bypass the rest of the quarter-second delay.
constexpr useCommand_t UseSP( int remaining, int elapsed, bool held ) {
	const int msec = elapsed < 1 ? 1 : elapsed > 200 ? 200 : elapsed;
	if ( remaining > msec ) {
		return { remaining - msec, false };
	}
	return { held ? 250 : 0, held };
}

} // namespace jkx
