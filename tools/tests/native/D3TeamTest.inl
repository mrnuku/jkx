// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaTeam.h"

static_assert( jkx::PromoteLeaderMP( jkx::gameVariant_t::JK2MP, false, false, true ) );
static_assert( jkx::PromoteLeaderMP( jkx::gameVariant_t::JK2MP, true, true, false ) );
static_assert( !jkx::PromoteLeaderMP( jkx::gameVariant_t::JK2MP, true, true, true ) );
static_assert( !jkx::PromoteLeaderMP( jkx::gameVariant_t::JK2MP, true, false, false ) );
static_assert( !jkx::PromoteLeaderMP( jkx::gameVariant_t::JK3MP, false, false, false ) );
static_assert( !jkx::PromoteLeaderMP( jkx::gameVariant_t::JK3MP, true, true, false ) );

constexpr bool CheckTeamLeadersMP( ) {
	jkx::teamLeadersMP_t team;
	team.Add( 1, true, false );
	team.Add( 2, false, false );
	team.Add( 3, false, false );
	if ( !team.Replace( 1 ) || !team.Replace( 2 ) || team.Replace( 3 ) ) {
		return false;
	}
	team.Add( 4, true, true );
	team.Add( 5, false, true );
	return team.leader == 4 && !team.Replace( 1 ) && !team.Replace( 2 );
}

static_assert( CheckTeamLeadersMP( ) );
