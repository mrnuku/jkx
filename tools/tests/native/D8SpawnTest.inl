// Copyright (C) 2026 JKX
#include "../../../src/game/mp/GameTypeIds.h"
#include "../../../src/game/jkx/jk3mp/SiegeSpawn.h"

static_assert( jkx::SIEGE_ROUND_BEGIN_TIME == 5000 );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, false, TEAM_MARINE ) == TEAM_MARINE );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, false, TEAM_STROGG ) == TEAM_STROGG );
static_assert( jkx::SiegeDesiredTeamJK3MP( false, false, TEAM_MARINE ) == TEAM_NONE );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, true, TEAM_STROGG ) == TEAM_NONE );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, false, TEAM_NONE ) == TEAM_NONE );
static_assert( jkx::SiegeDesiredTeamJK3MP( true, false, TEAM_MAX ) == TEAM_NONE );
static_assert( !jkx::SiegeTeamsReadyJK3MP( 0, 0 ) );
static_assert( !jkx::SiegeTeamsReadyJK3MP( 1, 0 ) );
static_assert( !jkx::SiegeTeamsReadyJK3MP( 0, 3 ) );
static_assert( jkx::SiegeTeamsReadyJK3MP( 1, 1 ) );
static_assert( jkx::SiegeTeamsReadyJK3MP( 3, 1 ) );
