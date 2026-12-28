// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../jk3mp/Deployment.h"

namespace jkx {
// WP_RemoveOldTraps counts only attached SP traps (activator is set
// on contact). Both MP games count by parent from the moment of launch.
constexpr int DeploymentLimit( gameVariant_t variant, bool mine, bool cheats ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return mine ? 10 : 0;
		case gameVariant_t::JK3SP:
			return 5;
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			return LimitDeploymentsJK3( mine ? 1 : 2, cheats ) ? 10 : 0;
		default:
			return 0;
	}
}

constexpr bool CountsDeployment( gameVariant_t variant, bool mine, bool sameOwner, bool mounted ) {
	if ( variant == gameVariant_t::JK3SP && !mine ) {
		// Academy's original WP_FireDetPack counts all packs on the map.
		return true;
	}
	return sameOwner && ( mounted || variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP );
}

constexpr bool RetireDeployment( gameVariant_t variant, bool mine, int count, int limit ) {
	if ( !limit ) {
		return false;
	}
	return variant == gameVariant_t::JK3SP && !mine ? count == limit : count >= limit;
}

constexpr int MountedHealth( bool multiplayer, bool mine ) {
	return multiplayer ? ( mine ? 5 : 1 ) : ( mine ? 15 : 25 );
}

constexpr float MountedExtent( gameVariant_t variant, bool mine, bool alternate ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return mine ? ( alternate && variant == gameVariant_t::JK2MP ? 1.5f : 3.0f ) : 2.0f;
	}
	return mine ? 4.0f : 10.0f;
}

constexpr bool TriggersProximitySP( float distanceSquared, bool ownerPresent, bool owner, bool alive,
									bool damageable ) {
	return ownerPresent && !owner && alive && damageable && distanceSquared < 190.0f * 190.0f;
}

constexpr int MineIntervalSP( bool proximity ) {
	return proximity ? 500 : 100;
}

constexpr bool ProximityExpiredSP( int now, int launchTime ) {
	return now - launchTime >= 40000;
}
}
