// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/hud/MenuTransition.h"

namespace jkx {
// RB_SetGL2D advances ui.shader's 32-frame animMap at eight frames per
// second on the renderer clock, even when the campaign simulation stops.
constexpr int MissionPlanetFrameJK3SP( unsigned int milliseconds ) {
	return ( milliseconds / 125 ) % 32;
}

// Script_Transition2 uses the current item rectangle. Back hides a planet
// without rewinding it, and Item_Paint still advances hidden transitions.
struct planetMotionJK3SP_t {
	menuTransition_t items[ 5 ];
	int				 active = -1;

	constexpr float Paint( int now, int selected ) {
		if ( selected != active ) {
			active = selected;
			if ( active >= 0 ) {
				// Reissuing the same target divides the remaining distance
				// into fifteen new steps, keeping the item's next paint time.
				items[ active ].target = items[ active ].value;
			}
		}
		for ( int i = 0; i < 5; ++i ) {
			if ( i == active || items[ i ].target == 1 ) {
				items[ i ].Paint( now, 1, 10, 15 );
			}
		}
		return active < 0 ? 0 : items[ active ].value;
	}
};
}
