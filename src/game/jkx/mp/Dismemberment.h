// Copyright (C) 2026 JKX
#pragma once

#include "../combat/HitRegion.h"

namespace jkx {

constexpr bool DismemberMP( bool academy, int setting, int roll, int damage ) {
	return setting > 0 && roll <= setting && damage >= ( academy ? 5 : 20 );
}

constexpr bool ShowLimbMP( int setting, hitLoc_t part ) {
	return setting > 0 && ( setting >= 2 || ( part != HL_HEAD && part != HL_WAIST ) );
}

// G_GetHitQuad uses the horizontal direction from the eye. A high
// glancing blow can sever an arm, while a central one takes the head.
constexpr hitLoc_t HitQuadMP( float height, float right ) {
	const float side = height > 0 ? 0.3f : 0.1f;
	return height <= -20   ? ( right >= 0 ? HL_LEG_RT : HL_LEG_LT )
		   : right > side  ? HL_ARM_RT
		   : right < -side ? HL_ARM_LT
						   : HL_HEAD;
}

constexpr hitLoc_t LimbLocationMP( bool academy, hitLoc_t hit, float height, float right ) {
	switch ( hit ) {
		case HL_FOOT_RT:
		case HL_LEG_RT:
			return HL_LEG_RT;
		case HL_FOOT_LT:
		case HL_LEG_LT:
			// Outcast G_CheckForDismemberment falls through to the waist.
			return academy ? HL_LEG_LT : HL_WAIST;
		case HL_WAIST:
			return HL_WAIST;
		case HL_ARM_RT:
			return HL_ARM_RT;
		case HL_HAND_RT:
			return academy ? HL_HAND_RT : HL_ARM_RT;
		case HL_ARM_LT:
		case HL_HAND_LT:
			return HL_ARM_LT;
		case HL_HEAD:
			if ( academy ) {
				return HL_HEAD;
			}
			// Outcast's head case also reaches the quadrant fallback.
			break;
		default:
			break;
	}
	return HitQuadMP( height, right );
}

} // namespace jkx
