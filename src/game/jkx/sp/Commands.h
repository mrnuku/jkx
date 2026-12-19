#pragma once
#include "../GameVariant.h"

namespace jkx {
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
} // namespace jkx
