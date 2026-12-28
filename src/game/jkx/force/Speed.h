// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {

// Both campaigns express Speed duration in slowed game time. Academy
// Rage uses the same table one rank lower, and never stacks with Speed.
constexpr float ForceSpeedScale( int rank ) {
	return rank <= 0 ? 1.0f : rank >= 3 ? 0.25f : 1.0f - 0.25f * rank;
}

constexpr float CampaignSpeedScale( int speed, int rage ) {
	return ForceSpeedScale( speed >= rage - 1 ? speed : rage - 1 );
}

// WP_ForcePowersUpdate stops timed powers strictly after their deadline.
constexpr bool SpeedActive( int now, int until ) {
	return until != 0 && now <= until;
}

// PmoveSingle advances integration time, leaving the command duration
// used for button and movement timers alone. Academy's second branch
// accepts any client, including a player locked by a script.
constexpr float PlayerMoveRateSP( gameVariant_t variant, float timeScale, bool locked ) {
	if ( timeScale <= 0.0f || timeScale >= 1.0f ) {
		return 1.0f;
	}
	return variant == gameVariant_t::JK3SP || ( variant == gameVariant_t::JK2SP && !locked ) ? 1.0f / timeScale : 1.0f;
}

// ForceSpeed can be switched off before WP_ForcePowerUsable checks
// whether a new activation is permitted. Outcast SP has no toggle.
constexpr bool CancelSpeed( gameVariant_t variant, int now, int until, int deactivate ) {
	return ( variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) &&
		   SpeedActive( now, until ) && now > deactivate;
}

// ForceSpeed and WP_ForcePowerStart. Cancellation is strictly after the
// deactivation deadline, even when the owner cannot afford a new cast.
inline bool ForceSpeed( int rank, int now, int &energy, int &until, int &cancelTime, float &scale,
						gameVariant_t variant = gameVariant_t::JK2MP ) {
	if ( SpeedActive( now, until ) ) {
		if ( !CancelSpeed( variant, now, until, cancelTime ) ) {
			return false;
		}
		until = 0;
		return true;
	}
	if ( rank < 1 || rank > 3 || energy < 50 ) {
		return false;
	}
	energy -= 50;
	cancelTime = now + 1500;
	until	   = now + 5000 * ( rank + 1 );
	if ( variant == gameVariant_t::JK2MP ) {
		scale = 2.0f;
	}
	return true;
}

}
