// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotCamp.h"
#include "src/game/jkx/jk2mp/ai/BotTactics.h"

static_assert( jkx::BotCTFGuardDuty( true, jkx::ctfState_t::defender ) );
static_assert( !jkx::BotCTFGuardDuty( false, jkx::ctfState_t::defender ) );
static_assert( !jkx::BotCTFGuardDuty( true, jkx::ctfState_t::guardCarrier ) );
static_assert( !jkx::CanCampWithWeapon( 15 ) );
static_assert( jkx::BotCanStartCamp( 501, 500, true, false, true ) );
static_assert( !jkx::BotCanStartCamp( 500, 500, true, false, true ) );
static_assert( !jkx::BotCanStartCamp( 501, 500, false, false, true ) );
static_assert( !jkx::BotCanStartCamp( 501, 500, true, true, true ) );
static_assert( jkx::ContinueCamping( 500, 501, false, false, 15 ) );
static_assert( !jkx::ContinueCamping( 500, 501, false, true, 15 ) );
static_assert( jkx::ContinueCamping( 501, 501, false, true, 15 ) );
static_assert( jkx::BotCampHoldUntil( 300, 64 ) == 0 && jkx::BotCampHoldUntil( 300, 63.99f ) == 1300 );
static_assert( jkx::BotCampStill( 1300, 1300 ) && !jkx::BotCampStill( 1301, 1300 ) );
static_assert( !jkx::BotCampDuck( 1300, 1300 ) && jkx::BotCampDuck( 1299, 1300 ) );
static_assert( !jkx::BotCampDuck( 1299, 0 ) );
