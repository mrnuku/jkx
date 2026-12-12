#include "../../../Game_local.h"
#include "Datapad.h"

bool jkxDatapad::ClickJK2( int x, int y, int &selected, int &delta ) {
	if ( y >= 376 && y <= 410 ) {
		if ( x >= 130 && x <= 225 ) {
			selected = 0;
		} else if ( x >= 417 && x <= 512 ) {
			return true;
		} else if ( x >= 265 && x <= 297 ) {
			delta = -1;
		} else if ( x >= 344 && x <= 376 ) {
			delta = 1;
		}
	} else if ( y >= 416 && y <= 451 ) {
		if ( x >= 130 && x <= 225 ) {
			selected = 1;
		} else if ( x >= 274 && x <= 369 ) {
			selected = 2;
		} else if ( x >= 417 && x <= 512 ) {
			selected = 3;
		}
	}
	return false;
}
