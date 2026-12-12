#pragma once

namespace jkx {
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
