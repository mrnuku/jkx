// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberImpact.h"
#include "src/game/jkx/jk3mp/SaberContact.h"

namespace jkx {
static_assert( !SecondBladeStyleJK3( 7, 0 ) && SecondBladeStyleJK3( 1, 1 ) );
static_assert( SaberSeverGateJK3( false, true, true, false ) );
static_assert( !SaberSeverGateJK3( true, true, true, false ) );
static_assert( !SaberSeverGateJK3( false, true, false, true ) );
static_assert( SaberImpulseBitMP( 0, false, 1 ) == 1 && SaberImpulseBitMP( 8, false, 1 ) == 2 );
static_assert( SaberImpulseBitMP( 2, true, 1 ) == 4 && SaberImpulseBitMP( 10, true, 1 ) == 8 );
static_assert( !SaberImpulseBitMP( 2, true, 0 ) );
static_assert( SaberVelocityScaleMP( 4, 0, 3 ) == 0 && SaberVelocityScaleMP( 5, 0, 3 ) == 3 );
static_assert( SaberVelocityScaleMP( 2, 0.5f, 3 ) == 1.5f );
static_assert( SaberImpulseStrengthSP( 300, 0.125f ) == 25 && SaberImpulseStrengthSP( 99, 2 ) == 60 );
static_assert( SaberImpulseStrengthSP( 5, 0.5f ) == 2 );
static_assert( SaberSplashHeldJK3( false, true, false ) && SaberSplashHeldJK3( false, false, true ) );
static_assert( !SaberSplashHeldJK3( false, false, false ) && SaberSplashHeldJK3( true, false, false ) );
static_assert( SaberSplashScaleJK3( 0, 64 ) == 0 && SaberSplashScaleJK3( 16, 64 ) == 0.25f );
static_assert( SaberSplashScaleJK3( 64, 64 ) == 1 && SaberSplashScaleJK3( 65, 64 ) == 0 );
static_assert( !SaberSplashFallJK3( 50, 5, 64, true ) && SaberSplashFallJK3( 51, 5, 64, false ) );
static_assert( !SaberSplashFallJK3( 51, 32, 64, false ) && SaberSplashFallJK3( 51, 32, 64, true ) );
static_assert( SaberRateJK3MP( LS_T1_BR__R, 1, 2, false, 100, 0, 0, true ) == 10 );
static_assert( SaberPowerJK3MP( LS_T1_BR__R, 3, 100, 100 ) == 3 && SaberPowerJK3MP( LS_R_T2B, 6, 100, 100 ) == 2 );
static_assert( SaberPowerJK3MP( LS_D1_B_, 4, 100, 100 ) == 4 && SaberPowerJK3MP( LS_V1_BR, 4, 100, 100 ) == 1 );
static_assert( SaberPowerJK3MP( LS_REFLECT_LL, 2, 100, 100 ) == 1 );
static_assert( SaberRateJK3MP( LS_T1_BR__R, 1, 2, false, 100, 0, 0 ) == 0 );
static_assert( SaberTraceDamageJK3MP( LS_T1_BR__R, 2, 100, 0, 200, 0, 0, true ) == 60 );
static_assert( !SaberTraceDamageJK3MP( LS_T1_BR__R, 2, 100, 0, 200, 100, 0, true ) );
} // namespace jkx
