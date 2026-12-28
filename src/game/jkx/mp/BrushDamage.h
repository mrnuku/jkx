// Copyright (C) 2026 JKX
#pragma once

#include "Breakable.h"
#include "vehicle/ArenaEmplaced.h"
#include "../jk3mp/BrushDamage.h"
#include "../jk3mp/Siege.h"

namespace jkx {
inline bool ProtectedBrush( const idEntity &brush, const idEntity *attacker ) {
	const int protectedTeam = brush.spawnArgs.GetInt( "teamnodmg" );
	if ( !attacker || !protectedTeam ) {
		return false;
	}
	const bool academy	= brush.GetGameTitle( ) == GAME_JK3;
	int		   side		= 0;
	int		   userSide = 0;
	if ( attacker->IsType( idPlayer::Type ) ) {
		side = static_cast<const idPlayer *>( attacker )->team == TEAM_MARINE ? 1 : 2;
	} else if ( academy && attacker->IsType( idActor::Type ) ) {
		// Academy NPCs and vehicles carry a client session team, independent of the pilot.
		side = ActorSessionTeamJK3MP( attacker->spawnArgs );
	} else if ( academy ) {
		// G_Damage permits a hostile player operating a protected emplacement
		// to hit that side's objectives. A stray shot after dismount loses the exception.
		side = attacker->spawnArgs.GetInt( "teamnodmg" );
		if ( attacker->IsType( jkxArenaEmplaced::Type ) ) {
			const idPlayer *user = static_cast<const jkxArenaEmplaced *>( attacker )->OperatorJK3MP( );
			if ( user ) {
				userSide = user->team == TEAM_MARINE ? 1 : 2;
			}
		}
	}
	// Outcast checks an authored teamnodmg on every player hit, even outside Saga.
	return BrushTeamProtected( !academy || SiegeJK3MP( ), cvarSystem->GetCVarBool( "g_ff_objectives" ), protectedTeam,
							   side, userSide );
}
}
