#include "src/game/jkx/mp/BodyQueue.h"

namespace {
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
static_assert( !jkx::BodySink( false, 3000, 999 ).remove );
static_assert( jkx::BodySink( true, 3000, 1000 ).remove );
} // namespace
