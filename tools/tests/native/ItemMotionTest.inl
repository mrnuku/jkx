#include "../../../src/game/jkx/entity/ItemMotion.h"
#include "../../../src/game/jkx/entity/LimbMotion.h"

static_assert( jkx::LimbBounceSP( true ) == 0.5f && jkx::LimbBounceSP( false ) == 0.25f );
static_assert( !jkx::LimbStopsSP( 0.7f, 0 ) && !jkx::LimbStopsSP( 1, 40 ) && jkx::LimbStopsSP( 1, 39 ) );
static_assert( jkx::FlatLimbAngle( -90 ) == 0 && jkx::FlatLimbAngle( 91 ) == 180 );
static_assert( !jkx::LimbStopsJK2MP( 0.2f, 0 ) && !jkx::LimbStopsJK2MP( 1, 1600 ) && jkx::LimbStopsJK2MP( 0.21f, 1599 ) );
static_assert( jkx::LimbSlopeJK2MP( 0.7f, -800 ) && !jkx::LimbSlopeJK2MP( 1, 0 ) && !jkx::LimbSlopeJK2MP( 0.69f, -800 ) );
static_assert( jkx::EX_PHYS_STEP_MSEC == 50 && jkx::GravityJK3MP( 510, false ) == 512 );
static_assert( jkx::GravityJK3MP( 15, true ) == 0 && jkx::GravityJK3MP( 15, false ) == 18 );
static_assert( jkx::LimbPhysicsJK3MP( true, false ).mass == 0.08f && jkx::LimbPhysicsJK3MP( false, true ).mass == 0.1f );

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
	vector_t impact = { 3, 0, -4 };
	float gravity = 2.0f;
	jkx::ImpactJK3MP( jkx::LimbPhysicsJK3MP( false, false ), up, impact, gravity );
	if ( gravity != 0.0f || impact.x != 3.0f || impact.z != 2.5f ) {
		return false;
	}
	return rebound.x == 6 && rebound.y == 2 && rebound.z == 40 && launched.LengthSqr( ) == 0 &&
		   mp.x == -7 && mp.y == 3 && mp.z == -10 && ( sp - contact ).LengthSqr( ) == 0;
}
