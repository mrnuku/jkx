#include "../../../src/game/jkx/jk3mp/vehicle/Hyperspace.h"

static_assert( !jkx::BoundaryScanJK3MP( 0, 0 ) );
static_assert( jkx::BoundaryScanJK3MP( 600, 2500 ) );
static_assert( jkx::BoundaryScanJK3MP( 2500, 2500 ) );
static_assert( !jkx::BoundaryScanJK3MP( 2501, 2500 ) );
static_assert( !jkx::FlightTransferJK3MP( false, true, 3000 ) );
static_assert( !jkx::FlightTransferJK3MP( true, false, 3000 ) );
static_assert( !jkx::FlightTransferJK3MP( true, true, 2999 ) );
static_assert( jkx::FlightTransferJK3MP( true, true, 3000 ) );
static_assert( jkx::FlightTransferJK3MP( true, true, 3999 ) );
static_assert( !jkx::FlightTransferJK3MP( true, true, 4000 ) );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 0, false, 3000 ) == 0 );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 100, false, 3099 ) == 0 );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 100, true, 3100 ) == 0 );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 100, false, 3100 ) == 160 );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 100, false, 3259 ) == 1 );
static_assert( jkx::HyperKnockbackRemainingJK3MP( 100, false, 3260 ) == 0 );
