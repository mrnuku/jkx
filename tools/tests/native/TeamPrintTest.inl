// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TargetActions.h"

static_assert( jkx::TeamCommandRecipientMP( 1, jkx::printTeam_t::RED, true, true, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 1, jkx::printTeam_t::BLUE, true, true, false ) );
static_assert( jkx::TeamCommandRecipientMP( 2, jkx::printTeam_t::BLUE, true, true, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 2, jkx::printTeam_t::RED, true, true, false ) );
static_assert( jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::RED, true, true, false ) );
static_assert( jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::BLUE, true, true, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::NONE, true, true, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::RED, false, true, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::RED, true, false, false ) );
static_assert( !jkx::TeamCommandRecipientMP( 3, jkx::printTeam_t::BLUE, true, true, true ) );

// The pins give client activators (including Academy NPCs) private priority.
// A non-client activator still falls through to the requested teams.
static_assert( jkx::PrintAudience( true, true, 5 ) == jkx::printAudience_t::PRIVATE );
static_assert( jkx::PrintAudience( true, false, 5 ) == jkx::printAudience_t::TEAMS );
