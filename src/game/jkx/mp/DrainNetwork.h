#pragma once

namespace jkx {

// The reliable stream carries transitions. Only the authoritative snapshot
// clock advances a renewable channel during correction, never predicted time.
struct drainSampleMP_t {
	int	 life	   = 0;
	int	 arena	   = 0;
	int	 time	   = 0;
	int	 until	   = 0;
	int	 hand	   = 0;
	int	 ready	   = 0;
	int	 pass	   = 0;
	bool renewable = false;

	constexpr bool Valid( ) const {
		if ( life <= 0 || time < 0 || arena < 0 || ready < 0 || ready - time > 3000 ) {
			return false;
		}
		if ( !until ) {
			return !pass && !hand && !renewable;
		}
		return until >= time && until - time <= 500 && hand >= time && hand - time <= 20000 && ready <= time &&
			   ( !pass || ( pass >= 4 && pass <= 6 ) );
	}

	constexpr bool Changed( const drainSampleMP_t &previous ) const {
		if ( previous.life != life || previous.arena != arena ) {
			return until || ready > time;
		}
		return hand != previous.hand || ready != previous.ready || pass != previous.pass ||
			   renewable != previous.renewable || ( !renewable && until != previous.until );
	}

	constexpr drainSampleMP_t At( int currentLife, int instance, int snapshot, bool alive ) const {
		if ( !alive || life != currentLife || arena != instance || time > snapshot ||
			 ( until && ( snapshot > hand || ( !renewable && snapshot > until ) ) ) ) {
			return { };
		}
		drainSampleMP_t result = *this;
		if ( renewable && snapshot <= 0x7fffffff - 500 ) {
			result.until = snapshot + 500;
		}
		return result;
	}
};

struct drainNetworkMP_t {
	drainSampleMP_t current;
	// A start, a later first payment, and a stop can all precede the
	// same snapshot. Keep the last accepted baseline until each is due.
	drainSampleMP_t pending[ 8 ] = { };
	int				count		 = 0;

	constexpr bool Queue( const drainSampleMP_t &sample, int life ) {
		const drainSampleMP_t &latest = count ? pending[ count - 1 ] : current;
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

	constexpr drainSampleMP_t Restore( int life, int arena, int snapshot, bool alive ) {
		while ( count &&
				( pending[ 0 ].life < life || ( pending[ 0 ].life == life && pending[ 0 ].time <= snapshot ) ) ) {
			current = pending[ 0 ];
			DiscardFirst( );
		}
		return current.At( life, arena, snapshot, alive );
	}
};

} // namespace jkx
