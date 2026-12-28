// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/combat/PainPose.h"

namespace {
struct painDraw_t {
	int depth;
	int order = 0;
	constexpr int operator()( int bound ) {
		order = 10 * order + bound;
		return depth-- > 0 ? 1 : 0;
	}
};

constexpr bool CheckPainPose( jkx::gameTitle_t title, jkx::hitLoc_t region, int depth, int pose, int order ) {
	painDraw_t draw = { depth };
	return jkx::PickPainAnim( title, region, draw ) == pose && draw.order == order;
}

static_assert( CheckPainPose( jkx::GAME_JK2, jkx::HL_CHEST, 0, 6, 4 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_CHEST, 1, 8, 43 ) );
static_assert( CheckPainPose( jkx::GAME_JK2, jkx::HL_WAIST, 2, 17, 432 ) );
static_assert( CheckPainPose( jkx::GAME_JK2, jkx::HL_WAIST, 3, 19, 432 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_WAIST, 3, 18, 432 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_FOOT_LT, 0, -1, 0 ) );
static_assert( CheckPainPose( jkx::GAME_JK2, jkx::HL_FOOT_RT, 0, 12, 0 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_LEG_RT, 1, 13, 2 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_HEAD, 0, 4, 0 ) );
static_assert( CheckPainPose( jkx::GAME_JK3, jkx::HL_BACK_LT, 1, 16, 2 ) );
}
