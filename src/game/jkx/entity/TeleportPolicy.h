#pragma once

namespace jkx {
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
