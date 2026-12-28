// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Fighter.h"

static_assert( jkx::FighterLookOverrideJK3( false, true, false ) );
static_assert( !jkx::FighterLookOverrideJK3( false, false, false ) );
static_assert( jkx::FighterLookOverrideJK3( true, false, false ) );
static_assert( !jkx::FighterLookOverrideJK3( true, true, true ) );
static_assert( !jkx::FighterYawInputJK3( false, true, 0.1f, 100 ) );
static_assert( jkx::FighterYawInputJK3( false, true, 0.11f, 0 ) );
static_assert( !jkx::FighterYawInputJK3( true, true, 0.11f, 0 ) );
static_assert( jkx::FighterYawInputJK3( true, true, 0.11f, 50 ) );
static_assert( !jkx::FighterYawInputJK3( false, false, 1, 0 ) );

// Use the status word written by the fighter damage snapshot.
static_assert( jkx::FighterEngineLimitJK3MP( 1000, 0x40 ) == 1000 );
static_assert( jkx::FighterEngineLimitJK3MP( 1000, 0x02 ) == 600 );
static_assert( jkx::FighterEngineLimitJK3MP( 1000, 0x20 ) == 800 );
static_assert( jkx::FighterEngineLimitJK3MP( 1000, 0x22 ) == 800 );
static_assert( jkx::FighterFaultScaleJK3MP( 0, 1000, true, false ) == 0.25f );
static_assert( jkx::FighterFaultScaleJK3MP( 375, 1000, true, false ) == 0.5f );
static_assert( jkx::FighterFaultScaleJK3MP( 900, 1000, true, false ) == 1 );
static_assert( jkx::FighterFaultScaleJK3MP( 0, 1000, true, true ) == 1 );
static_assert( jkx::FighterFaultScaleJK3MP( 0, 1000, false, false ) == 1 );

static_assert( jkx::FighterFrictionJK3( false, 50, 1, 0.125f, false ) == 0.5f );
static_assert( jkx::FighterFrictionJK3( false, 200, 1, 0.125f, false ) == 0.75f );
static_assert( jkx::FighterFrictionJK3( true, 50, 1, 0.125f, false ) == 0.25f );
static_assert( jkx::FighterFrictionJK3( true, 50, 1, 0.125f, true ) == 1 );
static_assert( jkx::FighterFrictionJK3( true, 0.75f, 1, 0.125f, true ) == 0 );
