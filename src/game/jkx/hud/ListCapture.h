// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Scroll_ListBox_AutoFunc checks the repeat before accelerating and
// issues at most one press per frame, even after a rendering stall.
struct listCapture_t {
	int		 step			= 0;
	int		 lastY			= 0;
	int		 interval		= 0;
	unsigned nextScrollTime = 0;
	unsigned nextAdjustTime = 0;

	constexpr void Begin( int amount, int y, unsigned now ) {
		step		   = amount;
		lastY		   = y;
		interval	   = 500;
		nextScrollTime = now + interval;
		nextAdjustTime = now + 150;
	}

	constexpr bool Repeat( unsigned now ) {
		const bool due = int( now - nextScrollTime ) > 0;
		if ( due ) {
			nextScrollTime = now + interval;
		}
		if ( int( now - nextAdjustTime ) > 0 ) {
			nextAdjustTime = now + 150;
			if ( interval > 20 ) {
				interval -= 40;
			}
		}
		return due;
	}

	constexpr void Drag( int y, int height, int limit, int &first ) {
		if ( y == lastY || height <= 50 ) {
			return;
		}
		lastY			   = y;
		const int position = ( y - 25 ) * limit / ( height - 50 );
		first			   = position < 0 ? 0 : position > limit ? limit : position;
	}
};
}
