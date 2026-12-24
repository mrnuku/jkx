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
}
