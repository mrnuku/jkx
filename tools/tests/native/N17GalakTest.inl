// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/GalakPolicy.h"
#include "../../../src/game/jkx/ai/Suppression.h"

static_assert( jk2::GalakSmack( false, 6399, 0.31f ) );
static_assert( !jk2::GalakSmack( true, 6399, 1 ) );
static_assert( !jk2::GalakSmack( false, 6400, 1 ) );
static_assert( !jk2::GalakSmack( false, 6399, 0.3f ) );
static_assert( !jk2::GalakLaser( 25, 300 * 300, 1, false, false, 0 ) );
static_assert( jk2::GalakLaser( 26, 300 * 300, 1, false, false, 0 ) );
static_assert( !jk2::GalakLaser( 26, 256 * 256, 1, false, false, 0 ) );
static_assert( !jk2::GalakLaser( 26, 448 * 448, 1, false, false, 0 ) );
static_assert( jk2::GalakLaser( 26, 500 * 500, 1, false, true, 10 ) );
static_assert( !jk2::GalakLaser( 26, 500 * 500, 1, true, true, 10 ) );
static_assert( jk2::GalakAlternate( false, 20, true, true, true ) );
static_assert( !jk2::GalakAlternate( true, 20, false, true, true ) );
static_assert( jk2::GalakAlternate( true, 20, false, false, true ) );
static_assert( jk2::GalakAlternate( false, 448 * 448 + 1, false, true, true ) );
static_assert( !jk2::GalakAlternate( false, 448 * 448, false, true, true ) );
// Squad admission owns its own personal and group sight clocks.
static_assert( jkx::CoverFireDistance( true, 10000, 256 * 256, 512 * 512 ) );
static_assert( !jkx::CoverFireDistance( false, 5001, 128 * 128, 256 * 256 + 1 ) );
static_assert( jkx::SuppressiveFire( false, 5000, 128 * 128, 300 * 300 ) );
static_assert( !jkx::SuppressiveFire( false, 5001, 128 * 128, 300 * 300 ) );
static_assert( jkx::SuppressiveFire( true, 9999, 256 * 256, 512 * 512 ) );
static_assert( !jkx::SuppressiveFire( true, 10000, 256 * 256, 0 ) );
static_assert( jk2::GalakLobSpeed( 0 ) == 1500 && jk2::GalakLobSpeed( 1 ) == 200 && jk2::GalakLobSpeed( 6 ) == 700 );
static_assert( !jk2::GalakGloat( true, 4097, 100, 100 ) );
static_assert( jk2::GalakGloat( true, 4097, 101, 100 ) );
static_assert( jk2::GalakGloat( true, 4096, 100, 100 ) );
static_assert( jk2::GalakGloat( false, 4097, 100, 100 ) );
