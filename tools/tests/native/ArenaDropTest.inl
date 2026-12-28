// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DeathDrops.h"
#include "../../../src/game/jkx/jk3mp/FallerMotion.h"

static_assert( !jkx::FallerImpact( -100.0f, 201, 200 ) );
static_assert( !jkx::FallerImpact( -101.0f, 200, 200 ) && jkx::FallerImpact( -101.0f, 201, 200 ) );
static_assert( !jkx::SmoothFaller( true, 0.0f ) && jkx::SmoothFaller( false, 18000.0f ) );
static_assert( !jkx::SmoothFaller( false, 18001.0f ) );
static_assert( jkx::GeneralModelBlendJK3MP( false, 18000, 0.5f ) == 0.25f );
static_assert( jkx::GeneralModelBlendJK3MP( false, 18001, 0.5f ) == 1.0f );
static_assert( jkx::GeneralModelBlendJK3MP( true, 4, 0.5f ) == 1.0f );
static_assert( jkx::GeneralModelBlendJK3MP( false, 4, 3.0f ) == 1.5f );
static_assert( !jkx::StartFallerFigure( 0, false ) && jkx::StartFallerFigure( 1, false ) );
static_assert( jkx::StartFallerFigure( 2, false ) && !jkx::StartFallerFigure( 2, true ) );
static_assert( jkx::FallerFigureVelocityScale( false ) == 20.0f && jkx::FallerFigureVelocityScale( true ) == 0.0f );

static_assert( jkx::TossCount( 1, 150, false ) == 100 );
static_assert( jkx::TossCount( 1, 17, false ) == 17 );
static_assert( !jkx::TossCount( 1, 150, true ) );
static_assert( !jkx::TossCount( 2, 100, false ) && !jkx::TossCount( 7, -1, false ) );
static_assert( jkx::LaunchPitch( 10, false ) == -90 && jkx::LaunchRoll( 10, true ) == -90 );
static_assert( jkx::LaunchPitch( 11, true ) == -90 && jkx::LaunchRoll( 11, false ) == 0 );
static_assert( jkx::LaunchPitch( 1, false ) == 0 && jkx::LaunchRoll( 1, true ) == -90 );
static_assert( jkx::LaunchRoll( 4, true ) == 0 && jkx::LaunchRoll( 9, false ) == 0 );
static_assert( jkx::LaunchPitch( 0, true ) == -90 && jkx::LaunchRoll( 0, true ) == 0 );
static_assert( jkx::LaunchPitch( 0, false ) == 0 && jkx::LaunchRoll( 0, false ) == -90 );
static_assert( jkx::FirstWeaponJK3MP( 0 ) == -1 );
static_assert( jkx::FirstWeaponJK3MP( 8191 ) == 12 );
static_assert( jkx::FirstWeaponJK3MP( 7 ) == 2 && jkx::FirstWeaponJK3MP( 3 ) == 0 );
static_assert( jkx::FirstWeaponJK3MP( ( 1 << 8 ) | ( 1 << 4 ) ) == 4 );
static_assert( jkx::PowerupDeadlineMP( 1999, 0, 1 ) == 2000 );
static_assert( jkx::PowerupDeadlineMP( 1999, 4000, 1 ) == 5000 );
