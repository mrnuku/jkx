// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/JediAttack.h"

static_assert( jkx::JediKickRangeJK3( -31, 72 * 72, 16, 16 ) );
static_assert( !jkx::JediKickRangeJK3( 32, 0, 16, 16 ) );
static_assert( !jkx::JediKickRangeJK3( 0, 72 * 72 + 1, 16, 16 ) );
static_assert( jkx::JediKickDistanceJK3( -16, 10 ) && !jkx::JediKickDistanceJK3( -15, 4 ) );
static_assert( jkx::JediKickDistanceJK3( 50, 3 ) && !jkx::JediKickDistanceJK3( 51, 3 ) );
static_assert( jkx::JediKataMoveJK3( jkx::LS_S_TL2BR, false ) && !jkx::JediKataMoveJK3( jkx::LS_S_TL2BR, true ) );
static_assert( jkx::JediKataMoveJK3( jkx::LS_REFLECT_UP, true ) && !jkx::JediKataMoveJK3( jkx::LS_PARRY_UP, false ) );
static_assert( jkx::JediSaberStyleJK3( 2, 3, 14, 0 ) == 3 && jkx::JediSaberStyleJK3( 2, 3, 4, 0 ) == 2 );

static constexpr bool CheckJediAttackDraws( ) {
	struct draws_t {
		int count = 0;

		constexpr int operator( )( int bound ) {
			++count;
			return bound == 10 ? 0 : bound - 1;
		}
	};

	draws_t draw;
	return !jkx::JediKickChoiceJK3( draw, jk2::RANK_CAPTAIN, 10, true, true, true ) && draw.count == 0 &&
		   !jkx::JediKickChoiceJK3( draw, jk2::RANK_CAPTAIN, 10, false, true, true ) && draw.count == 1 &&
		   !jkx::JediKickChoiceJK3( draw, 99, 10, false, true, false ) && draw.count == 3 &&
		   jkx::JediKickChoiceJK3( draw, 99, 10, false, true, true ) && draw.count == 5 &&
		   !jkx::JediKataRequestJK3( draw, jk2::RANK_LT, 2, true, false, true, false ) &&
		   !jkx::JediKataRequestJK3( draw, jk2::RANK_LT_COMM, 2, true, false, true, true ) && draw.count == 5 &&
		   jkx::JediKataRequestJK3( draw, jk2::RANK_LT_COMM, 2, true, false, true, false ) && draw.count == 7;
}

static_assert( CheckJediAttackDraws( ) );
