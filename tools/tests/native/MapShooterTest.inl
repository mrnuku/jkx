// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/MapShooterPolicy.h"

static_assert( jkx::SHOOTER_LINK_DELAY_MP == 500 );
static_assert( jkx::ShooterDeviation( 0.0f ) == 1.0f );
static_assert( jkx::ShooterDeviation( -2.5f ) == -2.5f );
static_assert( jkx::ShooterVertical( 0, -1, 0 ) == 1 );
static_assert( jkx::ShooterVertical( 0, -2, 0 ) == -1 );
static_assert( jkx::ShooterVertical( 1, -2, 0 ) == 0 );
static_assert( jkx::ShooterVertical( 0, -1, 2 ) == 0 );
static_assert( jkx::ShooterAxis( 0, 0, 1 ) == 0 );
static_assert( jkx::ShooterAxis( 1, 0, 0 ) == 1 );
static_assert( jkx::ShooterAxis( 0.5f, 0.5f, 0.1f ) == 2 );
