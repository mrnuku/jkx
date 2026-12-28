// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Disruptor.h"

namespace {
constexpr bool CheckSmokeHit( jkx::gameVariant_t variant, bool arena ) {
	using target = jkx::disruptorTarget_t;
	return jkx::DisruptorSmokeHit( variant, target::SOLID, false ) &&
		   !jkx::DisruptorSmokeHit( variant, target::ACTOR, true ) &&
		   !jkx::DisruptorSmokeHit( variant, target::MOVER, false ) &&
		   !jkx::DisruptorSmokeHit( variant, target::MODEL, true ) &&
		   jkx::DisruptorSmokeHit( variant, target::MODEL, false ) == arena;
}

static_assert( CheckSmokeHit( jkx::gameVariant_t::JK2SP, false ) );
static_assert( CheckSmokeHit( jkx::gameVariant_t::JK3SP, false ) );
static_assert( CheckSmokeHit( jkx::gameVariant_t::JK2MP, true ) );
static_assert( CheckSmokeHit( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::DisruptorSmokeHit( jkx::gameVariant_t::NONE, jkx::disruptorTarget_t::SOLID, false ) );
static_assert( jkx::DISRUPTOR_SMOKE_SEGMENTS == 16 && jkx::DISRUPTOR_SMOKE_MS == 4000 );
static_assert( jkx::DisruptorSmokeOffset( 1, 0, 0 ) == 0 );
static_assert( jkx::DisruptorSmokeOffset( 1, 0, 0.5f ) == 3.125f );
static_assert( jkx::DisruptorSmokeOffset( 0, 1, 0.5f ) == 9.5f );
static_assert( jkx::DisruptorSmokeOffset( -1, 1, 1 ) == 27 );
static_assert( jkx::DisruptorSmokeColor( 1, 0.5f ) == 0 );
static_assert( jkx::DisruptorSmokeColor( -1, 0.5f ) == 0.2f );
static_assert( jkx::DisruptorSmokeColor( -1, 0 ) == 0 && jkx::DisruptorSmokeColor( -1, 1 ) == 0 );

constexpr bool CheckBezierControls( ) {
	jkx::bezierControls_t controls = { 4, 12 };
	controls.Advance( 500, 4, -2 );
	controls.Advance( 500, 4, -2 );
	// Two half-second updates differ from integrating the lifetime once.
	return controls.first == 9 && controls.second == 9.5f && controls.Offset( 28, 0.5f ) == 10.4375f;
}

static_assert( CheckBezierControls( ) );
static_assert( jkx::SmokeClock( true, 100, 145 ) == 145 );
static_assert( jkx::SmokeClock( true, 151, 145 ) == 151 );
static_assert( jkx::SmokeClock( false, 100, 145 ) == 100 );
static_assert( !jkx::SmokeExpired( 4000 ) && jkx::SmokeExpired( 4001 ) );
static_assert( !jkx::SmokeCulled( false, -40, 0, 1 ) );
static_assert( jkx::SmokeCulled( true, -40, 0, 1 ) );
static_assert( !jkx::SmokeCulled( true, -28, 0, 1 ) );
static_assert( !jkx::SmokeCulled( true, -4, 1, 0 ) );
static_assert( jkx::SmokePass( true, true, false, true ) && !jkx::SmokePass( true, false, true, false ) );
static_assert( jkx::SmokePass( true, false, false, true ) && !jkx::SmokePass( true, true, true, false ) );
static_assert( !jkx::SmokePass( false, true, false, true ) && jkx::SmokePass( false, true, true, false ) );
static_assert( jkx::SmokePass( false, false, false, true ) && !jkx::SmokePass( false, false, true, false ) );
}
