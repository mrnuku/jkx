// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Strike.h"

namespace {
constexpr bool CheckBatonStrike( jkx::gameVariant_t variant, bool arena ) {
	const jkx::batonStrike_t strike = jkx::BatonStrike( variant );
	return arena ? strike.radius == 6 && strike.reach == 8 && strike.damage == 20 && strike.shock == 700
				 : strike.radius == 5 && strike.reach == 25 && strike.damage == 22 && strike.shock == 1500;
}

static_assert( CheckBatonStrike( jkx::gameVariant_t::JK2SP, false ) );
static_assert( CheckBatonStrike( jkx::gameVariant_t::JK3SP, false ) );
static_assert( CheckBatonStrike( jkx::gameVariant_t::JK2MP, true ) );
static_assert( CheckBatonStrike( jkx::gameVariant_t::JK3MP, true ) );
static_assert( jkx::PunchDamageJK3MP( 1, false ) == 10 && jkx::PunchDamageJK3MP( 2, false ) == 12 );
static_assert( jkx::PunchDamageJK3MP( 1, true ) == 20 && jkx::PunchDamageJK3MP( 2, true ) == 24 );
}

static_assert( jkx::BatonMountShockJK3MP( false, false, false ) );
static_assert( jkx::BatonMountShockJK3MP( true, true, false ) );
static_assert( jkx::BatonMountShockJK3MP( true, false, true ) );
static_assert( !jkx::BatonMountShockJK3MP( true, false, false ) );
