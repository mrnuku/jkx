// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TargetPolicy.h"

static constexpr bool RunnerCountLifecycle( ) {
	int finite	= 2;
	int endless = -1;
	int invalid = -2;
	return jkx::ConsumeRunnerCount( finite ) && finite == 1 && jkx::ConsumeRunnerCount( finite ) && finite == 0 &&
		   !jkx::ConsumeRunnerCount( finite ) && jkx::ConsumeRunnerCount( endless ) && endless == -1 &&
		   !jkx::ConsumeRunnerCount( invalid );
}

static_assert( RunnerCountLifecycle( ) );
static_assert( jkx::CounterPulse( 1 ) == 0 && jkx::CounterPulse( 0 ) == 0 );
static_assert( jkx::CounterPulse( -1 ) == -2 && jkx::CounterPulse( -2147483647 - 1 ) < 0 );
static_assert( jkx::RepeatRunner( true, false, 200, 300 ) );
static_assert( !jkx::RepeatRunner( false, false, 200, 300 ) );
static_assert( !jkx::RepeatRunner( true, true, 200, 300 ) );
static_assert( !jkx::RepeatRunner( true, false, 0, 100 ) );
static_assert( !jkx::RepeatRunner( true, false, -100, 0 ) );
