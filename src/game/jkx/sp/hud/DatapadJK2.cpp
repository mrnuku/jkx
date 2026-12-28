// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Datapad.h"
#include "MenuFocus.h"

bool jkxDatapad::ClickJK2( int x, int y, int &selected, int &delta ) {
	return jkx::DatapadActionSP( jkx::datapadLayout_t( false, selected ).Hit( x, y ), selected, delta );
}
