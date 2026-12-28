// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/SaberTrace.h"

static_assert( jkx::SaberTraceIntervalSP( false, 0.25f ) == 50 );
static_assert( jkx::SaberTraceIntervalSP( true, 1.0f ) == 50 );
static_assert( jkx::SaberTraceIntervalSP( true, 0.75f ) == 37 );
static_assert( jkx::SaberTraceIntervalSP( true, 0.5f ) == 25 );
static_assert( jkx::SaberTraceIntervalSP( true, 0.25f ) == 12 );
static_assert( !jkx::SaberTraceDueSP( 149, 100, 150 ) );
static_assert( jkx::SaberTraceDueSP( 150, 100, 150 ) );
static_assert( jkx::SaberTraceDueSP( 150, 150, 162 ) );
static_assert( !jkx::SaberTraceDueSP( 151, 150, 162 ) );
static_assert( jkx::SaberTraceEffectsSP( false, true, 0.5f ) );
static_assert( jkx::SaberTraceEffectsSP( true, false, 0.5f ) );
static_assert( !jkx::SaberTraceEffectsSP( true, true, 0.5f ) );
static_assert( jkx::SaberParryFallSP( false, true ) );
static_assert( jkx::SaberParryFallSP( true, false ) );
static_assert( !jkx::SaberParryFallSP( true, true ) );

namespace jkx {
static_assert( TraceTipDamageSP( 20, 32, 32 ) == 1.0f );
static_assert( TraceTipDamageSP( 44, 40, 40 ) == 0.5f );
static_assert( TraceTipDamageSP( 44, 36, 36 ) == 0.0f );
static_assert( TraceTipDamageSP( 44, 33, 35 ) == -0.25f );

constexpr bool TraceOrderFixtureSP( ) {
	struct span_t {
		float enter;
		float exit;
	};

	const span_t spans[] = { { 1, 3 }, { 7, 9 } };

	struct hit_t {
		int	  id;
		float fraction;
	};

	hit_t hits[] = { { 0, 0.9f }, { 1, 0.7f }, { 2, 0.2f }, { 3, 0.2f } };
	OrderTraceRaySP( hits, 1, 4 );
	return hits[ 0 ].id == 0 && hits[ 1 ].id == 2 && hits[ 2 ].id == 3 && hits[ 3 ].id == 1 &&
		   TraceDepthSP( spans, 0 ) == 0 && TraceDepthSP( spans, 1 ) == 2 && TraceDepthSP( spans, 2 ) == 8;
}

static_assert( TraceOrderFixtureSP( ) );
}

static_assert( jkx::SaberTraceKickSP( false, true, 0.25f, true, false ) );
static_assert( jkx::SaberTraceKickSP( true, false, 0.25f, true, false ) );
static_assert( jkx::SaberTraceKickSP( true, true, 1.0f, true, false ) );
static_assert( jkx::SaberTraceKickSP( true, true, 0.25f, true, true ) );
static_assert( !jkx::SaberTraceKickSP( true, true, 0.25f, true, false ) );
