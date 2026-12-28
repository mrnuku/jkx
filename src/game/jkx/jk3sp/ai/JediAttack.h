// Copyright (C) 2026 JKX
#pragma once

#include "JediTactics.h"
#include "../weapon/Special.h"

namespace jkx {

// Jedi_DecideKick consumes the skill draws even during the kick debounce.
template<class Random>
constexpr bool JediKickChoiceJK3( Random &draw, int rank, int aggression, bool recovering, bool enemy, bool ready ) {
	return !recovering && enemy && draw( jk2::RANK_CAPTAIN + 6 ) <= rank && draw( 11 ) <= aggression && ready;
}

constexpr bool JediKickDistanceJK3( int distance, int aggression ) {
	return distance <= -16 || ( distance <= 50 && aggression < 4 );
}

// The AI requests a kata with focus on the new controls or alt attack on
// the old controls. The movement consumer checks stance and Force separately.
template<class Random>
constexpr bool JediKataRequestJK3( Random &draw, int rank, int skill, bool attack, bool modifier, bool ground,
								   bool jump ) {
	return rank >= jk2::RANK_LT_COMM && attack && !modifier && ground && !jump && draw( skill + 2 ) && draw( 10 ) == 0;
}

constexpr bool JediKataMoveJK3( saberMoveName_t current, bool focus ) {
	return current == LS_READY || ( current >= LS_REFLECT_UP && current <= LS_REFLECT_LL ) ||
		   ( !focus && current >= LS_S_TL2BR && current <= LS_S_T2B );
}

} // namespace jkx
