// Copyright (C) 2026 JKX
#pragma once
#include "Target.h"
#include "../../mp/Duel.h"
#include "../mp/Player.h"

namespace jkx {

inline duelTeam_t RoleForIconMP( const jkxMultiplayerPlayer &player ) {
	if ( gameLocal.isClient ) {
		return player.DuelRoleMP( );
	}
	const rvDuelGameState *duel = static_cast<rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
	return duel ? duel->GetDuelTeam( player.entityNumber ) : duelTeam_t::UNASSIGNED;
}

inline bool SameDuelRoleMP( const jkxMultiplayerPlayer &viewer, const jkxMultiplayerPlayer &other ) {
	const duelTeam_t role = RoleForIconMP( viewer );
	return ( role == duelTeam_t::LONE || role == duelTeam_t::DOUBLE ) && role == RoleForIconMP( other );
}
} // namespace jkx
