// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/JediTactics.h"
#include "../SaberStyle.h"

namespace jkx {

// ClientThink_real forces the equipment stance after the Jedi AI's
// rank and offense adjustments. The released MP game always forces
// dual on two equipped hilts, including when both are switched off.
constexpr int JediEquipmentStyleJK3MP( int requested, bool dual, bool staff, int single, int holstered ) {
	if ( !dual && !staff ) {
		return requested;
	}
	const saberStylesJK3MP_t rules = { dual ? 6 : 7, staff ? 1 << 7 : 0, 0, 0, 0, single, 0 };
	return rules.Correct( requested, true, holstered == 1 );
}

// codemp/bg_public.h forceHandAnims_t, distinct from a player taunt.
constexpr int handExtendDodgeJK3MP	   = 7;
constexpr int handExtendJediTauntJK3MP = 16;

constexpr bool JediCounterClassJK3MP( bool tavion, bool reborn, bool jedi, int rank ) {
	return tavion || ( reborn && rank == jk2::RANK_LT_JG ) || ( jedi && rank == jk2::RANK_COMMANDER );
}

constexpr bool JediGuardCounterJK3MP( saberMoveName_t move ) {
	return ( move >= LS_PARRY_UP && move <= LS_PARRY_LL ) || ( move >= LS_K1_T_ && move <= LS_K1_BL );
}

// SEF_PARRIED expires parryTime before AttackDecide, but the executed
// parry remains eligible for a direct counter during this decision.
constexpr saberMoveName_t JediCounterPoseJK3MP( saberMoveName_t move, saberMoveName_t parried, bool broken ) {
	return !broken && JediGuardCounterJK3MP( parried ) ? parried : move;
}

// Lock pressure and parry counters call WeaponThink before the usual
// primary/alternate input check. A queued throw still has first refusal.
constexpr bool JediRequestCutJK3MP( jk2::jediAttack_t request, bool primary, bool alternate ) {
	return request == jk2::jediAttack_t::PRESS_LOCK || request == jk2::jediAttack_t::COUNTER ||
		   ( request == jk2::jediAttack_t::CUT && !primary && !alternate );
}

constexpr bool JediTauntIgniteJK3MP( int reach, int remaining ) {
	return reach <= 64 || ( remaining > 0 && remaining < 200 );
}

constexpr bool JediLockLostJK3MP( int reach, int painUntil, int now ) {
	return reach > 128 || painUntil + 2000 < now;
}

} // namespace jkx
