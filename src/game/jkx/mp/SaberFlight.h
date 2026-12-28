// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SS_STAFF routes alt-fire to the kick before the throw check. A staff
// folded to a single blade can then use its profile's explicit exception.
constexpr bool ThrowableJK3MP( int style, bool throwable, bool singleThrowable, int blades, bool partial ) {
	return style != 7 && ( throwable || ( singleThrowable && blades > 1 && partial ) );
}

constexpr int ReturnSpeedJK3MP( int rank, float distance ) {
	const int base = rank >= 3 ? 900 : 700;
	return base - ( distance < 64 ? 200 : distance < 128 ? 150 : distance < 256 ? 100 : 0 );
}

constexpr bool SaberSpinMP( bool academy, bool returning, float distance, bool returnDamage, bool holstered ) {
	return !returning || ( academy ? returnDamage && !holstered : distance > 512.0f );
}

constexpr bool ThrownKnockdownJK3MP( int defense, int rank, int roll ) {
	return defense > rank || ( defense == rank && roll <= 4 );
}

constexpr bool SmashHiltJK3MP( int damage, bool extraDefense ) {
	return extraDefense || damage > 10;
}

// Only Academy direct object contacts set noDCheck. Client targets
// always require both the PVS and a strict distance check.
constexpr bool ThrowReachMP( bool academy, bool direct, bool player, float distance, float radius, bool visible ) {
	return ( academy && direct && !player ) || ( visible && distance < ( direct ? 256.0f : radius ) );
}
}
