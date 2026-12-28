// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SiegeSwitch.h"
#include "src/game/jkx/jk3mp/SiegeSpawn.h"

namespace siegeSwitchFixture {
constexpr bool ClassOrder( ) {
	jkx::siegeClassMatch_t match;
	if ( match.Consider( 1, false, 3, 0 ) || match.Consider( 2, false, 3, 4 ) || match.slot != 1 ) {
		return false;
	}
	if ( match.Consider( 3, false, 3, 3 ) || match.Consider( 4, false, 3, 3 ) || match.slot != 4 ) {
		return false;
	}
	return match.Consider( 5, true, 3, 0 ) && match.slot == 5;
}

static_assert( ClassOrder( ) );
static_assert( jkx::SiegeDesiredTeamJK3MP( false, false, TEAM_STROGG ) == TEAM_NONE );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, true, TEAM_MARINE ) == TEAM_NONE );
}
