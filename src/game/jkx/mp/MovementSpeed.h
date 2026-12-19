#pragma once

namespace jkx {
// Weapon animation advances on presentation frames. Retain the movement
// decisions separately so that replay never starts a cut or rewinds a pose.
struct saberSpeedMP_t {
	int	 start		= 0;
	int	 end		= 0;
	bool attack		= false;
	bool spinning	= false;
	bool transition = false;

	constexpr bool Active( int time ) const {
		return start <= time && time < end;
	}
};

constexpr saberSpeedMP_t ReplaySaberSpeedMP( int time, int processed, bool rejected, bool sameCommand,
											 const saberSpeedMP_t &server, const saberSpeedMP_t &original ) {
	if ( server.Active( time ) ) {
		return server;
	}
	// A repeated server command advances simulation time without
	// acknowledging a later local input. Preserve only unacknowledged cuts.
	if ( sameCommand && !rejected && original.start > processed && original.Active( time ) ) {
		return original;
	}
	return { };
}

// Both g_speed defaults are 250. BG_AdjustClientSpeed starts from
// basespeed on every replay, never from a previously scaled result.
struct speedMP_t {
	bool  academy;
	float speed = 250.0f;

	// JK2MP playerState_t::speed is integral, JK3MP stores a float.
	constexpr void Scale( float factor ) {
		speed *= factor;
		if ( !academy ) {
			speed = static_cast<int>( speed );
		}
	}

	constexpr void Force( bool backwardRun, bool grip, float speedSmash, bool scoped, bool gripped ) {
		if ( academy && backwardRun ) {
			Scale( 0.75f );
		}
		if ( academy && grip ) {
			Scale( 0.4f );
		}
		if ( speedSmash > 1.0f ) {
			Scale( academy ? 1.7f : speedSmash );
		}
		if ( academy && scoped ) {
			Scale( 0.5f );
		}
		if ( gripped ) {
			Scale( speedSmash > 1.0f ? 0.8f : 0.2f );
		}
	}

	constexpr void Saber( int style, bool backward, bool attack, bool spin, bool transition ) {
		const bool medium = style == 2 || ( academy && ( style == 6 || style == 7 ) );
		if ( attack && backward ) {
			Scale( style == 1 ? 0.75f : medium ? 0.60f : style == 3 ? 0.45f : 1.0f );
		} else if ( spin ) {
			Scale( academy && style == 3 ? 0.3f : 0.5f );
		} else if ( attack ) {
			Scale( medium ? 0.85f : style == 3 ? ( academy ? 0.55f : 0.70f ) : 1.0f );
		} else if ( academy && style == 3 && transition ) {
			// Academy permits strong chains and slows even the linking moves.
			Scale( backward ? 0.4f : 0.6f );
		}
	}
};
} // namespace jkx
