// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/RiderPose.h"

// Obstruction lasts 200 ms beyond the last failed fit, or until ejection.
static_assert( jkx::RiderSolidDeadlineJK3MP( true, true, 10, 0 ) == 210 );
static_assert( jkx::RiderSolidDeadlineJK3MP( true, true, 90, 210 ) == 290 );
static_assert( jkx::RiderSolidDeadlineJK3MP( true, false, 289, 290 ) == 290 );
static_assert( jkx::RiderSolidDeadlineJK3MP( true, false, 290, 290 ) == 0 );
static_assert( jkx::RiderSolidDeadlineJK3MP( false, false, 100, 290 ) == 0 );

// GRAB, MISS, both attacker and victim requests, but never a melee kick.
static_assert( jkx::GrappleHoldJK3MP( 0, 3, 3, 80, 120, 80 ) );
static_assert( jkx::GrappleHoldJK3MP( 1, 3, 3, 80, 120, 90 ) );
static_assert( jkx::GrappleHoldJK3MP( 2, 3, 3, 80, 120, 100 ) );
static_assert( jkx::GrappleHoldJK3MP( 5, 3, 3, 80, 120, 119 ) );
static_assert( !jkx::GrappleHoldJK3MP( 6, 3, 3, 80, 120, 100 ) );
static_assert( !jkx::GrappleHoldJK3MP( 5, 3, 3, 80, 120, 120 ) );
static_assert( !jkx::GrappleHoldJK3MP( 5, 3, 2, 80, 120, 119 ) );
static_assert( !jkx::GrappleHoldJK3MP( 5, 3, 4, 80, 120, 119 ) );
