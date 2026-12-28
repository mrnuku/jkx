// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/vehicle/Fighter.h"
#include "../../jk3/vehicle/FighterDeath.h"

namespace jkx {
constexpr int fighterVersionJK3MP = 9;

// FighterNPC checks heavy first. Both releases retain the counterintuitive
// 80% heavy / 60% light ordering, including when a destroyed engine sets both.
constexpr float FighterEngineLimitJK3MP( float maximum, int flags ) {
	return maximum * ( flags & 0x20 ? 0.8f : flags & 2 ? 0.6f : 1.0f );
}

constexpr float FighterFaultScaleJK3MP( float speed, float maximum, bool enabled, bool validGround ) {
	if ( !enabled || validGround || maximum <= 0 ) {
		return 1.0f;
	}
	const float fraction = speed / ( maximum * 0.75f );
	return fraction < 0.25f ? 0.25f : fraction > 1.0f ? 1.0f : fraction;
}

constexpr void FighterDecayJK3MP( float &angle, float &impulse, float modifier, bool pitch ) {
	const float step = impulse * 0.1f * modifier;
	if ( step >= -1.0f && step <= 1.0f ) {
		impulse = 0;
		return;
	}
	angle = FighterNormalizeJK3( angle + step );
	// Reflect a nose-down impulse before it can drive us through vertical.
	if ( pitch && angle > 90.0f && angle - step < 90.0f ) {
		angle	= 90.0f;
		impulse = -impulse;
	}
	impulse -= step;
}

constexpr bool FighterDisabledJK3MP( bool dead, bool shock, bool destructible, int removed ) {
	return dead || shock || ( destructible && ( removed & 0x3c ) == 0x3c );
}

constexpr bool FighterNoYawJK3MP( int number, int removed ) {
	return removed && ( number % 4 == 0 || number % 5 == 0 );
}

constexpr float FighterSpinJK3MP( int number, int removed ) {
	const int left	= removed & 0x0c;
	const int right = removed & 0x30;
	if ( !left && !right ) {
		return 0.0f;
	}
	// Losing wings on both sides always rolls positive. Only losing
	// every panel on the affected side(s) doubles the rate.
	const bool	complete = ( !left || left == 0x0c ) && ( !right || right == 0x30 );
	const float rate	 = complete ? 4.0f : 2.0f;
	return ( left ? rate : -rate ) * ( FighterNoYawJK3MP( number, removed ) ? 4.0f : 1.0f );
}

constexpr float FighterWingsJK3MP( int flags ) {
	const float right = flags & 0x40 ? 50.0f : flags & 4 ? 12.5f : 0.0f;
	const float left  = flags & 0x80 ? 50.0f : flags & 8 ? 12.5f : 0.0f;
	return right - left;
}

constexpr float FighterNoseRateJK3MP( int flags ) {
	return flags & 0x10 ? 50.0f : flags & 1 ? 20.0f : 0.0f;
}

// Both release and OpenJK CGAME scale bounceDir instead of pushDir
// for craft-to-craft hits. Opposing speeds can cancel the predicted
// turn entirely. The server still uses the original direction.
constexpr float FighterBounceDirectionJK3MP( float speed, float other, bool server ) {
	return server ? 1.0f : ( speed + other ) * 0.5f;
}

constexpr float FighterPushJK3MP( float speed, float other, float mass, bool ship, bool struck, bool server ) {
	if ( mass <= 0 || ( ship && !server ) ) {
		return 0.0f;
	}
	return ship ? ( speed + other ) * 0.5f * ( speed * 0.5f / mass ) * ( struck ? 1.0f : 0.1f ) : speed * 0.25f / mass;
}

constexpr float FighterBounceJK3MP( float mass, float strength, float delta, bool ship ) {
	const float divider = mass / 400.0f * ( ship ? 4.0f : 1.0f );
	const float turn	= strength * delta;
	return ( turn > 45.0f ? 45.0f : turn < -45.0f ? -45.0f : turn ) / ( divider < 0.5f ? 0.5f : divider );
}

// BG_FighterUpdate establishes gravity before either pilot code path can
// return early. An empty craft may specify its own gravity.
constexpr int FighterInitialGravityJK3MP( bool occupied, int profile, int world ) {
	return occupied ? 0 : profile ? profile : world;
}

// A suspended fighter drops on its first release. No strafe time accrues
// until the drop ends. Reuse the ground hover bit and rider animation
// start word without truncating absolute times or signed strafe history.
struct fighterTimingMP_t {
	int	 value;
	bool dropping;

	constexpr int DropUntil( ) const {
		return dropping ? value : 0;
	}

	constexpr int Strafe( ) const {
		return dropping ? 0 : value;
	}
};

constexpr fighterTimingMP_t FighterTimingJK3MP( int now, int drop, int strafe ) {
	return FighterDroppingJK3( now, drop ) ? fighterTimingMP_t{ drop, true } : fighterTimingMP_t{ strafe, false };
}
} // namespace jkx
