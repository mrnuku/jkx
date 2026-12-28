// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr bool PlatReady( gameVariant_t variant, int delay, int lastMoveTime, int now ) {
	return variant != gameVariant_t::JK2MP || !delay || lastMoveTime < now;
}

constexpr bool HoldPlatform( gameVariant_t variant, int delay, int health ) {
	return health > 0 && ( variant != gameVariant_t::JK2MP || !delay );
}

constexpr float ButtonDistance( float x, float y, float z, float sizeX, float sizeY, float sizeZ, float lip ) {
	return ( x < 0 ? -x : x ) * sizeX + ( y < 0 ? -y : y ) * sizeY + ( z < 0 ? -z : z ) * sizeZ - lip;
}

constexpr int RotateAxis( int flags ) {
	return flags & 4 ? 2 : flags & 8 ? 0 : 1;
}

constexpr int BobAxis( int flags ) {
	return flags & 1 ? 0 : flags & 2 ? 1 : 2;
}

constexpr bool RotationStarts( bool multiplayer, int flags ) {
	return multiplayer || ( flags & 1 );
}

constexpr bool BobStarts( bool multiplayer, int flags ) {
	return multiplayer || !( flags & 4 );
}

constexpr bool RotationImpact( gameVariant_t variant, int flags ) {
	return variant == gameVariant_t::JK3MP
			   ? ( flags & 16 ) != 0
			   : ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) && ( flags & 2 ) != 0;
}

// BG_EvaluateTrajectory permits negative phase at map start. idExtrapolate
// clamps before its start, so move the epoch back by whole cycles.
constexpr int SineEpoch( int epoch, int period, int now ) {
	return epoch <= now ? epoch : now + ( epoch - now - 1 ) % period + 1 - period;
}

constexpr int SineQuarter( int period ) {
	// Native parametric durations use integral milliseconds.
	return period < 4 ? 1 : ( period + 2 ) / 4;
}

constexpr float SineScale( int quarter, float distanceFactor ) {
	return 1.0f / ( quarter * 0.001f * distanceFactor );
}
}
