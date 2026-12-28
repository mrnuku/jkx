// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediMotionPolicy.h"

static_assert( jkx::JediOpeningPossible( jkx::jediOpening_t::Flip, 400, true, 1 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 255, true, 1 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 256, false, 1 ) );
static_assert( jkx::JediOpeningPossible( jkx::jediOpening_t::Wall, 255, false, 1 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Backstab, 64, true, -1 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Backstab, 65, true, 1 ) );
static_assert( jkx::JediOpeningPossible( jkx::jediOpening_t::Backstab, 65, true, 0 ) );
static_assert( !jkx::JediOpeningPossible( jkx::jediOpening_t::Backstab, 256, true, -1 ) );
static_assert( !jkx::JediYieldToAttack( jkx::jediOpening_t::Flip, jk2::RANK_LT ) );
static_assert( jkx::JediYieldToAttack( jkx::jediOpening_t::Wall, jk2::RANK_LT - 1 ) );
static_assert( !jkx::JediYieldToAttack( jkx::jediOpening_t::Backstab, 1 ) );
static_assert( jkx::JediYieldToAttack( jkx::jediOpening_t::Backstab, 0 ) );
static_assert( !jkx::JediOpeningStep( jkx::jediOpening_t::Wall, 32 ) );
static_assert( jkx::JediOpeningStep( jkx::jediOpening_t::Wall, 33 ) );
static_assert( !jkx::JediOpeningStep( jkx::jediOpening_t::Backstab, 64 ) );
static_assert( jkx::JediOpeningStep( jkx::jediOpening_t::Backstab, 65 ) );

#include "../../../src/game/jkx/jk3sp/ai/JediLanding.h"

constexpr bool CheckJediLandingDraws( ) {
	struct landingDraw_t {
		int draws;

		constexpr int operator( )( int bound ) {
			++draws;
			return bound == jk2::RANK_CAPTAIN + 5 ? 2 : -1;
		}
	};

	landingDraw_t roll = { 0 };
	return !jkx::JediForceLandingJK3( roll, false, 5 ) && roll.draws == 0 &&
		   !jkx::JediForceLandingJK3( roll, true, 2 ) && jkx::JediForceLandingJK3( roll, true, 3 ) && roll.draws == 2;
}

static_assert( CheckJediLandingDraws( ) );
