// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/SeekerPolicy.h"

static_assert( jkx::SeekerScansActor( false, true, false ) );
static_assert( !jkx::SeekerScansActor( false, false, true ) );
static_assert( jkx::SeekerScansActor( true, false, true ) );
static_assert( !jkx::SeekerScansActor( true, false, false ) );
static_assert( !jkx::SeekerRetains( true, 0, false ) );
static_assert( !jkx::SeekerRetains( true, 1, true ) );
static_assert( !jkx::SeekerRetains( false, 1, false ) );
static_assert( jkx::SeekerRetains( true, 1, false ) );
static_assert( jkx::SeekerOrbit( 6399 ) && !jkx::SeekerOrbit( 6400 ) );
static_assert( jkx::SeekerThrust( 0 ) == 10 && jkx::SeekerThrust( 2 ) == 14 );
static_assert( jkx::SeekerRanged( true, false, 0, true ) == jkx::seekerShot_t::WAIT );
static_assert( jkx::SeekerRanged( false, false, 1, true ) == jkx::seekerShot_t::FIRE );
static_assert( jkx::SeekerRanged( true, true, 0, false ) == jkx::seekerShot_t::EXHAUSTED );
static_assert( jkx::SeekerRanged( true, true, 1, false ) == jkx::seekerShot_t::WAIT );
static_assert( jkx::SeekerRanged( true, true, 1, true ) == jkx::seekerShot_t::FIRE );
static_assert( jkx::SeekerMoveToGoal( true, true ) );
static_assert( !jkx::SeekerMoveToGoal( false, true ) );
static_assert( jkx::SeekerMoveToGoal( false, false ) );
