// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

template<class sample_t> struct forceNetworkMP_t {
	sample_t current;
	// Multiple changes can precede the same snapshot. Keep the last
	// accepted baseline until each transition is due.
	sample_t pending[ 8 ] = { };
	int		 count		  = 0;

	constexpr bool Queue( const sample_t &sample, int life ) {
		const sample_t &latest = count ? pending[ count - 1 ] : current;
		if ( !sample.Valid( ) || sample.life < life || sample.life < latest.life ||
			 ( sample.life == latest.life && sample.time < latest.time ) ) {
			return false;
		}
		if ( count && latest.time == sample.time && latest.life == sample.life ) {
			pending[ count - 1 ] = sample;
			return true;
		}
		if ( count == 8 ) {
			// A prolonged PVS gap may span many casts. Each update is
			// self-contained, so retain the newest complete transitions.
			DiscardFirst( );
		}
		pending[ count++ ] = sample;
		return true;
	}

	constexpr void DiscardFirst( ) {
		for ( int i = 1; i < count; ++i ) {
			pending[ i - 1 ] = pending[ i ];
		}
		--count;
	}

	constexpr sample_t Restore( int life, int arena, int snapshot, bool alive ) {
		while ( count &&
				( pending[ 0 ].life < life || ( pending[ 0 ].life == life && pending[ 0 ].time <= snapshot ) ) ) {
			current = pending[ 0 ];
			DiscardFirst( );
		}
		return current.At( life, arena, snapshot, alive );
	}
};

} // namespace jkx
