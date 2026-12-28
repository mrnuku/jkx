// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/SpeedTrail.h"

static_assert( jkx::SpeedFadeSP( -1 ) == 0 && jkx::SpeedFadeSP( 0 ) == 1 );
static_assert( jkx::SpeedFadeSP( 74 ) > 0 && jkx::SpeedFadeSP( 75 ) == 0 );
static_assert( jkx::SpeedSpacingMP( 0 ) == 0 && jkx::SpeedSpacingMP( 320 ) == 7 );
static_assert( jkx::SpeedImage( true, false, false, true, false, false ) );
static_assert( !jkx::SpeedImage( true, true, false, true, false, false ) );
static_assert( !jkx::SpeedImage( true, false, true, true, false, true ) );
static_assert( !jkx::SpeedImage( true, true, true, false, true, false ) );
static_assert( jkx::SpeedImage( true, true, true, false, false, false ) );

static_assert( jkx::SpeedImage( false, false, true, false, false, false ) );
static_assert( !jkx::SpeedImage( false, false, false, true, false, false ) );
static_assert( jkx::SpeedChannel( 1, 0.5f ) == 127.0f / 255.0f );

#include "src/game/jkx/sp/camera/TimeView.h"
static_assert( jkx::MatrixPeriodSP( 2501, false, 2 ) == 1250 );
static_assert( jkx::MatrixPeriodSP( 2501, false, 1 ) == 2501 );
static_assert( jkx::MatrixPeriodSP( 10000, true, 0 ) == 1000 );
static_assert( jkx::MatrixPhaseSP( 1250, 1250 ) == 1250 );
static_assert( jkx::MatrixPhaseSP( 1251, 1250 ) == 1 );
