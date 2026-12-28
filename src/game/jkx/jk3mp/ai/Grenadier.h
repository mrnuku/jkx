// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool SpecialistReachedJK3MP( bool reached, bool scout, bool visible, float distanceSq ) {
	return reached || ( scout && visible && distanceSq <= 10000 );
}

// BG_SabersOff still treats the remaining blade of a dual or staff loadout as live.
constexpr bool GrenadierApproachJK3MP( bool thermal, float distanceSq, bool equipped, int holstered, int style ) {
	const bool active = equipped && ( !holstered || ( holstered == 1 && ( style == 6 || style == 7 ) ) );
	return thermal && distanceSq < 128 * 128 && !active;
}

constexpr bool GrenadierRangeJK3MP( bool thermal, float distanceSq, float horizontalSq ) {
	return thermal ? horizontalSq < 1024 * 1024 : distanceSq <= 64 * 64;
}

constexpr bool GrenadierFireJK3MP( bool clear, bool moving, bool faceEnemy, bool dontFire, bool forced, bool ready ) {
	return clear && ( !moving || faceEnemy ) && !dontFire && !forced && ready;
}

} // namespace jkx
