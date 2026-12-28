// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/gamesys/View.h"

static_assert( jkx::FallTiltSP( 0, 0, false ) == 0 );
static_assert( jkx::FallTiltSP( 800, 600, false ) == 0.5f );
static_assert( jkx::FallTiltSP( 800, 600, true ) == 1 );
static_assert( jkx::FallTiltSP( 800, 200, true ) == 0.5f );

static_assert( jkx::ChaseStiffness( 90, 0 ) == 0 );
static_assert( jkx::ChaseStiffness( 16, 16 ) == 0 );
static_assert( jkx::ChaseStiffness( 32, 16 ) == 0.5f );
static_assert( jkx::ChaseStiffness( 41, 16 ) == 0.75f );
static_assert( jkx::ChaseDamping( false, 0, 89, 0.75f ) == 0 );
static_assert( jkx::ChaseDamping( false, 0.5f, -89, 0 ) == 1 );
static_assert( jkx::ChaseDamping( true, 0.5f, -89, 0 ) < 1 );
static_assert( jkx::ChaseDamping( true, 0.5f, 0, 0.5f ) == 0.75f );
