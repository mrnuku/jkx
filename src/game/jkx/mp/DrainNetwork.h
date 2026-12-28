// Copyright (C) 2026 JKX
#pragma once
#include "ForceNetwork.h"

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

using drainNetworkMP_t = forceNetworkMP_t<drainSampleMP_t>;

} // namespace jkx
