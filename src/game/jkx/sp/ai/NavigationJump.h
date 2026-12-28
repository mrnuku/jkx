// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// NPC_TryJump consumes the retry window even when a target is airborne
// or the initial point has no floor. Backing up retries the same request.
constexpr int JumpCheckMaxJK3( bool entity ) {
	return entity ? 3000 : 2000;
}

constexpr bool JumpInRangeJK3( float horizontal, float rise, bool entity, bool rocket, bool howler = false ) {
	return horizontal <= ( howler	? 400
						   : rocket ? 1200
									: 750 ) &&
		   rise >= ( howler	  ? -256
					 : rocket ? -1000
					 : entity ? -400
							  : -450 );
}

constexpr bool ForceJumpRangeJK3( float horizontal, float rise ) {
	return rise != 0 || horizontal > 128;
}

constexpr int JumpSideJK3( int side ) {
	return ( side + 1 ) & 7;
}

constexpr int JumpOffsetXJK3( int side ) {
	return side == 2 || side == 6 ? 0 : side > 2 && side < 6 ? -1 : 1;
}

constexpr int JumpOffsetYJK3( int side ) {
	return side == 0 || side == 4 ? 0 : side < 4 ? 1 : -1;
}

constexpr bool JumpLandedSP( bool grounded, bool pushed ) {
	return grounded && !pushed;
}

// NPC_Jump alternates lower and higher speeds around the clamped
// distance. Gravity is added separately after calculating travel time.
struct jumpArcJK3_t {
	float initial;
	float speed;
	int	  below = 0;
	int	  above = 0;
	bool  low	= false;
	bool  high	= false;

	explicit constexpr jumpArcJK3_t( float distance )
		: initial( distance < 30	? 30
				   : distance > 500 ? 500
									: distance ),
		  speed( initial ) {
	}

	constexpr bool Next( int hits ) {
		if ( hits >= 10 ) {
			return false;
		}
		if ( ( hits & 1 ) && !low ) {
			speed = initial - 50 * ++below;
		} else if ( !high ) {
			speed = initial + 50 * ++above;
		} else {
			return false;
		}
		if ( speed > 500 ) {
			speed = 500;
			high  = true;
		} else if ( speed < 30 ) {
			speed = 30;
			low	  = true;
		}
		return true;
	}
};
} // namespace jkx
