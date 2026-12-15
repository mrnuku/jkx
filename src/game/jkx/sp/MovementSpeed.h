#pragma once

namespace jkx {
// CL_KeyMove uses 64 for walking and 127 for running. Q4 sends a run button instead.
inline float CampaignMoveSpeed( int speed, bool running ) {
	return running ? float( speed ) : speed * ( 64.0f / 127.0f );
}

// Both SP versions of PM_AirMove ignore the return value of PM_CmdScale.
inline float AirWishSpeed( float commandLength, bool running, bool reversing ) {
	return commandLength * ( running ? 1.0f : 64.0f / 127.0f ) * ( reversing ? 1.35f : 1.0f );
}

constexpr float groundAccelerate = 12.0f;
constexpr float airAccelerate	 = 4.0f;

// Raven g_active.cpp ClientAlterSpeed. Player speed is integral before the next modifier.
inline int ClientAlterSpeed( int style, bool saberAttack, bool spinning, bool saberInput, bool backward, bool running,
							 bool grounded, bool leaping = false, float saberMoveSpeed = 1.0f ) {
	int speed = 250;
	const bool medium = style == 2 || style == 6 || style == 7;
	if ( saberAttack && backward ) {
		if ( style == 1 || medium || style == 3 ) {
			speed = static_cast<int>( speed * ( style == 1 ? 0.75f : medium ? 0.60f : 0.45f ) );
		}
		speed = static_cast<int>( speed * saberMoveSpeed );
	} else if ( !leaping && spinning ) {
		speed = static_cast<int>( ( speed / 2 ) * saberMoveSpeed );
	} else if ( !leaping && saberInput ) {
		if ( medium || style == 3 ) {
			speed = static_cast<int>( speed * ( medium ? 0.85f : 0.70f ) );
		}
		speed = static_cast<int>( speed * saberMoveSpeed );
	}
	if ( backward && running && grounded ) {
		speed = static_cast<int>( speed * 0.75f );
	}
	return speed;
}
} // namespace jkx
