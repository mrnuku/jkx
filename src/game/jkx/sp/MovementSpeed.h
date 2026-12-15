#pragma once

namespace jkx {
// CL_KeyMove uses 64 for walking and 127 for running. Q4 sends a run button instead.
inline float CampaignMoveSpeed( int speed, bool running ) {
	return running ? float( speed ) : speed * ( 64.0f / 127.0f );
}

// Both SP versions of PM_AirMove ignore the return value of PM_CmdScale.
inline float AirWishSpeed( float commandLength, bool running, bool reversing ) {
	return CampaignMoveSpeed( 127, running ) * ( commandLength / 127.0f ) * ( reversing ? 1.35f : 1.0f );
}

constexpr float groundAccelerate = 12.0f;
constexpr float airAccelerate	 = 4.0f;

// Raven g_active.cpp ClientAlterSpeed. Player speed is integral before the next modifier.
inline int ClientAlterSpeed( int style, bool saberAttack, bool spinning, bool saberInput, bool backward, bool running,
							 bool grounded ) {
	int speed = 250;
	if ( saberAttack && backward ) {
		speed = static_cast<int>( speed * ( style == 1 ? 0.75f : style == 2 ? 0.60f : 0.45f ) );
	} else if ( spinning ) {
		speed /= 2;
	} else if ( saberInput && ( style == 2 || style == 3 ) ) {
		speed = static_cast<int>( speed * ( style == 2 ? 0.85f : 0.70f ) );
	}
	if ( backward && running && grounded ) {
		speed = static_cast<int>( speed * 0.75f );
	}
	return speed;
}
} // namespace jkx
