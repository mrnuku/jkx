// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotFrame.h"
#include "src/game/jkx/mp/ai/BotAim.h"
#include "src/game/jkx/mp/ai/BotPriority.h"
#include "src/game/jkx/jk3mp/ForceAllocation.h"

static_assert( jkx::BotReactionMP( 501, 2.5f ) == 200 );
static_assert( jkx::BotReactionMP( 5000, 1.5f ) == 2000 );
static_assert( jkx::BotReactionMP( -1, 2.5f ) == 0 );
static_assert( jkx::BotPushProjectileMP( true, false, 256 * 256, 2.01f ) );
static_assert( jkx::BotAimError( 20, 2.5f, false, 1, false, false, false ) == 8 );
static_assert( jkx::BotTurnFactor( false, true, 0.125f, 2.5f ) == 0.3125f );
static_assert( jkx::BotTurnFactor( true, true, 0.125f, 2.5f ) == 0.25f );

static constexpr bool BotFractionalRanksJK3MP( ) {
	using power = jkx::forceLoadout_t;
	power powers;
	powers.side = 2;
	jkx::BotForceRanksJK3MP( 3.99f, powers );
	if ( powers.level[ power::Push ] != 3 || powers.level[ power::Grip ] ) {
		return false;
	}
	jkx::BotForceRanksJK3MP( 4.01f, powers );
	return powers.level[ power::Grip ] == 3;
}

static_assert( BotFractionalRanksJK3MP( ) );
