// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberTraceSettings.h"
#include "../../../src/game/jkx/mp/SaberFacing.h"

static_assert( jkx::SaberWidthJK3MP( 3, 5, true, true, 3, false ) == 2.0f );
static_assert( jkx::SaberWidthJK3MP( 3, 0, true, false, 1, false ) == 4.5f );
static_assert( jkx::SaberWidthJK3MP( 3, 1, true, false, 3, false ) == 7.5f );
static_assert( jkx::SaberWidthJK3MP( 3, 1, false, true, 1, false ) == 2.5f );
static_assert( jkx::SaberWidthJK3MP( 3, 1, false, true, 2, true ) == 2.5f );
static_assert( jkx::SaberWidthJK3MP( 5, 1, false, false, 2, false ) == 2.0f );
static_assert( jkx::SaberWidthJK3MP( 3, -2, false, false, 1, true ) == 0.0f );
static_assert( !jkx::SaberBladeFacesJK3MP( true, true ) );
static_assert( !jkx::SaberBladeFacesJK3MP( false, false ) );
static_assert( jkx::SaberBladeFacesJK3MP( false, true ) );
static_assert( jkx::SaberBlockFacing( 3, 0.2f, false, true, 0, false ) );
static_assert( !jkx::SaberBlockFacing( 3, 0.2f, false, true, 0, true ) );
static_assert( !jkx::SaberBlockFacing( 2, 0.2f, false, true, 0, false ) );
