// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/FlyingDroid.h"

namespace {
constexpr bool CheckInterrogatorStroke( ) {
	bool down = false;
	if ( jkx::ScalpelStroke( 330, down ) != 0 || !down ) {
		return false;
	}
	return jkx::ScalpelStroke( 0, down ) == 180 && !down;
}

static_assert( CheckInterrogatorStroke( ) );
static_assert( jkx::FlightStepHeight( 7, 0 ) == 7 && jkx::FlightStepHeight( 7, -99 ) == -64 );
static_assert( jkx::InterrogatorLift( -8 ) == -8 && jkx::InterrogatorLift( -9 ) == -2 );
static_assert( jkx::InterrogatorLift( 8 ) == 8 && jkx::InterrogatorLift( 9 ) == 2 );
static_assert( jkx::InjectionRange( true, 4096.9f ) && !jkx::InjectionRange( false, 1 ) );
static_assert( jkx::InjectionHeight( 24, 0, 0, 9 ) && !jkx::InjectionHeight( 24, 0, 0, 8 ) );
static_assert( !jkx::SentryAdvance( true, 65536.9f ) && jkx::SentryAdvance( false, 1 ) );
static_assert( jkx::SentryDebounce( 0 ) == 250 && jkx::SentryDebounce( 1 ) == 150 && jkx::SentryDebounce( 2 ) == 50 );
static_assert( !jkx::SentryBurstOver( 6 ) && jkx::SentryBurstOver( 7 ) );
static_assert( !jkx::SentryReady( false, 501, 500 ) && !jkx::SentryReady( true, 500, 500 ) );
static_assert( jkx::SentryReady( true, 501, 500 ) );
} // namespace
