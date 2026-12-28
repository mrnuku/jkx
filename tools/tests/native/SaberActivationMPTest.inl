// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/SaberActivation.h"

namespace {
constexpr jkx::saberSwitch_t ArenaSwitch( bool academy, bool lit, bool partial = false, bool gripped = false,
										  bool airborne = false, bool hand = false, bool busy = false,
										  bool locked = false, int duel = 0 ) {
	return jkx::SaberSwitchMP( academy, lit, partial, gripped, airborne, hand, busy, locked, duel, 100 );
}

static_assert( ArenaSwitch( false, true ) == jkx::saberSwitch_t::Extinguish );
static_assert( ArenaSwitch( true, false ) == jkx::saberSwitch_t::Ignite );
static_assert( ArenaSwitch( true, true, true ) == jkx::saberSwitch_t::Extinguish );
static_assert( ArenaSwitch( true, true, true, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( true, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( false, false, false, true ) == jkx::saberSwitch_t::Ignite );
static_assert( ArenaSwitch( false, true, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( true, true, false, false, true, true, true ) == jkx::saberSwitch_t::KnockDown );
static_assert( ArenaSwitch( true, false, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( true, true, false, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( false, true, false, false, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( true, true, false, false, false, false, false, true ) == jkx::saberSwitch_t::Reject );
static_assert( ArenaSwitch( false, true, false, false, false, false, false, false, 100 ) ==
			   jkx::saberSwitch_t::Reject );
static_assert( !jkx::RetrieveSaberJK3MP( 3000, 3000, true ) );
static_assert( jkx::RetrieveSaberJK3MP( 3001, 3000, true ) );
static_assert( !jkx::RetrieveSaberJK3MP( 23000, 3000, false ) );
static_assert( jkx::RetrieveSaberJK3MP( 23001, 3000, false ) );
}
