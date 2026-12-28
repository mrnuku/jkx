// Copyright (C) 2026 JKX
#pragma once
#include <string.h>

namespace jkx {
// Both SP WP_ForcePowerAvailable implementations always allow levitation.
// WP_ForcePowerDrain uses the ten-point default for a zero override.
constexpr int LevitationBalance( int energy, int overrideCost = 0 ) {
	const int debit = overrideCost ? overrideCost : 10;
	return energy > debit ? energy - debit : 0;
}

// PM_CheckJump selects a flip just once during Force ascent. The four
// directional flips can keep gaining height, but cannot retrigger a flip.
inline bool CanFlipOnAscent( const char *clip, bool academy ) {
	if ( !strcmp( clip, "BOTH_FLIP_F" ) || !strcmp( clip, "BOTH_FLIP_B" ) || !strcmp( clip, "BOTH_FLIP_R" ) ||
		 !strcmp( clip, "BOTH_FLIP_L" ) ) {
		return false;
	}
	return !academy || ( strcmp( clip, "BOTH_ALORA_FLIP_1" ) && strcmp( clip, "BOTH_ALORA_FLIP_2" ) &&
						 strcmp( clip, "BOTH_ALORA_FLIP_3" ) );
}

// Both retail PM_JumpForDir and ForceJump both prioritize forward/back over strafe.
inline const char *DirectionalJumpClip( int forward, int right, bool charged, bool flip ) {
	if ( forward > 0 ) {
		return flip ? "BOTH_FLIP_F" : ( charged ? "BOTH_FORCEJUMP1" : "BOTH_JUMP1" );
	}
	if ( forward < 0 ) {
		return flip ? "BOTH_FLIP_B" : ( charged ? "BOTH_FORCEJUMPBACK1" : "BOTH_JUMPBACK1" );
	}
	if ( right > 0 ) {
		return flip ? "BOTH_FLIP_R" : ( charged ? "BOTH_FORCEJUMPRIGHT1" : "BOTH_JUMPRIGHT1" );
	}
	if ( right < 0 ) {
		return flip ? "BOTH_FLIP_L" : ( charged ? "BOTH_FORCEJUMPLEFT1" : "BOTH_JUMPLEFT1" );
	}
	return "BOTH_JUMP1";
}
} // namespace jkx
