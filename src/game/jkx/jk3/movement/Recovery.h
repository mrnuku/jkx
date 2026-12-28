// Copyright (C) 2026 JKX
#pragma once
#include <string.h>

namespace jkx {
struct rollCommandJK3_t {
	int	 forward;
	int	 right;
	bool active;
};

// PM_CmdForRoll reads the torso timer for longitudinal motion and the
// legs for sideways rolls. PM_AnimLength includes the last frame.
inline rollCommandJK3_t CmdForRollJK3( const char *clip, int legs, int torso, int length ) {
	if ( legs <= 0 ) {
		return { };
	}
	if ( !strcmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) {
		return { legs < 3050 && legs > 550 ? -64 : 0, 0, true };
	}
	const bool front = !strcmp( clip, "BOTH_GETUP_FROLL_F" ) || !strcmp( clip, "BOTH_GETUP_FROLL_B" ) ||
					   !strcmp( clip, "BOTH_GETUP_FROLL_L" ) || !strcmp( clip, "BOTH_GETUP_FROLL_R" );
	if ( !front && strcmp( clip, "BOTH_GETUP_BROLL_F" ) && strcmp( clip, "BOTH_GETUP_BROLL_B" ) &&
		 strcmp( clip, "BOTH_GETUP_BROLL_L" ) && strcmp( clip, "BOTH_GETUP_BROLL_R" ) ) {
		return { };
	}
	const int elapsed = length - torso;
	switch ( clip[ 17 ] ) {
		case 'L':
		case 'R':
			return { 0, front && legs <= 250 ? 0 : clip[ 17 ] == 'R' ? 48 : -48, true };
		case 'B':
			return { torso > ( front ? 100 : 250 ) && elapsed >= ( front ? 200 : 350 ) ? -64 : 0, 0, true };
		case 'F':
			return { ( front ? torso > 100 : torso > 550 && elapsed >= 150 ) ? 64 : 0, 0, true };
		default:
			return { };
	}
}
} // namespace jkx
