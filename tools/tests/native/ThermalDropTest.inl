// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/ThermalDrop.h"

static_assert( jkx::PrimedThermalSP( jkx::weapon_t::WP_THERMAL, 10, 10 ) );
static_assert( !jkx::PrimedThermalSP( jkx::weapon_t::WP_THERMAL, 9, 10 ) );
static_assert( !jkx::PrimedThermalSP( jkx::weapon_t::WP_THERMAL, 0, 0 ) );
static_assert( !jkx::PrimedThermalSP( jkx::weapon_t::WP_BLASTER, 10, 10 ) );
static_assert( jkx::thermalDropChargeSP == 100 );
static_assert( jkx::ThermalDelaySP( 100, 101, 0 ) == 0 );
static_assert( jkx::ThermalDelaySP( 100, 100, 0 ) == 700 );
static_assert( jkx::ThermalDelaySP( 100, 99, 0 ) == 700 );
static_assert( jkx::ThermalDelaySP( 100, 0, 300 ) == 300 );
