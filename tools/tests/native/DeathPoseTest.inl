// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/combat/DeathPose.h"

namespace {
struct deathDraw_t {
	int value;
	int order = 0;
	constexpr int operator()( int bound ) {
		order = 100 * order + bound;
		return value % bound;
	}
};

constexpr bool CheckRegionalDeathSP( bool academy, jkx::hitLoc_t region, int damage, float thrown, int sample, int pose, int order ) {
	deathDraw_t draw = { sample };
	return jkx::RegionalDeathSP( academy, region, damage, 100, thrown, draw ) == pose && draw.order == order;
}

constexpr bool CheckRegionalDeathMP( jkx::hitLoc_t region, int damage, bool moving, bool saber, int pose, int order ) {
	deathDraw_t draw = { 0 };
	return jkx::RegionalDeathMP( region, damage, 100, moving, saber, draw ) == pose && draw.order == order;
}

constexpr bool CheckThrownDeath( bool academy, float speed, float dot, bool cliff, int pose, bool lift, bool thrown ) {
	deathDraw_t draw = { 2 };
	jkx::deathMotion_t motion;
	return jkx::ThrownDeathSP( academy, speed, dot, cliff, motion, draw ) == pose && motion.lift == lift && motion.thrown == thrown;
}

static_assert( jkx::lastDeathPose < 256 );
constexpr int LastDeathRetry( bool multiplayer, int match ) {
	int count = 0;
	int ( *draw )( int ) = []( int bound ) constexpr { return bound - 1; };
	return jkx::NumberedDeath( multiplayer, draw, [&count, match]( int ) { return ++count == match; } );
}
static_assert( LastDeathRetry( true, 999 ) == 25 );
static_assert( LastDeathRetry( true, 1000 ) == 0 );
static_assert( LastDeathRetry( false, 1000 ) == 25 );
static_assert( CheckRegionalDeathSP( false, jkx::HL_FOOT_LT, 40, 249, 0, 25, 3 ) );
static_assert( CheckRegionalDeathSP( true, jkx::HL_FOOT_LT, 40, 250, 0, 4, 30202 ) );
static_assert( CheckRegionalDeathSP( false, jkx::HL_LEG_RT, 40, 250, 1, 4, 302 ) );
static_assert( CheckRegionalDeathSP( true, jkx::HL_LEG_RT, 40, 250, 1, 16, 30202 ) );
static_assert( CheckRegionalDeathSP( false, jkx::HL_BACK_LT, 25, 0, 1, 9, 202 ) );
static_assert( CheckRegionalDeathSP( true, jkx::HL_BACK_RT, 25, 0, 1, 11, 202 ) );
static_assert( CheckRegionalDeathSP( true, jkx::HL_CHEST, 100, -301, 1, jkx::DEATH_BACKWARD1, 202 ) );
static_assert( CheckRegionalDeathSP( false, jkx::HL_WAIST, 100, -200, 1, 16, 2 ) );
static_assert( CheckRegionalDeathSP( true, jkx::HL_WAIST, 100, -200, 1, 1, 0 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_FOOT_LT, 20, true, true, 10, 3 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_LEG_LT, 20, true, true, 4, 3 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_BACK, 55, false, false, 17, 0 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_BACK_LT, 25, true, false, 11, 0 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_ARM_RT, 50, true, false, 3, 0 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_HAND_RT, 75, true, false, 6, 0 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_HAND_RT, 76, true, false, 9, 203 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_CHEST, 100, false, false, 18, 2 ) );
static_assert( CheckRegionalDeathMP( jkx::HL_HEAD, 51, false, false, 13, 0 ) );
static_assert( CheckThrownDeath( false, 100, 1, true, 0, false, false ) );
static_assert( CheckThrownDeath( false, 101, 1, false, 4, true, true ) );
static_assert( CheckThrownDeath( true, 101, 1, false, 16, true, true ) );
static_assert( CheckThrownDeath( true, 101, 1, true, jkx::DEATH_CLIFF, false, false ) );
static_assert( CheckThrownDeath( true, 101, 0, true, jkx::DEATH_CLIFF, true, false ) );
static_assert( CheckThrownDeath( true, 101, -1, true, 2, true, true ) );
static_assert( jkx::GetupDeath( 349, 500, 350, 800, 450, jkx::DEATH_CROUCHED, jkx::DEATH_FALLING_UP, jkx::DEATH_LYING_UP ) == 0 );
static_assert( jkx::GetupDeath( 350, 500, 350, 800, 450, jkx::DEATH_CROUCHED, jkx::DEATH_FALLING_UP, jkx::DEATH_LYING_UP ) == jkx::DEATH_CROUCHED );
static_assert( jkx::GetupDeath( 800, 450, 350, 800, 450, jkx::DEATH_CROUCHED, jkx::DEATH_FALLING_UP, jkx::DEATH_LYING_UP ) == jkx::DEATH_LYING_UP );
static_assert( jkx::GetupDeath( 800, 451, 350, 800, 450, jkx::DEATH_CROUCHED, jkx::DEATH_FALLING_UP, jkx::DEATH_LYING_UP ) == jkx::DEATH_FALLING_UP );
}
