// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// PM_irand_timesync in both bg_saber.c releases advances pm->cmd.serverTime
// through Q_random. Only the low 16 bits enter its upper-exclusive draw.
constexpr int SaberCommandIndex( int seed, int count ) {
	return ( ( seed & 0xffff ) * count ) >> 16;
}

constexpr int AdvanceCommandMP( unsigned &seed ) {
	seed = 69069u * seed + 1u;
	return int( seed & 65535u );
}

constexpr int ChainDrawMP( unsigned &seed, int low, int high ) {
	return low + SaberCommandIndex( AdvanceCommandMP( seed ), high - low );
}

// PM_SetSaberMove gives the heavily used right arm twice the chance
// of a pain cry. Only a successful roll draws a pain sound band.
constexpr int SaberPainDrawJK3MP( unsigned &seed, bool rightArm ) {
	return ChainDrawMP( seed, 0, rightArm ? 5 : 10 ) == 0 ? ChainDrawMP( seed, 1, 100 ) : 0;
}

struct commandRandomMP_t {
	int		 time = 0;
	unsigned seed = 0;

	// Prediction can rerun even the very same command. Start a fresh
	// sequence on each execution without changing the user command clock.
	constexpr void Begin( int commandTime ) {
		time = commandTime;
		seed = static_cast<unsigned>( commandTime );
	}

	constexpr unsigned &Seed( int commandTime ) {
		if ( time != commandTime ) {
			Begin( commandTime );
		}
		return seed;
	}
};

} // namespace jkx
