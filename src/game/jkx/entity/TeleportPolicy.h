// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool TeleportPulseMP( bool server, bool multiplayer, bool activePlayer, bool spectator ) {
	return server && multiplayer && activePlayer && !spectator;
}

constexpr float TeleportEventHeight( float feetZ, bool mapArrival ) {
	// TeleportPlayer queues the arrival event at the raw destination, before
	// lifting the player's hull by one unit. Spawn and exit use ps.origin.
	return feetZ + ( mapArrival ? 23.0f : 24.0f );
}

constexpr bool TouchTeleport( bool mp, int flags, bool dead, bool npc, bool spectator ) {
	if ( mp ) {
		return !dead && ( !( flags & 1 ) || spectator );
	}
	// G_TouchTriggersLerped admits a dead player only to DEAD_OK volumes.
	return ( !dead || ( !npc && ( flags & 16 ) ) ) && !( npc && ( flags & 4 ) );
}

constexpr bool KeepTeleportAngles( bool academyMP, float pitch ) {
	return academyMP && pitch > 999999.0f;
}

constexpr float TeleportFeet( float origin ) {
	// TeleportPlayer adds one unit at the destination. Q4 locates the hull at the feet.
	return origin - 24.0f + 1.0f;
}
} // namespace jkx
