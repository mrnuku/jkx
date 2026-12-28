// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include <string.h>

namespace jkx {
enum hitLoc_t : int {
	HL_NONE,
	HL_FOOT_RT,
	HL_FOOT_LT,
	HL_LEG_RT,
	HL_LEG_LT,
	HL_WAIST,
	HL_BACK_RT,
	HL_BACK_LT,
	HL_BACK,
	HL_CHEST_RT,
	HL_CHEST_LT,
	HL_CHEST,
	HL_ARM_RT,
	HL_ARM_LT,
	HL_HAND_RT,
	HL_HAND_LT,
	HL_HEAD,
	HL_GENERIC1,
	HL_GENERIC2
};

// G_GetHitLocFromSurfName excludes these classes even when the mesh
// contains familiar joint names. The Imperial probe has a cranium too.
inline bool UsesPosedHitLocation( gameVariant_t variant, const char *npcClass ) {
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP ) {
		return false;
	}
	if ( variant == gameVariant_t::JK2SP && !strcmp( npcClass, "seeker" ) ) {
		return false;
	}
	return strcmp( npcClass, "r2d2" ) && strcmp( npcClass, "r5d2" ) && strcmp( npcClass, "gonk" ) &&
		   strcmp( npcClass, "mouse" ) && strcmp( npcClass, "mouse_actor" ) && strcmp( npcClass, "mouse_droid" ) &&
		   strcmp( npcClass, "sentry" ) && strcmp( npcClass, "interrogator" ) && strcmp( npcClass, "probe" );
}

// G_GetHitLocation partitions the normalized impact direction into a 5x5x5
// grid. Keep Raven's strict comparisons, including the unsuffixed thresholds.
constexpr int HitAxisIndex( float dot ) {
	return dot > .666 ? 4 : dot > .333 ? 3 : dot > -.333 ? 2 : dot > -.666 ? 1 : 0;
}

constexpr hitLoc_t PositionalHitLocation( gameVariant_t variant, float udot, float fdot, float rdot ) {
	if ( variant == gameVariant_t::NONE ) {
		return HL_NONE;
	}
	const int vertical = udot > .800 ? 4 : udot > .400 ? 3 : udot > -.333 ? 2 : udot > -.666 ? 1 : 0;
	const int forward  = HitAxisIndex( fdot );
	const int lateral  = HitAxisIndex( rdot );
	const int hitLoc   = vertical * 25 + forward * 5 + lateral;
	if ( hitLoc <= 10 ) {
		return rdot > 0 ? HL_FOOT_RT : HL_FOOT_LT;
	}
	if ( hitLoc <= 50 ) {
		return rdot > 0 ? HL_LEG_RT : HL_LEG_LT;
	}
	if ( hitLoc == 56 || hitLoc == 60 || hitLoc == 61 || hitLoc == 65 || hitLoc == 66 || hitLoc == 70 ) {
		return rdot > 0 ? HL_HAND_RT : HL_HAND_LT;
	}
	if ( hitLoc == 83 || hitLoc == 87 || hitLoc == 88 || hitLoc == 92 || hitLoc == 93 || hitLoc == 97 ) {
		return rdot > 0 ? HL_ARM_RT : HL_ARM_LT;
	}
	if ( ( hitLoc >= 107 && hitLoc <= 109 ) || ( hitLoc >= 112 && hitLoc <= 114 ) ||
		 ( hitLoc >= 117 && hitLoc <= 119 ) ) {
		return HL_HEAD;
	}
	if ( udot < 0.3 ) {
		return HL_WAIST;
	}
	if ( fdot < 0 ) {
		return rdot > 0.4 ? HL_BACK_RT : rdot < -0.4 ? HL_BACK_LT : HL_BACK;
	}
	if ( rdot > 0.3 ) {
		return HL_CHEST_RT;
	}
	if ( rdot < -0.3 ) {
		return HL_CHEST_LT;
	}
	// Both MP releases retest fdot < 0 inside the front branch. Center
	// chest falls through to HL_NONE there, even on a valid contact.
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ? HL_NONE : HL_CHEST;
}

// Converted humanoids keep the original GLA joint names. Auxiliary joints
// (including facial bones and equipment tags) inherit a recognized parent.
inline hitLoc_t JointHitLocation( const char *name ) {
	if ( !name || !name[ 0 ] ) {
		return HL_NONE;
	}
	if ( !strcmp( name, "cranium" ) || !strcmp( name, "cervical" ) || !strcmp( name, "head" ) ) {
		return HL_HEAD;
	}
	if ( !strcmp( name, "pelvis" ) || !strcmp( name, "lower_lumbar" ) || !strcmp( name, "hips" ) ) {
		return HL_WAIST;
	}
	if ( !strcmp( name, "thoracic" ) || !strcmp( name, "upper_lumbar" ) || !strcmp( name, "torso" ) ) {
		return HL_CHEST;
	}
	const bool right = name[ 0 ] == 'r';
	if ( !right && name[ 0 ] != 'l' ) {
		return HL_NONE;
	}
	const char *part = name + 1;
	if ( !strcmp( part, "hand" ) || ( part[ 0 ] == '_' && part[ 1 ] == 'd' ) || !strcmp( part, "hang_tag_bone" ) ||
		 !strcmp( part, "_hand" ) ) {
		return right ? HL_HAND_RT : HL_HAND_LT;
	}
	if ( !strcmp( part, "talus" ) || !strcmp( part, "tarsal" ) || !strcmp( part, "_foot" ) ) {
		return right ? HL_FOOT_RT : HL_FOOT_LT;
	}
	if ( !strcmp( part, "femur" ) || !strcmp( part, "femurYZ" ) || !strcmp( part, "femurX" ) ||
		 !strcmp( part, "tibia" ) || !strcmp( part, "_leg" ) ) {
		return right ? HL_LEG_RT : HL_LEG_LT;
	}
	if ( !strcmp( part, "humerus" ) || !strcmp( part, "humerusX" ) || !strcmp( part, "radius" ) ||
		 !strcmp( part, "radiusX" ) || !strcmp( part, "_arm" ) ) {
		return right ? HL_ARM_RT : HL_ARM_LT;
	}
	if ( !strcmp( part, "clavical" ) ) {
		return right ? HL_CHEST_RT : HL_CHEST_LT;
	}
	return HL_NONE;
}
} // namespace jkx
