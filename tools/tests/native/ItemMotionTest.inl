#include "../../../src/game/jkx/entity/ItemMotion.h"

static_assert( jkx::ItemContact( false, true, true, 1, 0 ) == jkx::itemContact_t::Remove );
static_assert( jkx::ItemContact( true, true, false, 0, 60 ) == jkx::itemContact_t::Remove );
static_assert( jkx::ItemContact( false, false, true, 1, 0 ) == jkx::itemContact_t::Embedded );
static_assert( jkx::ItemContact( true, false, true, 1, 0 ) == jkx::itemContact_t::Settle );
static_assert( jkx::ItemContact( true, false, false, 0, 0 ) == jkx::itemContact_t::Bounce );
static_assert( jkx::ItemContact( false, false, false, 1, 40 ) == jkx::itemContact_t::Bounce );
static_assert( jkx::ItemContact( false, false, false, 0.1f, 39 ) == jkx::itemContact_t::Settle );

static bool CheckItemMotion( ) {
	const vector_t incoming = { 12, 4, -80 };
	const vector_t up = { 0, 0, 1 };
	const vector_t rebound = jkx::BounceItem( incoming, up, 0.5f );
	const vector_t launched = jkx::BounceItem( incoming, up, 0.0f );
	const vector_t contact = { -7.5f, 3.75f, -11.5f };
	const vector_t mp = jkx::RestItem( contact, true );
	const vector_t sp = jkx::RestItem( contact, false );
	return rebound.x == 6 && rebound.y == 2 && rebound.z == 40 && launched.LengthSqr( ) == 0 &&
		   mp.x == -7 && mp.y == 3 && mp.z == -10 && ( sp - contact ).LengthSqr( ) == 0;
}
