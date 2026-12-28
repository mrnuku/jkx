// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/ProbeFlight.h"

static_assert( jkx::RemoteHeight( 20, 2, true ) == 20 && jkx::RemoteHeight( 20, 3, true ) == 25 );
static_assert( jkx::RemoteHeight( 0, -25, true ) == -120 && jkx::RemoteHeight( 0, 25, true ) == 120 );
static_assert( jkx::RemoteHeight( 4, 24, false ) == 4 && jkx::RemoteHeight( 4, 25, false ) == 14 );
static_assert( jkx::RemoteThrust( 8000.9f, 6400, true, 0 ) == 0 && jkx::RemoteThrust( 8001, 6400, true, 0 ) == 10 );
static_assert( jkx::RemoteThrust( 4799, 6400, false, 1 ) == -15 && jkx::RemoteThrust( 4800, 6400, false, 2 ) == 20 );
static_assert( jkx::RemoteThrust( 4799, 6400, true, 1 ) == 0 );
