// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/MineMonsterPolicy.h"

// N14MineTest covers all four bite rolls and the wake and bite boundaries.
static_assert( jkx::MinePainDuration( 9 ) == 0 && jkx::MinePainDuration( 10 ) == 1350 );
static_assert( jkx::MineRunSP( true, true, false ) && !jkx::MineRunSP( true, true, true ) );
static_assert( !jkx::MineRunSP( true, false, false ) && !jkx::MineRunSP( false, true, false ) );
static_assert( jkx::MineReachedSP( false, 130 * 130, false, true ) );
static_assert( !jkx::MineReachedSP( true, 128 * 128, false, true ) );
static_assert( jkx::MineReachedSP( true, 128 * 128 - 1, false, true ) );
static_assert( jkx::MineReachedSP( true, 130 * 130, true, true ) );
static_assert( !jkx::MineWeaponAllowsSP( false, jkx::weapon_t::WP_SABER ) );
static_assert( jkx::MineWeaponAllowsSP( true, jkx::weapon_t::WP_MELEE ) );
static_assert( !jkx::MineWeaponAllowsSP( true, jkx::weapon_t::WP_TUSKEN_STAFF ) );
static_assert( !jkx::MineWeaponAllowsSP( true, jkx::weapon_t::WP_TUSKEN_RIFLE ) );
static_assert( !jkx::MineWeaponAllowsSP( true, jkx::weapon_t::WP_NOGHRI_STICK ) );
