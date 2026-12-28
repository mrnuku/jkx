// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/ThermalCylinder.h"

static_assert( jkx::ImpactDelayJK3( 0, 2, 0, 700 ) == 0 );
static_assert( jkx::ImpactDelayJK3( 1, 2, 0, 700 ) == 350 );
static_assert( jkx::ImpactVisibleJK3( 0, 2000 * 2000 ) );
static_assert( jkx::ImpactVisibleJK3( 550, 550 * 550 ) );
static_assert( !jkx::ImpactVisibleJK3( 550, 550 * 550 + 1 ) );
static_assert( jkx::ThermalRadius( 100.0f, 0.5f, 90.0f, 0.5f ) == 75.125f );
