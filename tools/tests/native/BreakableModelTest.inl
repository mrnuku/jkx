// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/BreakablePolicy.h"

static_assert( jkx::ModelUse( 32, false ) == jkx::modelUse_t::BREAK );
static_assert( jkx::ModelUse( 64, false ) == jkx::modelUse_t::SCRIPT );
static_assert( jkx::ModelUse( 96, false ) == jkx::modelUse_t::TOGGLE );
static_assert( jkx::ModelUse( 96, true ) == jkx::modelUse_t::TARGET3 );
static_assert( jkx::ModelDeathFlags( 15, true ) == 8 );
static_assert( jkx::ModelDeathFlags( 2052, false ) == 2052 );
static_assert( !jkx::KeepBrokenModel( 8, true ) );
static_assert( !jkx::KeepBrokenModel( 4, false ) );
static_assert( jkx::KeepBrokenModel( 4, true ) );
static_assert( jkx::BreakableSplashHeight( -4, 28 ) == 0 );
static_assert( jkx::BreakableSplashHeight( -3, 29 ) == 13 );
static_assert( jkx::CargoDropOffset( 0, false, -1 ) == 8 );
static_assert( jkx::CargoDropOffset( 0, true, 1 ) == 24 );
static_assert( jkx::CargoDropOffset( 1, false, -1 ) == -24 );
static_assert( jkx::CargoDropOffset( 1, true, 0 ) == 16 );
static_assert( jkx::CargoDropOffset( 2, false, 1 ) == -8 );
static_assert( jkx::CargoDropOffset( 2, true, 0 ) == -16 );
static_assert( jkx::CargoDropOffset( 3, false, 0 ) == 16 );
static_assert( jkx::CargoDropOffset( 3, true, 0 ) == -16 );

static_assert( jkx::ReplicatorHealth( 61, 100 ) == 66 );
static_assert( jkx::ReplicatorHealth( 99, 100 ) == 100 );
static_assert( jkx::ReplicatorHealth( 110, 100 ) == 100 );
