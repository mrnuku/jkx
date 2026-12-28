// Copyright (C) 2026 JKX
static_assert( !jkx::NPCChargeSound( false ) && jkx::NPCChargeSound( true ) );
static_assert( jkx::NPCChargeValid( true, true, -1, -1, false ) );
static_assert( !jkx::NPCChargeValid( true, false, 1, 1, true ) );
static_assert( !jkx::NPCChargeValid( false, true, 1, 1, true ) );
static_assert( jkx::NPCChargeValid( false, false, 1, 1, true ) );
static_assert( !jkx::NPCChargeValid( false, false, 1, 2, true ) );
static_assert( !jkx::NPCChargeValid( false, false, 1, 1, false ) );
static_assert( !jkx::NPCChargeValid( false, false, -1, -1, true ) );
static_assert( jkx::ControlChargesSP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true, false ) );
static_assert( !jkx::ControlChargesSP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, false ) );
static_assert( !jkx::ControlChargesSP( jkx::weapon_t::WP_DISRUPTOR, true, true ) );
static_assert( jkx::ControlChargesSP( jkx::weapon_t::WP_BOWCASTER, false, true ) );
static_assert( jkx::ControlledThrowDelaySP( true, jkx::weapon_t::WP_THERMAL ) == 300 );
static_assert( jkx::ControlledThrowDelaySP( false, jkx::weapon_t::WP_THERMAL ) == 0 );
static_assert( jkx::ControlledThrowDelaySP( true, jkx::weapon_t::WP_BRYAR_PISTOL ) == 0 );
