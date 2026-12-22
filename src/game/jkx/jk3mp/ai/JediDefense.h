#pragma once

#include "../../ai/JediTactics.h"

namespace jkx {

constexpr bool JediQuickReactionsJK3MP( bool jedi, bool tavion, int rank, int defense, int skill ) {
	return ( jedi && rank == jk2::RANK_COMMANDER ) || tavion || ( defense > 1 && skill > 1 ) ||
		   ( defense > 2 && skill > 0 );
}

constexpr int JediDodgeTimeJK3MP( int duration, int rank, bool desann ) {
	return duration - ( rank > jk2::RANK_LT_COMM && !desann ? 200 : 0 );
}

constexpr int JediEvasionChanceJK3MP( bool attacking, bool lightning ) {
	return lightning ? 50 : ( attacking ? 90 : 30 );
}

constexpr saberMoveName_t JediGuardJK3MP( jk2::guardSide_t side ) {
	switch ( side ) {
		case jk2::guardSide_t::UPPER_LEFT:
			return LS_PARRY_UL;
		case jk2::guardSide_t::UPPER_RIGHT:
			return LS_PARRY_UR;
		case jk2::guardSide_t::LOWER_LEFT:
			return LS_PARRY_LL;
		case jk2::guardSide_t::LOWER_RIGHT:
			return LS_PARRY_LR;
		default:
			return LS_PARRY_UP;
	}
}

} // namespace jkx
