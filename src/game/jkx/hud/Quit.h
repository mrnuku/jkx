// Copyright (C) 2026 JKX
#pragma once

#include "../mp/hud/Leave.h"

namespace jkx {
// Reserve the first twelve focus IDs for the pause toolbar, including
// Academy's three alternate Siege actions.
constexpr int QuitFirst = 12;

constexpr bool QuitVisible( int row, int phase ) {
	if ( phase != 1 && phase != 2 && phase != 4 ) {
		return false;
	}
	// The title persists. Each confirmation replaces the two choices
	// with a decorative copy of the selected caption and its own No/Yes.
	return row == 8 || ( phase == 1 && ( row == 0 || row == 1 ) ) ||
		   ( phase == 2 && ( row == 2 || row == 3 || row == 6 ) ) ||
		   ( phase == 4 && ( row == 4 || row == 5 || row == 7 ) );
}

constexpr leaveAction_t QuitAction( int row, int phase ) {
	if ( !QuitVisible( row, phase ) || row >= 6 ) {
		return leaveAction_t::NONE;
	}
	if ( phase == 1 ) {
		return leaveAction_t::CONFIRM;
	}
	if ( row == 2 || row == 4 ) {
		return leaveAction_t::BACK;
	}
	return row == 3 ? leaveAction_t::DISCONNECT : leaveAction_t::QUIT;
}

constexpr int QuitPhase( int row, bool multiplayer ) {
	return multiplayer ? row + 2 : row == 0 ? 2 : 4;
}

constexpr int QuitCancel( int phase, bool multiplayer ) {
	return multiplayer ? ( phase - 1 ) * 3 + 2 : phase == 2 ? 2 : 4;
}
}
