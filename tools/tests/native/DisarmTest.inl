// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/weapon/Disarm.h"

static_assert( jkx::DisarmedWeaponsSP( 7, 0, jkx::weapon_t::WP_BRYAR_PISTOL ) == 6 );
static_assert( jkx::DisarmedWeaponsSP( 7, 1, jkx::weapon_t::WP_BLASTER ) == 5 );
static_assert( jkx::DisarmedWeaponsSP( 0x1004, 12, jkx::weapon_t::WP_STUN_BATON ) == 4 );
static_assert( jkx::DisarmedWeaponsSP( 0x204, 9, jkx::weapon_t::WP_THERMAL ) == 0x204 );
static_assert( jkx::DisarmedWeaponsSP( 7, -1, jkx::weapon_t::WP_NONE ) == 7 );
