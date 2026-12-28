// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/TargetPolicy.h"

static_assert( jkx::DelayWait( false, 0, 3 ) == 3 );
static_assert( jkx::DelayWait( true, 0, 3 ) == 1 );
static_assert( jkx::DelayWait( true, 2, 3 ) == 2 );
static_assert( jkx::TargetDeadline( 100, 2, 0.5f, -1 ) == 1600 );
static_assert( jkx::TargetDeadline( 100, 2, 0.5f, 1 ) == 2600 );
static_assert( !jkx::RejectDelayUse( false, 1, 200, 100 ) );
static_assert( !jkx::RejectDelayUse( true, 0, 200, 100 ) );
static_assert( jkx::RejectDelayUse( true, 1, 200, 100 ) );
static_assert( !jkx::RejectDelayUse( true, 1, 200, 200 ) );
static_assert( jkx::TimerRandom( jkx::GAME_JK2, 1, 1 ) == -99 );
static_assert( jkx::TimerRandom( jkx::GAME_JK3, 1, 1 ) == 0 );
static_assert( jkx::TimerRandom( jkx::GAME_JK2, 2, 1 ) == 1 );
static_assert( jkx::TimerRandom( jkx::GAME_JK3, 2, 1 ) == 1 );
static_assert( jkx::MAX_TARGET_CHOICES == 32 && jkx::TARGET_FRAME_TIME == 100 );
static_assert( !jkx::RelayAllowsClient( 1, false, false ) );
static_assert( jkx::RelayAllowsClient( 1, true, false ) );
static_assert( !jkx::RelayAllowsClient( 2, true, false ) );
static_assert( jkx::RelayAllowsClient( 2, false, true ) );
static_assert( jkx::RelayAllowsClient( 4, false, false ) );

static constexpr bool CheckTargetCounter( ) {
	int finite = 1;
	int infinite = -1;
	return jkx::CounterStart( 0 ) == 2 && jkx::ResetCounter( 3, finite ) == 3 && finite == 0 &&
		   jkx::ResetCounter( 3, finite ) == 0 && jkx::ResetCounter( 0, infinite ) == 2 && infinite == -1;
}
static_assert( CheckTargetCounter( ) );

#include "../../../src/game/jkx/entity/TriggerPolicy.h"

static_assert( jkx::MultiTriggerReady( false, 0, 100, 100, 50, true, 50 ) );
static_assert( !jkx::MultiTriggerReady( false, 0, 100, 101, 100, false, 0 ) );
static_assert( jkx::MultiTriggerReady( false, 2048, 100, 101, 100, false, 100 ) );
static_assert( !jkx::MultiTriggerReady( false, 2048, 100, 101, 100, true, 100 ) );
static_assert( !jkx::MultiTriggerReady( false, 2048, 100, 101, 99, false, 0 ) );
static_assert( !jkx::MultiTriggerReady( true, 2048, 100, 101, 100, false, 0 ) );
static_assert( !jkx::RetireTrigger( false, 0 ) && jkx::RetireTrigger( true, 0 ) );
static_assert( jkx::RetireTrigger( false, -1 ) && !jkx::RetireTrigger( true, 1 ) );

#include "../../../src/game/jkx/ai/SentryClock.h"

static constexpr bool CheckPortableUse( ) {
	int deploy = 1000;
	int track = 0;
	jkx::ToggleSentryClock( 100, 3, deploy, track );
	if ( deploy != -1 || track != 0 ) {
		return false;
	}
	jkx::ToggleSentryClock( 200, 2, deploy, track );
	if ( deploy != 250 || track != 0 ) {
		return false;
	}
	deploy = 0;
	track = 1450;
	jkx::ToggleSentryClock( 400, 3, deploy, track );
	if ( deploy != 0 || track != 0 ) {
		return false;
	}
	jkx::ToggleSentryClock( 500, 2, deploy, track );
	return deploy == 0 && track == 550;
}
static_assert( CheckPortableUse( ) );

static_assert( jkx::SentryUseTargets( true, true ) && !jkx::SentryExplodes( true, false ) );
static_assert( !jkx::SentryUseTargets( false, true ) && !jkx::SentryExplodes( false, true ) );
static_assert( !jkx::SentryUseTargets( true, false ) && jkx::SentryExplodes( true, true ) );

static_assert( !jkx::TriggerTeamJK3MP( true, false, 1, 2 ) );
static_assert( jkx::TriggerTeamJK3MP( false, false, 1, 2 ) );
static_assert( !jkx::TriggerTeamJK3MP( false, true, 1, 2 ) );
static_assert( jkx::TriggerTeamJK3MP( false, true, 2, 0 ) );
static_assert( jkx::TriggerTeamJK3MP( true, true, 2, 2 ) );
static_assert( jkx::TriggerTeamJK2MP( 0, 0, 0, false ) );
static_assert( !jkx::TriggerTeamJK2MP( 2, 0, 0, true ) );
static_assert( !jkx::TriggerTeamJK2MP( 4, 1, 0, true ) );
static_assert( !jkx::TriggerTeamJK2MP( 6, 2, 0, true ) );
static_assert( !jkx::TriggerTeamJK2MP( 2, 1, 1, false ) );
static_assert( jkx::TriggerTeamJK2MP( 2, 1, 1, true ) );
static_assert( jkx::TriggerTeamJK2MP( 4, 2, 1, false ) );
static_assert( jkx::NewTriggerOwnerJK3MP( 1, 0, 0 ) == 0 );
static_assert( jkx::NewTriggerOwnerJK3MP( 2, 1, 1 ) == 0 );
static_assert( jkx::NewTriggerOwnerJK3MP( 1, 2, 1 ) == 0 );
static_assert( jkx::NewTriggerOwnerJK3MP( 1, 1, 2 ) == 2 );
static_assert( jkx::NewTriggerOwnerJK3MP( 0, 1, 0 ) == 1 );
