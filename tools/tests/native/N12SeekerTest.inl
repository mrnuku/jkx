// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/SeekerPolicy.h"

static_assert( jkx::SeekerCandidate( false, false, 1024.0f * 1024.0f, jkx::SEEKER_BEST_DISTANCE ) );
static_assert( jkx::SeekerCandidate( false, false, 100, 100 ) );
static_assert( !jkx::SeekerCandidate( true, false, 1, 100 ) );
static_assert( !jkx::SeekerCandidate( false, true, 1, 100 ) );
static_assert( !jkx::SeekerStrafe( 0.9f ) && jkx::SeekerStrafe( 0.91f ) );
static_assert( jkx::SeekerHeight( 8, 2 ) == 8 );
static_assert( jkx::SeekerHeight( 8, -30 ) == -8 );
static_assert( jkx::SeekerHeight( 8, 30 ) == 16 );
static_assert( jkx::SeekerHunt( true, true, 10, 10, 6400 ) == jkx::seekerHunt_t::HOLD );
static_assert( jkx::SeekerHunt( true, true, 10, 11, 6400 ) == jkx::seekerHunt_t::STRAFE );
static_assert( jkx::SeekerHunt( true, true, 10, 10, 6401 ) == jkx::seekerHunt_t::ADVANCE );
static_assert( jkx::SeekerHunt( true, false, 10, 11, 6401 ) == jkx::seekerHunt_t::ROUTE );
static_assert( jkx::SeekerHunt( false, true, 10, 11, 6401 ) == jkx::seekerHunt_t::HOLD );
