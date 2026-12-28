// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/DroidPain.h"

static_assert( jkx::DroidPain( true, false, 1, 2, true, true ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPain( false, false, 1, 0, false, true ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPain( false, true, 29, 0, false ) == jkx::droidPain_t::Head );
static_assert( jkx::DroidPain( false, true, 30, 0, false ) == jkx::droidPain_t::Spin );
static_assert( jkx::DroidPain( false, true, 29, 2, false ) == jkx::droidPain_t::None );
static_assert( jkx::DroidPain( true, false, 50, 0, true ) == jkx::droidPain_t::None );
static_assert( !jkx::IgnoreDroidPainSP( false, true ) && jkx::IgnoreDroidPainSP( true, true ) );
static_assert( jkx::DroidTurn( -21 )[ 10 ] == 'L' && jkx::DroidTurn( 21 )[ 10 ] == 'R' );
static_assert( jkx::DroidTurn( -20 )[ 5 ] == 'R' && jkx::DroidTurn( 20 )[ 5 ] == 'R' );
static_assert( jkx::DroidChatterCount( false, true ) == 2 && jkx::DroidChatterCount( true, false ) == 4 );
static_assert( jkx::DroidChatterCount( false, false ) == 3 );
