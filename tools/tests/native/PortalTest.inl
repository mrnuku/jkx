#include "src/game/jkx/entity/PortalPolicy.h"

static_assert( jkx::PORTAL_LINK_MS == 100 );
static_assert( jkx::PortalAutoCycle( false, false, true ) );
static_assert( !jkx::PortalAutoCycle( false, true, true ) && !jkx::PortalAutoCycle( false, false, false ) );
static_assert( !jkx::PortalAutoCycle( true, false, true ) );
static_assert( jkx::PortalWait( 0.25f, 4.0f ) == 250 && jkx::PortalWait( 0, 1.5f ) == 1500 );
static_assert( jkx::PortalWait( -1, 0 ) == 0 );
static_assert( jkx::PortalSpeed( false, 3, 0 ) == 25 && jkx::PortalSpeed( false, 6, 0 ) == 75 );
static_assert( jkx::PortalSpeed( false, 0, 75 ) == 75 );
static_assert( jkx::PortalSpeed( true, 3, 0 ) == 25 && jkx::PortalSpeed( true, 6, 0 ) == 0 );
static_assert( jkx::PortalRoll( 90 ) == 64 && jkx::PortalRoll( -45 ) == -32 );
static_assert( jkx::PortalRotation( 64, 75, true, 2000, 1 ) == 150 );
static_assert( jkx::PortalRotation( 64, 0, false, 2000, 1 ) == 90 );
static_assert( jkx::PortalRotation( 64, 0, true, 2000, -1 ) == 86 );
static_assert( jkx::PortalRotation( jkx::PortalRoll( 30 ), 0, false, 0, 0 ) == 29 );
