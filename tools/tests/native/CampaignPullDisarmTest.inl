// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/PullDisarm.h"
#include "src/game/jkx/sp/DeathDrops.h"
#include "src/game/jkx/sp/NPCInventory.h"

static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 1, 1, false, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 2, 0, true, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 3, -1, false, false, false ) );
static_assert( jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 2, 1, true, false, false ) );
static_assert( jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 2, 1, false, true, true ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 3, 1, true, true, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER, 3, 1, true, false, true ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_SABER, 3, 1, true, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_MELEE, 3, 1, true, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_THERMAL, 3, 1, false, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_NONE, 3, 1, false, false, false ) );
static_assert( !jkx::PullDisarmsSP( jkx::weapon_t::WP_CONCUSSION, 3, 1, true, false, false ) );
static_assert( jkx::PullDisarmsSP( jkx::weapon_t::WP_BLASTER_PISTOL, 2, 1, true, false, false ) );
static_assert( jkx::DeathDropCount( jkx::weapon_t::WP_BLASTER_PISTOL, true, false ) == -1 );
static_assert( jkx::PullWeaponLiftSP( -100 ) == 150 && jkx::PullWeaponLiftSP( 50 ) == 150 &&
			   jkx::PullWeaponLiftSP( 51 ) == 153 );
static_assert( !jkx::CanRecoverDrop( 2999, false ) && jkx::CanRecoverDrop( 3000, false ) &&
			   !jkx::CanRecoverDrop( 3000, true ) );
// Unarmed NPCs can recover their weapon even with a full reserve.
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, true, false, true, 300, 10, 15 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, false, false, true, 300, 10, 15 ) == 300 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, false, false, true, 100, 10, 15 ) == 115 );
