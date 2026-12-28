// Copyright (C) 2026 JKX
#pragma once

#include "../../combat/HitRegion.h"

namespace jkx {
// Outcast has no PAIN18 sample between 17 and 19. Academy numbers
// the same last reaction 18. PM_PickAnim retries missing samples.
constexpr int LastPainPose( gameTitle_t title ) {
	return title == GAME_JK3 ? 18 : 19;
}

template<class Draw> constexpr int PickPainAnim( gameTitle_t title, hitLoc_t region, Draw &draw ) {
	switch ( region ) {
		case HL_FOOT_RT:
			return 12;
		case HL_LEG_RT:
			return draw( 2 ) ? 13 : 11;
		case HL_LEG_LT:
			return 14;
		case HL_BACK_RT:
			return 7;
		case HL_BACK_LT:
			return 15 + draw( 2 );
		case HL_BACK:
			return draw( 2 ) ? 5 : 1;
		case HL_CHEST_RT:
			return 3;
		case HL_CHEST_LT:
			return 2;
		case HL_WAIST:
		case HL_CHEST:
			// Preserve the conditional random draws for gut, chest and groin.
			if ( !draw( 4 ) ) {
				return 6;
			}
			if ( !draw( 3 ) ) {
				return 8;
			}
			return draw( 2 ) ? LastPainPose( title ) : 17;
		case HL_ARM_RT:
		case HL_HAND_RT:
			return 9;
		case HL_ARM_LT:
		case HL_HAND_LT:
			return 10;
		case HL_HEAD:
			return 4;
		default:
			// Raven intentionally leaves the left foot to the generic picker.
			return -1;
	}
}
}
