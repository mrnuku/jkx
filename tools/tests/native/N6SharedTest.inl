// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/SquadTactics.h"

namespace {
using squadWeapon_t = jkx::weapon_t;
static_assert( jkx::ClosestSquadBuddy( 0.0f ) );
static_assert( jkx::ClosestSquadBuddy( 0.99f ) );
static_assert( !jkx::ClosestSquadBuddy( 1.0f ) );
static_assert( !jk2::AllowsSquadWeapon( squadWeapon_t::WP_MELEE ) );
static_assert( !jk2::AllowsSquadWeapon( squadWeapon_t::WP_BOT_LASER ) );
static_assert( jk2::AllowsSquadWeapon( squadWeapon_t::WP_NONE ) );
static_assert( !jkx::SquadShotSafe( squadWeapon_t::WP_ROCKET_LAUNCHER, false, false, 16383, 5000 ) );
static_assert( !jkx::SquadShotSafe( squadWeapon_t::WP_ROCKET_LAUNCHER, true, true, 16383, 4999 ) );
static_assert( jkx::SquadShotSafe( squadWeapon_t::WP_ROCKET_LAUNCHER, false, true, 16383, 5000 ) );
static_assert( jkx::SquadShotSafe( squadWeapon_t::WP_ROCKET_LAUNCHER, false, false, 16384, 0 ) );
static_assert( !jkx::SquadShotSafe( squadWeapon_t::WP_CONCUSSION, false, true, 100, 0 ) );
static_assert( jkx::SquadShotSafe( squadWeapon_t::WP_CONCUSSION, true, true, 100, 0 ) );
static_assert( jkx::SquadShotSafe( squadWeapon_t::WP_FLECHETTE, false, false, 100, 0 ) );
static_assert( !jkx::SquadShotSafe( squadWeapon_t::WP_FLECHETTE, true, false, 100, 0 ) );
}
