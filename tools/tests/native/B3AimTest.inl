// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotAim.h"

static_assert( jkx::BotLeadUnits( 1000, 0.5f, 200 ) == 108 );
static_assert( jkx::BotLeadUnits( 1000, 0.5f, 700 ) == 216 );
static_assert( jkx::BotAimError( 2, 2, true, 3, false, false, false ) == 10 );
static_assert( jkx::BotAimError( 2, 2, true, 1, true, false, true ) == 0 );
static_assert( jkx::BotAimError( 8, 1, false, 1, true, true, true ) == 11 );
static_assert( jkx::BotAimError( 20, 1, true, 1, true, true, true ) == 90 );
static_assert( jkx::BotTurnFactor( false, true, 0.25f, 2 ) == 0.5f );
static_assert( jkx::BotTurnFactor( true, true, 0.25f, 2 ) == 0.3f );
static_assert( jkx::BotTurnFactor( true, false, 0.25f, 4 ) == 0.25f );
static_assert( jkx::BotTurnFactor( true, true, 0.5f, 5 ) == 1 );
static_assert( jkx::BotTurnFactor( false, false, 0, 4 ) == 0.001f );

static constexpr bool CheckBotTurning( ) {
	float		speed = 0;
	const float angle = jkx::BotTurnAxis( 315, 45, speed, 0.5f, 5 );
	if ( angle < 319.99f || angle > 320 || speed < 10 || speed > 11 ) {
		return false;
	}
	speed = 100;
	return jkx::BotTurnAxis( 0, 90, speed, 0.5f, 5 ) == jkx::BotAngleMod( 5 ) && speed < 2;
}

static_assert( CheckBotTurning( ) );
