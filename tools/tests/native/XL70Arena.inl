// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Steering.h"

static_assert( jkx::FlightProjectionJK3MP( 0, 0 ) == 0 );
static_assert( jkx::FlightProjectionJK3MP( -3, 10 ) == 0 );
static_assert( jkx::FlightProjectionJK3MP( 5, 10 ) == .5f );
static_assert( jkx::FlightProjectionJK3MP( 11, 10 ) == 1 );
static_assert( !jkx::FlightCrossingJK3MP( -.35f ) && !jkx::FlightCrossingJK3MP( .35f ) );
static_assert( jkx::FlightCrossingJK3MP( 0 ) );
static_assert( jkx::FlightArcJK3MP( 90, 0, 0 ) == 90 );
static_assert( jkx::FlightArcJK3MP( 90, -1, 0 ) == -90 );
static_assert( jkx::FlightArcJK3MP( 90, -1, 1 ) == -45 );
static_assert( jkx::FlightArcJK3MP( 90, -1, 2 ) == 90 );
static_assert( jkx::FlightArcJK3MP( 90, -1, 3 ) == 45 );
