// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Infantry.h"

static_assert( jkx::InfantryWeaponJK3MP( jkx::weapon_t::WP_DISRUPTOR ) );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_DISRUPTOR, false, 2 ).spacing == 1000 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_DISRUPTOR, true, 0 ).spacing == 2500 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_DISRUPTOR, true, 2 ).spacing == 1500 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_THERMAL, false, 1 ).spacing == 2500 );
static_assert( jkx::InfantryBurstJK3MP( jkx::weapon_t::WP_STUN_BATON, false, 0 ).spacing == 1000 );
static_assert( jkx::GrenadierWindupJK3MP( true, 100, 100 ) == 700 );
static_assert( jkx::GrenadierWindupJK3MP( false, 100, 100 ) == 300 );
static_assert( !jkx::GrenadierWindupJK3MP( true, 99, 100 ) );
