// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Attack.h"

namespace {
using npcAttackWeapon_t = jkx::weapon_t;
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_DISRUPTOR, false, true, 0, 0, 16 ) == 4096 );
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_TUSKEN_RIFLE, false, true, 0, 0, 16 ) == 1024 );
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_TUSKEN_RIFLE, true, true, 0, 0, 16 ) == 4096 );
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_TUSKEN_RIFLE, true, true, 128, 0, 16 ) == 128 );
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_SABER, true, false, 0, 0, 16 ) == 48 );
static_assert( jkx::NPCWeaponRange( npcAttackWeapon_t::WP_SABER, false, false, 0, 40, 16 ) == 64 );
static_assert( jkx::NPCCheckAttack( 2, 0, 0.5f, 50, 50 ) );
static_assert( !jkx::NPCCheckAttack( 2, 0.5f, 0.5f, 50, 50 ) );
static_assert( !jkx::NPCCheckAttack( 5, 1, 0, 49, 50 ) );
static_assert( jkx::ShotSpacingSP( npcAttackWeapon_t::WP_THERMAL, false, false, 0, false ) == 3000 );
static_assert( jkx::ShotSpacingSP( npcAttackWeapon_t::WP_THERMAL, true, false, 0, false ) == 4500 );
static_assert( jkx::ShotSpacingSP( npcAttackWeapon_t::WP_BLASTER_PISTOL, true, false, 2, true ) == 400 );
static_assert( jkx::NPCShotDelaySP( true, 500, 1, 150 ) == 0 );
static_assert( jkx::NPCShotDelaySP( true, 500, 0, -150 ) == 350 );
static_assert( jkx::NPCShotDelaySP( false, 500, 0, -150 ) == 500 );
static_assert( jkx::NPCDebounceSP( npcAttackWeapon_t::WP_BOT_LASER, true, 400, 1, 100 ) == 1500 );
static_assert( jkx::NPCDebounceSP( npcAttackWeapon_t::WP_BLASTER, true, 750, 1, 100 ) == 850 );
static_assert( jkx::NPCDebounceSP( npcAttackWeapon_t::WP_BLASTER, false, 750, 1, 100 ) == 750 );
}
