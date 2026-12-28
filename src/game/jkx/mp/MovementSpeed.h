// Copyright (C) 2026 JKX
#pragma once
#include "../weapon/SaberMoveData.h"
#include "PrivateDuel.h"

namespace jkx {
// JK2MP PM_WalkMove adds horizontal components separately. A diagonal
// can keep its Speed build-up even below 200 units of vector length.
constexpr bool ResetSpeedSmashJK2MP( float x, float y ) {
	return ( x < 0 ? -x : x ) + ( y < 0 ? -y : y ) < 200.0f;
}

// Weapon animation advances on presentation frames. Retain the movement
// decisions separately so that replay never starts a cut or rewinds a pose.
struct saberSpeedMP_t {
	int	 start		= 0;
	int	 end		= 0;
	bool attack		= false;
	bool spinning	= false;
	bool transition = false;
	saberMoveName_t move	   = LS_NONE;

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

// ClientThink_real stores the Siege-scaled float in an integer basespeed
// before BG_AdjustClientSpeed. A pending invitation has no opponent yet.
constexpr int BaseSpeedMP( int speed, bool siege, float classScale, int opponent, int until, int now ) {
	if ( opponent && DuelCountdownMP( until, now ) ) {
		return 0;
	}
	if ( !siege ) {
		return speed;
	}
	const float scaled = speed * classScale;
	return !( scaled > 0 ) ? 0 : scaled >= 32767 ? 32767 : static_cast<int>( scaled );
}

// Both g_speed defaults are 250. BG_AdjustClientSpeed starts from
// basespeed on every replay, never from a previously scaled result.
struct speedMP_t {
	bool  academy;
	float speed;

	// Both games store the server base as an integer, even though
	// Academy retains fractional speed in subsequent modifiers.
	constexpr explicit speedMP_t( bool isAcademy, int base = 250 )
		: academy( isAcademy ), speed( base < 0		  ? 0
									   : base > 32767 ? 32767
													  : base ) {
	}

	// JK2MP playerState_t::speed is integral, JK3MP stores a float.
	constexpr void Scale( float factor ) {
		speed *= factor;
		if ( !academy ) {
			speed = static_cast<int>( speed );
		}
	}

	constexpr void Force( bool backwardRun, bool grip, float speedSmash, bool scoped, bool gripped, bool rage = false,
						  bool recovering = false ) {
		if ( academy && backwardRun ) {
			Scale( 0.75f );
		}
		if ( academy && grip ) {
			Scale( 0.4f );
		}
		if ( speedSmash > 1.0f ) {
			Scale( academy ? 1.7f : speedSmash );
		}
		// Outcast compounds Speed and Rage. Academy uses an else-if.
		if ( !academy || speedSmash <= 1.0f ) {
			if ( rage ) {
				Scale( 1.3f );
			} else if ( recovering ) {
				Scale( 0.75f );
			}
		}
		if ( academy && scoped ) {
			Scale( 0.5f );
		}
		if ( gripped ) {
			Scale( rage ? 0.9f : speedSmash > 1.0f ? 0.8f : 0.2f );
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
