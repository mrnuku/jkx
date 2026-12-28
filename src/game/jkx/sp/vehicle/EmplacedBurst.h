// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int EmplacedReserve( bool academy, int current ) {
	// WeaponThink keeps NPCs supplied. The chair and the E-Web both cost
	// one unit of AMMO_EMPLACED, including the E-Web's alternate effects.
	return academy ? ( current < 1 ? current + 10 : current ) : ( current < 10 ? current + 100 : current );
}

constexpr int EmplacedBurstCount( int skill ) {
	// ShootThink counts only the rounds left after the opening shot.
	return skill == 0 ? 1 : 2;
}

constexpr int EmplacedShotDelay( int skill, bool reelo, int remaining, int delay, int wait, int jitter ) {
	if ( reelo ) {
		return 1000 + jitter;
	}
	const int spacing = wait + ( skill == 0 ? 400 : skill == 1 ? 200 : 0 ) + jitter;
	if ( !remaining && spacing ) {
		return spacing;
	}
	return delay + ( skill == 0 ? 150 : skill == 1 ? 100 : 0 );
}

} // namespace jkx
