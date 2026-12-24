#include "../../../Game_local.h"
#include "Datapad.h"
#include "MenuFocus.h"

bool jkxDatapad::ClickJK2( int x, int y, int &selected, int &delta ) {
	return jkx::DatapadActionSP( jkx::DatapadControlSP( false, selected, x, y ), selected, delta );
}
