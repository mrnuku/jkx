// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/GalakShield.h"
#include "src/game/jkx/sp/camera/TimeView.h"

static_assert( jk2::GalakBands( 0 ) == 0 && jk2::GalakBands( 49 ) == 0 && jk2::GalakBands( 50 ) == 1 );
static_assert( jk2::GalakBands( 500 ) == 10 && jk2::GalakBands( 991 ) == 20 && jk2::GalakBands( 2000 ) == 20 );
static_assert( jk2::GalakRadius( 0 ) == 0.5f && jk2::GalakHeight( 0 ) == 0 );
static_assert( jk2::GalakRadius( 0.5f ) == 69.4375f && jk2::GalakHeight( 0.5f ) == -16.875f );
static_assert( jk2::GalakRadius( 1 ) == 0 && jk2::GalakHeight( 1 ) == -90 );
static_assert( jk2::GalakRipple( 0 ) == 0.08f && jk2::GalakRipple( 999 ) > 0 && jk2::GalakRipple( 1000 ) == 0 );
static_assert( jkx::MatrixFocusScaleJK3SP( 500 ) == 1 && jkx::MatrixFocusScaleJK3SP( 750 ) == 0.5f );
static_assert( jkx::MatrixFocusScaleJK3SP( 1000 ) == 0 && jkx::MatrixFocusScaleJK3SP( 1001 ) == 0 );
