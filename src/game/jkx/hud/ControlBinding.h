#pragma once

#include "../../../framework/ControlCapture.h"
#include "MenuCondition.h"

namespace jkx {
constexpr int ControlRow( const char *retail ) {
	for ( int i = 0; i < ControlRows; ++i ) {
		if ( MenuEqual( retail, ControlRetail( i ) ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int StepControl( int row, int step ) {
	if ( step == 0 ) {
		return row;
	}
	if ( row < 0 || row >= ControlRows ) {
		return step < 0 ? ControlRows - 1 : 0;
	}
	return ( row + ( step < 0 ? -1 : 1 ) + ControlRows ) % ControlRows;
}

// Campaign Item_Bind_HandleKey greys the other items while waiting.
// The arena handler still owns the next key but leaves their colors alone.
constexpr bool ControlInactive( bool multiplayer, bool capturing, bool selected ) {
	return !multiplayer && capturing && !selected;
}
} // namespace jkx
