/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/
// JKX adaptations: Copyright (C) 2026 JKX
// Adapted from Outcast SP wp_saber.h and bg_panimate.cpp.
#pragma once
#include "SaberSweep.h"
#include "../GameVariant.h"

namespace jkx {
enum saberMoveName_t {
	LS_NONE,
	LS_READY,
	LS_DRAW,
	LS_PUTAWAY,
	LS_A_TL2BR,
	LS_A_L2R,
	LS_A_BL2TR,
	LS_A_BR2TL,
	LS_A_R2L,
	LS_A_TR2BL,
	LS_A_T2B,
	LS_A_BACKSTAB,
	LS_A_BACK,
	LS_A_BACK_CR,
	LS_A_LUNGE,
	LS_A_JUMP_T__B_,
	LS_A_FLIP_STAB,
	LS_A_FLIP_SLASH,
	LS_S_TL2BR,
	LS_S_L2R,
	LS_S_BL2TR,
	LS_S_BR2TL,
	LS_S_R2L,
	LS_S_TR2BL,
	LS_S_T2B,
	LS_R_TL2BR,
	LS_R_L2R,
	LS_R_BL2TR,
	LS_R_BR2TL,
	LS_R_R2L,
	LS_R_TR2BL,
	LS_R_T2B,
	LS_T1_BR__R,
	LS_T1_BR_TR,
	LS_T1_BR_T_,
	LS_T1_BR_TL,
	LS_T1_BR__L,
	LS_T1_BR_BL,
	LS_T1__R_BR,
	LS_T1__R_TR,
	LS_T1__R_T_,
	LS_T1__R_TL,
	LS_T1__R__L,
	LS_T1__R_BL,
	LS_T1_TR_BR,
	LS_T1_TR__R,
	LS_T1_TR_T_,
	LS_T1_TR_TL,
	LS_T1_TR__L,
	LS_T1_TR_BL,
	LS_T1_T__BR,
	LS_T1_T___R,
	LS_T1_T__TR,
	LS_T1_T__TL,
	LS_T1_T___L,
	LS_T1_T__BL,
	LS_T1_TL_BR,
	LS_T1_TL__R,
	LS_T1_TL_TR,
	LS_T1_TL_T_,
	LS_T1_TL__L,
	LS_T1_TL_BL,
	LS_T1__L_BR,
	LS_T1__L__R,
	LS_T1__L_TR,
	LS_T1__L_T_,
	LS_T1__L_TL,
	LS_T1__L_BL,
	LS_T1_BL_BR,
	LS_T1_BL__R,
	LS_T1_BL_TR,
	LS_T1_BL_T_,
	LS_T1_BL_TL,
	LS_T1_BL__L,
	LS_B1_BR,
	LS_B1__R,
	LS_B1_TR,
	LS_B1_T_,
	LS_B1_TL,
	LS_B1__L,
	LS_B1_BL,
	LS_D1_BR,
	LS_D1__R,
	LS_D1_TR,
	LS_D1_T_,
	LS_D1_TL,
	LS_D1__L,
	LS_D1_BL,
	LS_D1_B_,
	LS_V1_BR,
	LS_V1__R,
	LS_V1_TR,
	LS_V1_T_,
	LS_V1_TL,
	LS_V1__L,
	LS_V1_BL,
	LS_V1_B_,
	LS_H1_T_,
	LS_H1_TR,
	LS_H1_TL,
	LS_H1_BR,
	LS_H1_B_,
	LS_H1_BL,
	LS_K1_T_,
	LS_K1_TR,
	LS_K1_TL,
	LS_K1_BR,
	LS_K1_BL,
	LS_PARRY_UP,
	LS_PARRY_UR,
	LS_PARRY_UL,
	LS_PARRY_LR,
	LS_PARRY_LL,
	LS_REFLECT_UP,
	LS_REFLECT_UR,
	LS_REFLECT_UL,
	LS_REFLECT_LR,
	LS_REFLECT_LL,
	// Keep every Outcast identity stable. MP admits Academy additions individually.
	LS_JUMPATTACK_CART_LEFT,
	LS_JUMPATTACK_ARIAL_RIGHT,
	LS_LEAP_ATTACK,
	LS_ROLL_STAB,
	LS_JUMPATTACK_DUAL,
	LS_JUMPATTACK_ARIAL_LEFT,
	LS_JUMPATTACK_CART_RIGHT,
	LS_JUMPATTACK_STAFF_LEFT,
	LS_JUMPATTACK_STAFF_RIGHT,
	LS_BUTTERFLY_LEFT,
	LS_BUTTERFLY_RIGHT,
	LS_A_BACKFLIP_ATK,
	LS_SPINATTACK_DUAL,
	LS_SPINATTACK,
	LS_SWOOP_ATTACK_RIGHT,
	LS_SWOOP_ATTACK_LEFT,
	LS_TAUNTAUN_ATTACK_RIGHT,
	LS_TAUNTAUN_ATTACK_LEFT,
	LS_KICK_F,
	LS_KICK_B,
	LS_KICK_R,
	LS_KICK_L,
	LS_KICK_S,
	LS_KICK_BF,
	LS_KICK_RL,
	LS_KICK_F_AIR,
	LS_KICK_B_AIR,
	LS_KICK_R_AIR,
	LS_KICK_L_AIR,
	LS_STABDOWN,
	LS_STABDOWN_STAFF,
	LS_STABDOWN_DUAL,
	LS_DUAL_SPIN_PROTECT,
	LS_STAFF_SOULCAL,
	LS_A1_SPECIAL,
	LS_A2_SPECIAL,
	LS_A3_SPECIAL,
	LS_UPSIDE_DOWN_ATTACK,
	LS_PULL_ATTACK_STAB,
	LS_PULL_ATTACK_SWING,
	LS_SPINATTACK_ALORA,
	LS_DUAL_FB,
	LS_DUAL_LR,
	LS_HILT_BASH,
	LS_MOVE_MAX
};

enum saberMoveFlags_t {
	AFLAG_IDLE,
	AFLAG_ACTIVE,
	AFLAG_WAIT,
	AFLAG_FINISH
};

enum saberBlocking_t {
	BLK_NO,
	BLK_TIGHT,
	BLK_WIDE
};

struct saberMoveData_t {
	const char		*name;
	const char		*anim;
	saberQuadrant_t	 startQuad;
	saberQuadrant_t	 endQuad;
	saberMoveFlags_t flags;
	int				 blendTime;
	saberBlocking_t	 blocking;
	saberMoveName_t	 chainIdle;
	saberMoveName_t	 chainAttack;
	int				 trailLength;
};

extern const saberMoveData_t saberMoveData[ LS_MOVE_MAX ];

// The arena loader reads noBackAttack and noPullAttack, but only
// campaign attack selection consumes those two flags.
constexpr const char *HiltAttackRestrictionJK3( saberMoveName_t move, bool multiplayer ) {
	if ( !multiplayer && ( move == LS_A_BACKSTAB || move == LS_A_BACK || move == LS_A_BACK_CR ) ) {
		return "noBackAttack";
	}
	if ( !multiplayer && ( move == LS_PULL_ATTACK_STAB || move == LS_PULL_ATTACK_SWING ) ) {
		return "noPullAttack";
	}
	if ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) {
		return "noKicks";
	}
	if ( move >= LS_STABDOWN && move <= LS_STABDOWN_DUAL ) {
		return "noStabDown";
	}
	if ( move == LS_DUAL_LR || move == LS_DUAL_FB ) {
		return "noMirrorAttacks";
	}
	if ( move == LS_JUMPATTACK_CART_LEFT || move == LS_JUMPATTACK_CART_RIGHT || move == LS_JUMPATTACK_ARIAL_RIGHT ||
		 move == LS_JUMPATTACK_ARIAL_LEFT ) {
		return "noCartwheels";
	}
	return move == LS_ROLL_STAB ? "noRollStab" : nullptr;
}

// BG_SaberStartTransAnim scales BOTH_A1_T__B_ through BOTH_ROLL_STAB.
// The shared move table places the aerials and mounted cuts between
// qualifying moves, but their Academy animations are outside that range.
constexpr bool HiltTimedMoveJK3( saberMoveName_t move ) {
	return ( move >= LS_A_TL2BR && move <= LS_REFLECT_LL ) || move == LS_LEAP_ATTACK || move == LS_ROLL_STAB ||
		   move == LS_JUMPATTACK_DUAL || ( move >= LS_A_BACKFLIP_ATK && move <= LS_SPINATTACK ) ||
		   ( move >= LS_KICK_F && move <= LS_PULL_ATTACK_SWING );
}

// PM_AttackForEnemyPos selects a lateral cut before correcting for elevation.
inline saberMoveName_t FrontalSaberCut( float side, float height, saberMoveName_t centered ) {
	if ( side > 0.35f || side < -0.35f ) {
		return side > 0 ? LS_A_L2R : LS_A_R2L;
	}
	if ( side > 0.15f || side < -0.15f ) {
		if ( height > 0.5f ) {
			return side > 0 ? LS_A_BL2TR : LS_A_BR2TL;
		}
		return side > 0 ? LS_A_TR2BL : LS_A_TL2BR;
	}
	return centered;
}

// PM_SaberBounceForAttack shares the bottom-right recoil for cuts starting below.
inline saberMoveName_t SaberBounceForAttack( saberQuadrant_t start ) {
	if ( start == SABER_B ) {
		return LS_B1_BR;
	}
	if ( start < SABER_BR || start > SABER_BL ) {
		return LS_NONE;
	}
	return static_cast<saberMoveName_t>( LS_B1_BR + start );
}

inline bool SaberInBrokenParry( saberMoveName_t move ) {
	return move >= LS_V1_BR && move <= LS_H1_BL;
}

// WP_GetSaberDeflectionAngle resolves glancing contact in the attacker's yaw frame.
inline saberMoveName_t DeflectionMove( float right, float up ) {
	if ( right > 0.25f ) {
		return up > 0.25f ? LS_D1_TR : ( up < -0.25f ? LS_D1_BR : LS_D1__R );
	}
	if ( right < -0.25f ) {
		return up > 0.25f ? LS_D1_TL : ( up < -0.25f ? LS_D1_BL : LS_D1__L );
	}
	if ( up > 0.25f ) {
		return LS_D1_T_;
	}
	if ( up < -0.25f ) {
		return LS_D1_B_;
	}
	return right > 0.0f ? LS_D1_TR : ( right < 0.0f ? LS_D1_TL : LS_D1_T_ );
}

// irand uses a signed multiply and arithmetic shift, even for inverted skill ranges.
inline int GuardSkillDraw( int sample, int bound ) {
	const long long product = static_cast<long long>( sample ) * bound;
	return product < 0 ? -static_cast<int>( ( -product + 32767 ) / 32768 ) : static_cast<int>( product / 32768 );
}

// WP_SaberDamageTrace resolves a weak attack against active defense in two draws.
// A broken guard can still stop the attacker's blade.
template<class Draw>
inline bool WeakGuardBreak( float dot, int power, int defense, int offense, bool &follow, Draw draw ) {
	follow = false;
	if ( dot <= -0.25f || dot >= 0.25f ) {
		return false;
	}
	// Retail consumes the draw even for a nonpositive upper bound. Such a
	// draw cannot pass the strict positive test.
	const int margin = power - defense;
	if ( draw( margin + 1 ) <= 0 ) {
		return false;
	}
	const int count = offense - defense + 1;
	follow			= draw( count ) != 0;
	return true;
}

inline bool SaberInTransitionAny( saberMoveName_t cut, bool academy = false ) {
	// PM_SaberInTransitionAny includes only LS_R_TL2BR from the return family in Outcast SP.
	return ( cut >= LS_S_TL2BR && cut <= LS_S_T2B ) ||
		   ( cut >= LS_R_TL2BR && cut <= ( academy ? LS_R_T2B : LS_R_TL2BR ) ) ||
		   ( cut >= LS_T1_BR__R && cut <= LS_T1_BL__L );
}

// PM_CheckJump accepts ordinary cuts and PM_SaberInTransitionAny in their first 500 ms.
inline bool CanStartJumpAttack( saberMoveName_t move, int elapsed, bool academy = false ) {
	return elapsed >= 0 && elapsed < 500 &&
		   ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || SaberInTransitionAny( move, academy ) );
}

inline bool AttackingAtClash( saberMoveName_t cut, int power, bool special, bool academy = false ) {
	return ( cut >= LS_A_TL2BR && cut <= LS_A_FLIP_SLASH ) || special ||
		   ( SaberInTransitionAny( cut, academy ) && power > 2 );
}

inline bool DefendingAtClash( saberMoveName_t move ) {
	return move == LS_READY || ( move >= LS_PARRY_UP && move <= LS_PARRY_LL );
}

inline bool AttackAgainstGuard( saberMoveName_t cut, int power, bool special, saberMoveName_t guard,
								bool academy = false ) {
	return DefendingAtClash( guard ) && AttackingAtClash( cut, power, special, academy );
}

// WP_SaberDamageTrace resolves knockaway and deflection for the same attack against a defending blade.
inline bool CanDeflectCut( saberMoveName_t cut, int power, bool special, saberMoveName_t guard ) {
	return power < 3 && AttackAgainstGuard( cut, power, special, guard );
}

template<class Draw> inline bool KnockAwayParry( int style, int posePower, int defense, Draw draw ) {
	return style != 5 && ( posePower > 2 || ( defense > 2 && draw( style + 1 ) != 0 ) );
}

template<class Draw> inline saberMoveName_t BrokenParryForParry( saberMoveName_t move, Draw draw ) {
	switch ( move ) {
		case LS_PARRY_UP:
			return draw( 2 ) ? LS_H1_B_ : LS_H1_T_;
		case LS_PARRY_UR:
			return LS_H1_TR;
		case LS_PARRY_UL:
			return LS_H1_TL;
		case LS_PARRY_LR:
			return LS_H1_BR;
		case LS_PARRY_LL:
			return LS_H1_BL;
		case LS_READY:
			return LS_H1_B_;
		default:
			return LS_NONE;
	}
}

// WP_SaberDamageTrace uses the attacker's control type for both disarm decisions.
inline bool CanDisarmOnParry( bool npcAttack, bool realisticCombat, int defense ) {
	return defense < 2 && ( npcAttack || realisticCombat );
}

template<class Draw>
inline bool BrokenGuardDisarm( saberMoveName_t cut, int power, bool special, saberMoveName_t guard, bool npcAttack,
							   bool realisticCombat, int defense, Draw draw, bool academy = false ) {
	return AttackAgainstGuard( cut, power, special, guard, academy ) &&
		   CanDisarmOnParry( npcAttack, realisticCombat, defense ) && draw( 3 ) == 0;
}

// WP_SaberDamageTrace rolls before WP_BrokenParryKnockDown checks the victim's existing guard.
template<class Draw>
inline bool ParryKnockdown( int style, bool broken, bool disarm, saberMoveName_t guard, Draw draw ) {
	int count;
	if ( style == 3 ) {
		count = broken ? ( disarm ? 4 : 6 ) : 7;
	} else if ( style == 4 ) {
		count = disarm ? 2 : 4;
	} else {
		return false;
	}
	return draw( count ) == 0 && ( guard == LS_PARRY_UP || guard == LS_PARRY_UR || guard == LS_PARRY_UL ||
								   guard == LS_H1_BR || guard == LS_H1_B_ || guard == LS_H1_BL );
}

// PM_GettingUpFromKnockDown and PM_CrouchGetup select both-channel recovery clips.
template<class Draw>
inline const char *KnockdownRecovery( gameVariant_t variant, int fall, bool crouch, bool canStand, bool player,
									  bool jump, int levitation, Draw draw ) {
	static const char *const ordinary[] = { "BOTH_GETUP1", "BOTH_GETUP2", "BOTH_GETUP3", "BOTH_GETUP4", "BOTH_GETUP5" };
	static const char *const back[]		= { "BOTH_FORCE_GETUP_B1", "BOTH_FORCE_GETUP_B2", "BOTH_FORCE_GETUP_B3",
											"BOTH_FORCE_GETUP_B4", "BOTH_FORCE_GETUP_B5", "BOTH_FORCE_GETUP_B6" };
	static const char *const front[]	= { "BOTH_FORCE_GETUP_F1", "BOTH_FORCE_GETUP_F2" };
	if ( fall < 1 || fall > 5 ) {
		return nullptr;
	}
	const bool faceDown = fall == 3 || fall == 5;
	if ( crouch || !canStand ) {
		return faceDown ? "BOTH_GETUP_CROUCH_F1" : "BOTH_GETUP_CROUCH_B1";
	}
	// Both games let NPCs spring up at rank one. Academy lowered the
	// player's threshold too, but the jump request is still mandatory.
	const int threshold = variant == gameVariant_t::JK3SP ? 0 : 1;
	if ( player ? jump && levitation > threshold : levitation > 0 ) {
		return faceDown ? front[ draw( 2 ) ] : back[ draw( 6 ) ];
	}
	return ordinary[ fall - 1 ];
}

// PM_VelocityForSaberMove returns endQ - startQ. Its earlier scale is overwritten.
template<class Vector>
inline Vector CutDisarmVelocity( saberQuadrant_t start, saberQuadrant_t end, const Vector &forward, const Vector &right,
								 const Vector &up ) {
	static const int side[]	  = { 1, 2, 1, 0, -1, -2, -1, 0 };
	static const int height[] = { -1, 0, 1, 2, 1, 0, -1, -2 };
	return forward * 2.0f + right * float( side[ end ] - side[ start ] ) +
		   up * float( height[ end ] - height[ start ] );
}

// PM_PowerLevelForSaberAnim limits the powered interval only for the two flip strikes.
inline bool SpecialDamageWindow( saberMoveName_t move, int now, int start, int end ) {
	if ( move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) {
		return FlipDamageWindow( now, start, end );
	}
	return move >= LS_A_BACKSTAB && move <= LS_A_JUMP_T__B_ && now >= start && now < end;
}

// Both SP versions of PM_TryRoll combine the logical move with the live animation channels.
inline bool PlayerCanRoll( saberMoveName_t move, bool specialTorso, bool spinningLegs, bool cameraAllows,
						   bool academyAttack = false, bool soulCal = false ) {
	const bool attacking = move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH;
	const bool starting	 = move >= LS_S_TL2BR && move <= LS_S_T2B;
	return cameraAllows &&
		   ( soulCal || ( !attacking && !academyAttack && !starting && !specialTorso && !spinningLegs ) );
}

// Raven's PM_SaberAttackChainAngle uses 215 for the outer momentum boundary.
constexpr int SaberChainAngle( saberQuadrant_t from, saberQuadrant_t to ) {
	const int angles[ 8 ][ 8 ] = {
		{ 0, 45, 90, 135, 180, 215, 270, 45 }, { 45, 0, 45, 90, 135, 180, 215, 90 },
		{ 90, 45, 0, 45, 90, 135, 180, 135 },  { 135, 90, 45, 0, 45, 90, 135, 180 },
		{ 180, 135, 90, 45, 0, 45, 90, 135 },  { 215, 180, 135, 90, 45, 0, 45, 90 },
		{ 270, 215, 180, 135, 90, 45, 0, 45 }, { 45, 90, 135, 180, 135, 90, 45, 0 },
	};
	return angles[ from ][ to ];
}

constexpr bool StrongChainMomentum( int count, int angle ) {
	// Even a straight reversal costs momentum after the first cut.
	return count == 0 || ( angle >= 135 && angle <= 215 && count <= ( angle == 180 ? 1 : 2 ) );
}

extern const saberMoveName_t transitionMove[ 8 ][ 8 ];
}
