// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool AcceptEnemy( int now, int confusionUntil, int charmUntil, bool teammate ) {
	return confusionUntil <= now && ( !teammate || charmUntil <= now );
}

constexpr bool AngerVoice( bool scripted, bool teamContact, bool pushed, bool arena, bool boba ) {
	// The arena branch deliberately bypasses forcePushTime.
	return !scripted && !teamContact && ( arena || !pushed ) && !boba;
}

constexpr bool AngerAlert( bool noGroups, bool interrogating, bool gripped, bool exception ) {
	// Do not wake the group during an interrogation. Raven does not
	// schedule a replacement call when the interrogation expires.
	return !noGroups && !interrogating && !gripped && !exception;
}

constexpr bool RememberContact( bool incoming, bool previousSaber, bool attackerSaber, bool saberHit ) {
	// Keep the saber opponent when hit by a shooter, or when dealing
	// incidental non-saber damage while fencing.
	return !previousSaber || ( incoming ? attackerSaber : !attackerSaber || saberHit );
}

constexpr int AllyJediDelay( float distance ) {
	if ( distance < 256.0f ) {
		return 0;
	}
	if ( distance > 2048.0f ) {
		return distance >= 4500.0f ? 500 : 5000 - int( distance );
	}
	return distance >= 1250.0f ? 5000 : int( distance * 4.0f );
}
}
