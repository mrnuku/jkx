// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/ThermalRoll.h"

static_assert( !jkx::ThermalRollSP( 0.7f, 39.0f ) );
static_assert( !jkx::ThermalRollSP( 1.0f, 40.0f ) );
static_assert( jkx::ThermalRollSP( 0.71f, 39.99f ) );
static_assert( jkx::ThermalRollSP( 1.0f, -80.0f ) );
static_assert( jkx::ThermalLeadSP( 16, 0.0f ) == 26 );
static_assert( jkx::ThermalLeadSP( 16, 0.49f ) == 19 );
static_assert( jkx::ThermalLeadSP( 16, 1.0f ) == 10 );
static_assert( !jkx::ThermalSupportSP( 1.0f, -5.0f, -10.0f ) );
static_assert( jkx::ThermalSupportSP( 0.5f, 0.0f, 11.0f ) );
static_assert( jkx::ThermalSupportSP( 0.5f, 1.0f, 10.0f ) );
static_assert( !jkx::ThermalSupportSP( 0.5f, 1.0f, 10.01f ) );
static_assert( jkx::ThermalOverbounceSP( true ) == 1.001f );
static_assert( jkx::ThermalOverbounceSP( false ) == 1.5f );
static_assert( jkx::ThermalRollDampingSP( true ) == 0.9f );
static_assert( jkx::ThermalRollDampingSP( false ) == 0.975f );
