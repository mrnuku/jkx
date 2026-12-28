// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/BodyQueue.h"

namespace {
constexpr jkx::bodyOwnerRag_t outgoing{ 513, 7, 2, 46, 3, 1200, 2016 };
static_assert( outgoing.Matches( 513, 8, false, 2, 46, 3, 2000, 513, 7, false ) );
static_assert( outgoing.Matches( 513, 7, true, 2, 46, 3, 2016, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 7, false, 2, 46, 3, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 9, false, 2, 46, 3, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 1025, 8, false, 2, 46, 3, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 1, 46, 3, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 47, 3, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 4, 2000, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 3, 1199, 513, 7, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 3, 2017, 513, 7, false ) );

// The same body can arrive first, while the verified dead owner is still
// visible. A new life in the same slot must never substitute its pose.
static_assert( outgoing.Matches( 513, 7, false, 2, 46, 3, 2000, 513, 7, true ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 3, 2000, 513, 7, true ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 3, 2000, 513, 6, false ) );
static_assert( !outgoing.Matches( 513, 8, false, 2, 46, 3, 2000, 1025, 7, false ) );
static_assert( !outgoing.Matches( 513, 7, false, 2, 46, 3, 2000, 513, 6, true ) );

constexpr bool BodyDamageTiming( ) {
	int health = -40;
	if ( jkx::BodyDie( health, true, 1999 ) || health != -39 || jkx::BodyDie( health, true, 2000 ) ) {
		return false;
	}
	health--;
	if ( !jkx::BodyDie( health, true, 2000 ) || health != -39 ) {
		return false;
	}
	health = -99;
	return jkx::BodyDie( health, false, 0 ) && health == -39;
}

static_assert( BodyDamageTiming( ) );
static_assert( jkx::bodyQueueSize == 8 );
static_assert( jkx::BodySink( false, 44999 ).sink == 0 );
static_assert( jkx::BodySink( false, 45000 ).sink == 1 );
static_assert( jkx::BodySink( false, 46500 ).sink == 16 );
static_assert( !jkx::BodySink( false, 46599 ).remove );
static_assert( jkx::BodySink( false, 46600 ).remove );
static_assert( !jkx::BodySink( true, 29999 ).fade );
static_assert( jkx::BodySink( true, 30000 ).fade );
static_assert( !jkx::BodySink( true, 47999 ).remove );
static_assert( jkx::BodySink( true, 48000 ).remove );
static_assert( jkx::BodyTintJK3MP( 0 ) == 1 && jkx::BodyAlphaJK3MP( 0 ) == 254 );
static_assert( jkx::BodyTintJK3MP( 1250 ) == 100 && jkx::BodyAlphaJK3MP( 1250 ) == 154 );
static_assert( jkx::bodyBurnStartJK3MP == 2513 && jkx::BodyTintJK3MP( 2512 ) == 200 );
static_assert( jkx::BodyAlphaJK3MP( 2540 ) == 51 && jkx::BodyAlphaJK3MP( 2541 ) == 0 );
static_assert( !jkx::BodyElectricJK3MP( 0, true ) && jkx::BodyElectricJK3MP( 3399, false ) );
static_assert( !jkx::BodyElectricJK3MP( 3400, false ) );
static_assert( jkx::VisualFigureJK3MP( true, true, true, true, false ) );
static_assert( !jkx::VisualFigureJK3MP( false, true, true, true, false ) );
static_assert( !jkx::VisualFigureJK3MP( true, false, true, true, false ) );
static_assert( !jkx::VisualFigureJK3MP( true, true, false, true, false ) );
static_assert( !jkx::VisualFigureJK3MP( true, true, true, false, false ) );
static_assert( !jkx::VisualFigureJK3MP( true, true, true, true, true ) );
static_assert( !jkx::BodySink( false, 3000, 999 ).remove );
static_assert( jkx::BodySink( true, 3000, 1000 ).remove );
} // namespace
