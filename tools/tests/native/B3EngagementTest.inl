// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotEngagement.h"
static_assert( jkx::BotHoldableMP( false, 51, true, false, true, true, true, true, true ) == jkx::useSeekerImpulse );
static_assert( jkx::BotHoldableMP( true, 75, true, true, false, false, false, false, false ) == jkx::useBactaImpulse );
static_assert( jkx::BotHoldableMP( true, 50, false, true, true, true, true, true, true ) == jkx::useBactaBigImpulse );
static_assert( jkx::BotHoldableMP( true, 51, false, true, true, false, true, true, true ) == jkx::useSentryImpulse );
static_assert( jkx::BotHoldableMP( true, 51, false, true, true, false, false, true, true ) == jkx::useShieldImpulse );
static_assert( !jkx::BotHoldableMP( true, 51, false, true, true, false, false, true, false ) );
static_assert( jkx::BotRetreatMP( true, false, false, false, false, false, false, 15999, false ) == 1 );
static_assert( jkx::BotRetreatMP( true, false, false, false, false, false, false, 16000, false ) == 0 );
static_assert( jkx::BotRetreatMP( true, false, true, false, false, true, false, 0, true ) == 0 );
static_assert( jkx::BotRetreatMP( true, false, false, false, false, true, true, 0, true ) == 2 );
static_assert( jkx::BotRetreatMP( true, false, false, false, false, false, true, 0, true ) == 0 );
static_assert( jkx::BotRetreatMP( false, false, false, true, false, false, false, 0, true ) == 0 );
static_assert( jkx::BotRetreatMP( false, false, false, true, true, false, false, 0, false ) == 1 );
static_assert( jkx::BotSeparationMP( 15 ) == 1 && jkx::BotSeparationMP( 14 ) == 128 );
static_assert( jkx::BotMeleeFootingMP( 2, 2, 2 ) && !jkx::BotMeleeFootingMP( 2, 1, 2 ) );
