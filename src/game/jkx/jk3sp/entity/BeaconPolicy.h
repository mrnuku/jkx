// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int BeaconSpawnCount( const char *targetname ) {
	return *targetname ? 0 : 1;
}

constexpr int BeaconNextFrame( int frame ) {
	// G_Animate advances the model before beacon_think sees the last
	// deployment frame. The repeating signal never returns to frame 30.
	return frame == 60 ? 31 : frame + 1;
}

constexpr bool BeaconStartSignal( int frame ) {
	return frame == 30;
}

constexpr int BeaconNextTick( int previous ) {
	// FRAMETIME / 2 and the campaign's default 20 Hz server tick coincide.
	return previous + 50;
}

} // namespace jkx
