// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both arena ingame_leave pages show grpMenu first. Each choice swaps
// it for one named prompt followed by that prompt's Yes and No buttons.
enum class leaveAction_t {
	NONE,
	CONFIRM,
	BACK,
	DISCONNECT,
	RESTART,
	QUIT
};

constexpr bool LeaveVisible( int row, int phase ) {
	return phase >= 1 && phase <= 4 && row >= ( phase - 1 ) * 3 && row < phase * 3;
}

constexpr bool LeaveEnabled( int row, int phase, bool localHost ) {
	if ( !LeaveVisible( row, phase ) || ( phase > 1 && row % 3 == 0 ) ) {
		return false;
	}
	// cl_currentServerAddress enables Restart for Localhost only. Keep
	// the choice visible and recheck authority before dispatching Yes.
	return localHost || ( row != 1 && row != 7 );
}

constexpr leaveAction_t LeaveAction( int row, int phase, bool localHost ) {
	if ( !LeaveEnabled( row, phase, localHost ) ) {
		return leaveAction_t::NONE;
	}
	if ( phase == 1 ) {
		return leaveAction_t::CONFIRM;
	}
	if ( row % 3 == 2 ) {
		return leaveAction_t::BACK;
	}
	return phase == 2 ? leaveAction_t::DISCONNECT : phase == 3 ? leaveAction_t::RESTART : leaveAction_t::QUIT;
}

constexpr int StepLeave( int row, int step, int phase, bool localHost ) {
	if ( !step || phase < 1 || phase > 4 ) {
		return LeaveEnabled( row, phase, localHost ) ? row : -1;
	}
	const int first = ( phase - 1 ) * 3;
	int		  index = LeaveVisible( row, phase ) ? row - first : step < 0 ? 0 : 2;
	for ( int i = 0; i < 3; ++i ) {
		index = ( index + ( step < 0 ? 2 : 1 ) ) % 3;
		if ( LeaveEnabled( first + index, phase, localHost ) ) {
			return first + index;
		}
	}
	return -1;
}
} // namespace jkx
