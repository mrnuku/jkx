// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/ai/BotFirePolicy.h"

static_assert( jkx::BotWeaponSlotMP( false, 0 ) == 12 );
static_assert( jkx::BotWeaponSlotMP( true, 0 ) == 15 );
static_assert( jkx::BotWeaponSlotMP( true, 1 ) == 12 );
static_assert( jkx::BotWeaponSlotMP( true, 14 ) == 14 );
static_assert( jkx::BotWeaponSlotMP( true, 15 ) == 13 );
static_assert( !jkx::BotWeaponSelectableMP( 14, true, 39, true, 700 ) );
static_assert( jkx::BotWeaponSelectableMP( 14, true, 40, true, 700 ) );
static_assert( !jkx::BotWeaponSelectableMP( 9, true, 1, true, 700 ) );
static_assert( !jkx::BotWeaponSelectableMP( 9, false, 1, false, 500 ) );
static_assert( jkx::BotWeaponSelectableMP( 9, false, 1, true, 699 ) );

static_assert( jkx::BotCombatHalfAngleMP( 8, 128, false ) == 20 );
static_assert( jkx::BotCombatHalfAngleMP( 9, 127, false ) == 40 );
static_assert( jkx::BotCombatHalfAngleMP( 1, 128, false ) == 30 );
static_assert( jkx::BotCombatHalfAngleMP( 8, 128, true ) == 80 );
static_assert( jkx::BotCombatHalfAngleMP( 4, 127, true ) == 160 );

static_assert( jkx::BotThermalFireMP( 512, -1, false ) == jkx::botFire_t::primary );
static_assert( jkx::BotThermalFireMP( 513, -1, false ) == jkx::botFire_t::secondary );
static_assert( jkx::BotThermalFireMP( 800, -1, false ) == jkx::botFire_t::primary );
static_assert( jkx::BotThermalFireMP( 64, 1, false ) == jkx::botFire_t::release );
static_assert( jkx::BotThermalFireMP( 250, 499, true ) == jkx::botFire_t::secondary );
static_assert( jkx::BotThermalFireMP( 250, 500, true ) == jkx::botFire_t::release );
static_assert( jkx::BotThermalFireMP( 2500, 4000, false ) == jkx::botFire_t::release );
static_assert( jkx::BotPrimaryChargeMP( jkx::botFire_t::primary, 4, 500, 500 ) == jkx::botFire_t::release );
static_assert( jkx::ShouldSecondaryFire( 0, 100, 2, 500, 500, 0 ) == jkx::botFire_t::secondary );
static_assert( jkx::ShouldSecondaryFire( 8, 250, 2, -1, 0, 0 ) == jkx::botFire_t::primary );
static_assert( jkx::ShouldSecondaryFire( 8, 250, 2, 100, 0, 30 ) == jkx::botFire_t::primary );
static_assert( jkx::ShouldSecondaryFire( 8, 250, 2, 5001, 0, 30 ) == jkx::botFire_t::release );
