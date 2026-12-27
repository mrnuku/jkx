#pragma once

#include "../../../framework/ControlCapture.h"
#include "MenuCondition.h"

namespace jkx {
constexpr int ControlRow( const char *retail ) {
	for ( int i = 0; i < ControlSlots; ++i ) {
		if ( MenuEqual( retail, ControlRetail( i ) ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int StepControl( int row, int step, int count = ControlRows ) {
	if ( count <= 0 ) {
		return -1;
	}
	if ( step == 0 ) {
		return row;
	}
	if ( row < 0 || row >= count ) {
		return step < 0 ? count - 1 : 0;
	}
	return ( row + ( step < 0 ? -1 : 1 ) + count ) % count;
}

// Button hit targets remain independent of the selected group's binding list.
constexpr int ControlTab( int focus ) {
	return focus == -1 ? 0 : focus == -6 ? 1 : focus == -7 ? 2 : -1;
}

constexpr int ControlGroups = 3;
constexpr int ControlLimit	= 13;

constexpr int ControlCount( int group, bool academy, bool multiplayer ) {
	if ( group == 0 ) {
		return ControlRows;
	}
	if ( group == 1 ) {
		return academy ? ( multiplayer ? 11 : 8 ) : ( multiplayer ? 8 : 9 );
	}
	return group == 2 ? ( academy ? 13 : 12 ) : 0;
}

// Campaign Item_Bind_HandleKey greys the other items while waiting.
// The arena handler still owns the next key but leaves their colors alone.
constexpr bool ControlInactive( bool multiplayer, bool capturing, bool selected ) {
	return !multiplayer && capturing && !selected;
}
} // namespace jkx
