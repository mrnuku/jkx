// Copyright (C) 2026 JKX
#pragma once

#include "../MenuCapture.h"
#include "Home.h"

namespace jkx {

// Session-local only. Slot timestamps and input ownership must never survive
// a session reset, even when a covering modal consumed the final release.
struct menuState_t {
	home_t				  campaignMusic{ };
	int					  button  = 0;
	openq4::menuCapture_t capture = openq4::MENU_CAPTURE_NONE;
	idStr				  preview;
	idStr				  checkpoint;
	idDict				  slotStamps;
	idStr				  suggestion;

	void Clear( ) {
		campaignMusic = { };
		button	= 0;
		capture = openq4::MENU_CAPTURE_NONE;
		preview.Clear( );
		checkpoint.Clear( );
		slotStamps.Clear( );
		suggestion.Clear( );
	}
};

} // namespace jkx
