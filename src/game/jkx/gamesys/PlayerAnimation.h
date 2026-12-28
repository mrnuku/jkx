// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// PM_GetTimeScaleMod. Original Outcast restricted the second branch to
// Tavion and Desann. Academy (and later OpenJK Outcast) accepts any client
// there, so a locked Academy player still qualifies while using Speed.
constexpr float CampaignAnimationRate( gameVariant_t variant, float timeScale, bool player, bool locked,
									   bool outcastBoss, bool longLeap, bool matrix = false ) {
	if ( matrix || timeScale <= 0.0f ) {
		return 1.0f;
	}
	if ( variant == gameVariant_t::JK2SP ) {
		return ( player ? !locked : outcastBoss ) ? 1.0f / timeScale : 1.0f;
	}
	return variant == gameVariant_t::JK3SP && !longLeap ? 1.0f / timeScale : 1.0f;
}

constexpr int CampaignAnimHold( int length, float timeScaleMod ) {
	return timeScaleMod == 1.0f ? length : int( length / timeScaleMod );
}

// WP_ForcePowerRun reasserts sustained Grip and Lightning. Rank one
// starts a short gesture and does not request another hold each tick.
constexpr bool ResumeForceHold( int rank, bool ownsTorso, bool blocked ) {
	return rank > 1 && !ownsTorso && !blocked;
}

constexpr bool BodyShotStarted( int now, int shotTime, int weapon, int shotWeapon ) {
	return shotTime >= 0 && shotTime <= now && weapon == shotWeapon;
}

// PM_SetAnim applies RESTART to the requested attack, never to a higher-priority
// hold that kept the channel. The other channel can still accept the same shot.
constexpr bool RestartBodyShot( bool firing, bool attackChannel, int shotTime, int previousShot ) {
	return firing && attackChannel && shotTime != previousShot;
}
} // namespace jkx
