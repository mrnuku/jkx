// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/vehicle/Hyperspace.h"
static_assert( jkx::ForcedHeadingJK3MP( 100, 0, 100, true ) == jkx::forcedHeadingMP_t::None );
static_assert( jkx::ForcedHeadingJK3MP( 100, 0, 101, true ) == jkx::forcedHeadingMP_t::Boundary );
static_assert( jkx::ForcedHeadingJK3MP( 100, 0, 101, false ) == jkx::forcedHeadingMP_t::Hold );
static_assert( jkx::ForcedHeadingJK3MP( 100, 10, 101, false ) == jkx::forcedHeadingMP_t::Hold );
static_assert( jkx::ForcedHeadingJK3MP( 100, 10, 101, true ) == jkx::forcedHeadingMP_t::Jump );
static_assert( jkx::ForcedHeadingJK3MP( 4010, 10, 4011, true ) == jkx::forcedHeadingMP_t::Boundary );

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
