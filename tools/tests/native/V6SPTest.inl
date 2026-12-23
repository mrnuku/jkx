#include "src/game/jkx/vehicle/Fighter.h"

static_assert( jkx::FighterGroundJK3( 0.99f, 0.8f ) );
static_assert( !jkx::FighterGroundJK3( 1.0f, 1.0f ) );
static_assert( !jkx::FighterGroundJK3( 0.2f, 0.799f ) );
static_assert( jkx::FighterVerticalJK3( true, true, 200, 127, 127, 0.7f ) );
static_assert( !jkx::FighterVerticalJK3( true, true, 200, 127, 127, 0.701f ) );
static_assert( jkx::FighterVerticalJK3( true, true, 200, -127, 0, 0.95f ) );
static_assert( !jkx::FighterVerticalJK3( true, true, 201, -127, 0, 0.2f ) );
static_assert( !jkx::FighterVerticalJK3( false, true, 0, 0, 127, 0.0f ) );
static_assert( !jkx::FighterThrottleReadyJK3( 0.049f, true, 50, 127, 0 ) );
static_assert( jkx::FighterThrottleReadyJK3( 0.05f, true, 50, 127, 0 ) );
static_assert( int( jkx::FighterThrottleJK3( 200, 127, 0, 9.6f, 4, 3, 300, 0, 10, true, false ) ) == 209 );
static_assert( jkx::FighterThrottleJK3( 205, -127, -127, 8, 4, 3, 300, 0, 10, true, true ) == 187 );
static_assert( jkx::FighterThrottleJK3( 205, -127, -127, 8, 4, 3, 300, 0, 10, true, false ) == 200 );
static_assert( jkx::FighterThrottleJK3( 205, 0, -127, 8, 4, 3, 300, 0, 10, true, true ) == 195 );
static_assert( jkx::FighterThrottleJK3( 205, 0, 0, 8, 4, 3, 300, 0, 10, true, false ) == 205 );
static_assert( jkx::FighterThrottleJK3( 205, 0, 0, 8, 4, 3, 300, 0, 10, false, false ) == 208 );
static_assert( jkx::FighterGravityJK3( 0, true, false, 100, 300, 0 ) == 0 );
static_assert( jkx::FighterGravityJK3( 0, true, true, 100, 300, 0 ) == 50 );

constexpr bool FighterTouchdownTestJK3SP( ) {
	float speed	   = 180.0f;
	float pitch	   = 10.0f;
	float vertical = -5.0f;
	jkx::FighterLiftJK3( speed, pitch, vertical, 0.5f, -127, 10, 1 );
	if ( speed != 180 || vertical != -15 || pitch >= 10 ) {
		return false;
	}
	jkx::FighterLiftJK3( speed, pitch, vertical, 0.0f, 0, 10, 1 );
	return speed == 0 && vertical > -15 && vertical < 0;
}

static_assert( FighterTouchdownTestJK3SP( ) );
static_assert( jkx::FighterLandedJK3( true, 0 ) );
static_assert( !jkx::FighterLandedJK3( false, 0 ) );
static_assert( !jkx::FighterLandedJK3( true, -1 ) );
static_assert( jkx::FighterPoseJK3( true, 0.4f ) == 2 );
static_assert( jkx::FighterPoseJK3( true, 0.41f ) == 0 );
static_assert( jkx::FighterPoseJK3( false, 0.2f ) == 1 );
