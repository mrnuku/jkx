// Copyright (C) 2026 JKX
#pragma once

#include "SaberLock.h"

namespace jkx {
// An NPC can continue a dual attack with the off-hand blade in flight,
// but WP_SabersCheckLock needs both participants' primary hilts in hand.
constexpr bool NPCLockReadyJK3MP( bool active, bool flight, int hand, bool crouch, bool specialJump, bool roll ) {
	return active && !flight && !hand && !crouch && !specialJump && !roll;
}

// WP_SabersCheckLock: Academy SP only consults the primary hilt. MP
// also rejects a non-locking second saber while both are lit.
constexpr bool LockHiltsJK3( bool arena, bool droid, bool primary, bool both, bool secondary ) {
	return primary && ( arena ? !both || secondary : !droid );
}

constexpr bool LockTraceJK3MP( float damage, bool reciprocal, float otherDamage, bool body, bool special,
							   bool otherSpecial ) {
	return damage > 1 && ( !reciprocal || otherDamage <= 1 ) && ( body || ( !special && !otherSpecial ) );
}

// CheckSaberDamage gives a superior body defender an extra chance first.
// The ordinary body test is strict, unlike an actual blade clash.
template<class Draw> constexpr bool LockChanceJK3MP( bool body, int offense, int defense, int factor, Draw draw ) {
	if ( !body ) {
		return draw( 20 ) <= factor;
	}
	if ( defense - offense > 1 && draw( 10 ) < factor * 2 ) {
		return true;
	}
	return draw( 20 ) < factor;
}

// The reverse diagonal response enters at the opposite low orientation.
constexpr saberMoveName_t LockDirectionMP( saberMoveName_t lead, saberMoveName_t response, bool wide ) {
	if ( !wide && lead == LS_A_TR2BL && ( response == LS_A_BR2TL || response == LS_PARRY_LR ) ) {
		return LS_A_BL2TR;
	}
	if ( !wide && lead == LS_A_TL2BR && ( response == LS_A_BL2TR || response == LS_PARRY_LL ) ) {
		return LS_A_BR2TL;
	}
	return lead;
}

constexpr saberMoveName_t RandomLockCutMP( int roll ) {
	constexpr saberMoveName_t orientations[] = { LS_A_T2B,	 LS_A_TR2BL, LS_A_TL2BR, LS_A_BR2TL,
												 LS_A_BL2TR, LS_A_R2L,	 LS_A_L2R };
	return orientations[ roll ];
}

// WP_SabersCheckLock2 reverses the two horizontal circle clips in MP.
constexpr saberLockPose_t LockOrientationMP( saberMoveName_t cut, saberLockPose_t pose ) {
	return cut == LS_A_R2L ? LOCK_CCW : cut == LS_A_L2R ? LOCK_CW : pose;
}

constexpr int LockEntryFrame( bool academy, bool arena, bool defender, int frames, float fraction ) {
	if ( !academy && arena ) {
		return frames / 2;
	}
	const float advance = frames * fraction;
	const int	frame	= int( advance );
	return frame + int( academy && !arena && defender && advance > frame );
}
} // namespace jkx
