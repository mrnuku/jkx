// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotSquad.h"

static_assert( jkx::BotLeaderEligibleMP( true, true, false ) );
static_assert( !jkx::BotLeaderEligibleMP( false, true, true ) );
static_assert( jkx::BotLeaderEligibleMP( false, false, true ) );
static_assert( !jkx::BotLeaderEligibleMP( false, false, false ) );

// Keep the first slot on ties. Even a dead player may be selected by the
// commander, but the follower won't travel to that player until respawn.
static_assert( !jkx::BotNeedsHelpMP( 50, 50 ) );
static_assert( jkx::BotNeedsHelpMP( 49, 50 ) );
static_assert( !jkx::BotNeedsHelpMP( 49, 49 ) );
static_assert( jkx::BotNeedsHelpMP( 0, 49 ) );
static_assert( jkx::BotSquadOrderMP( jkx::botTeamState_t::none, true, false ) == jkx::botTeamState_t::assisting );
static_assert( jkx::BotSquadOrderMP( jkx::botTeamState_t::none, true, true ) == jkx::botTeamState_t::none );
static_assert( jkx::BotSquadOrderMP( jkx::botTeamState_t::assisting, true, true ) == jkx::botTeamState_t::following );
static_assert( jkx::BotSquadOrderMP( jkx::botTeamState_t::assisting, false, false ) == jkx::botTeamState_t::following );
static_assert( jkx::BotRegroupMP( 101, 100, 4 ) );
static_assert( !jkx::BotRegroupMP( 101, 100, 5 ) );
static_assert( !jkx::BotRegroupMP( 100, 100, 1 ) );
