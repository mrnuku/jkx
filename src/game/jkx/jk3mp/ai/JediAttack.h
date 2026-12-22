#pragma once

#include "../../ai/JediTactics.h"

namespace jkx {

// codemp/bg_public.h forceHandAnims_t, distinct from a player taunt.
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

constexpr bool JediTauntIgniteJK3MP( int reach, int remaining ) {
	return reach <= 64 || ( remaining > 0 && remaining < 200 );
}

constexpr bool JediLockLostJK3MP( int reach, int painUntil, int now ) {
	return reach > 128 || painUntil + 2000 < now;
}

} // namespace jkx
