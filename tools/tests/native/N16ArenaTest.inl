// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/BobaFett.h"
#include "../../../src/game/jkx/ai/Suppression.h"

namespace {

static_assert( jkx::BobaJumpVelocityJK3MP( -100, 0.5f, 800 ) == 100 );
static_assert( jkx::BobaJumpVelocityJK3MP( 50, 1, 800 ) == 450 );

static_assert( !jkx::BobaSniperJK3MP( false, false, 400, 400, 800 * 800 ) );
static_assert( jkx::BobaSniperJK3MP( false, false, 400, 400, 801 * 801 ) );
static_assert( !jkx::BobaSniperJK3MP( true, false, 400, 400, 801 * 801 ) );
static_assert( !jkx::BobaSniperJK3MP( false, true, 400, 400, 801 * 801 ) );
static_assert( !jkx::BobaSniperJK3MP( false, false, 399, 400, 801 * 801 ) );
static_assert( jkx::BobaWeaponJK3MP( true, true ) == jkx::weapon_t::WP_DISRUPTOR );
static_assert( jkx::BobaWeaponJK3MP( false, true ) == jkx::weapon_t::WP_ROCKET_LAUNCHER );
static_assert( jkx::BobaWeaponJK3MP( false, false ) == jkx::weapon_t::WP_BLASTER );
static_assert( !jkx::BobaAlternateJK3MP( jkx::weapon_t::WP_BLASTER, 200, 400 ) );
static_assert( jkx::BobaAlternateJK3MP( jkx::weapon_t::WP_BLASTER, 199, 400 ) );
static_assert( !jkx::BobaFacingJK3MP( 20000, 0.5f ) );
static_assert( jkx::BobaFacingJK3MP( 19999, 0.5f ) );
static_assert( !jkx::BobaFlameJK3MP( 128 * 128, true, false ) );
static_assert( jkx::BobaFlameJK3MP( 127 * 127, true, false ) );
static_assert( jkx::BobaFlameJK3MP( 800 * 800, false, true ) );
static_assert( !jkx::BobaCanFlyJK3MP( true, 100, false ) );
static_assert( !jkx::BobaCanFlyJK3MP( false, 0, false ) );
static_assert( !jkx::BobaCanFlyJK3MP( false, 100, true ) );
static_assert( jkx::BobaCanFlyJK3MP( false, -1, false ) );
static_assert( !jkx::SuppressiveFire( true, 5000, 256 * 256 - 1, 0 ) );
static_assert( jkx::SuppressiveFire( true, 5000, 256 * 256, 512 * 512 + 1 ) );
static_assert( !jkx::SuppressiveFire( true, 5001, 256 * 256, 512 * 512 + 1 ) );
static_assert( jkx::SuppressiveFire( false, 9999, 128 * 128, 256 * 256 ) );
static_assert( !jkx::SuppressiveFire( false, 10000, 128 * 128, 256 * 256 ) );

} // namespace
