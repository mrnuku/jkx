// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/RiderWeapon.h"
#include "src/game/jkx/mp/Respawn.h"

static_assert( jkx::linkWeaponsJK3MP > jkx::respawnReleaseMP && jkx::linkWeaponsJK3MP < 128 );
static_assert( !jkx::RiderSlotJK3MP( 0 ) && !jkx::RiderSlotJK3MP( 8 ) );
static_assert( jkx::RiderFallbackJK3MP( 8, 0x1106 ) == 12 );
static_assert( jkx::RiderFallbackJK3MP( 8, 0x106 ) == 2 );
static_assert( jkx::RiderFallbackJK3MP( 8, 0x102 ) == 1 );
static_assert( jkx::RiderFallbackJK3MP( 8, 0x100 ) == -1 );
static_assert( jkx::RiderFallbackJK3MP( 1, 0x1006 ) == 1 );
static_assert( jkx::RiderCycleJK3MP( 2, 0x1006, true ) == 1 );
static_assert( jkx::RiderCycleJK3MP( 2, 0x1006, false ) == 12 );
static_assert( jkx::RiderCycleJK3MP( 1, 0x1002, false ) == 12 );
static_assert( jkx::RiderCycleJK3MP( 2, 0x4, true ) == 2 );
static_assert( jkx::RiderCycleJK3MP( 2, 0, true ) == -1 );
static_assert( jkx::RiderYawJK3MP( 45, 127 ) == -45 && jkx::RiderYawJK3MP( 45, -1 ) == 135 );
static_assert( jkx::RiderYawJK3MP( -80, 0 ) == -80 );
static_assert( jkx::HeldMoveAllowedMP( jkx::LS_SWOOP_ATTACK_RIGHT, 2, true ) );
static_assert( jkx::HeldMoveAllowedMP( jkx::LS_TAUNTAUN_ATTACK_LEFT, 2, true ) );
static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_TAUNTAUN_ATTACK_LEFT, 2, false ) );
static_assert( jkx::SaberPowerJK3MP( jkx::LS_SWOOP_ATTACK_LEFT, 1, 0, 1000 ) == 3 );
static_assert( jkx::SaberPowerJK3MP( jkx::LS_TAUNTAUN_ATTACK_RIGHT, 1, 500, 1 ) == 3 );
