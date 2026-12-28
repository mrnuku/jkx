// Copyright (C) 2026 JKX
#include "SiegeAction.h"
#include "SiegeRound.h"

static idCVar g_siegeTeamSwitch( "g_siegeTeamSwitch", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL | CVAR_SERVERINFO,
								 "Swap Siege sides and play against the first round time" );

// Reliable cvar deltas also supply the initial state for a late join.
// Do not replay old objective notices or alter the native TDM packet.
static const int siegeStateFlags = CVAR_GAME | CVAR_INTEGER | CVAR_NETWORKSYNC | CVAR_ROM;
static idCVar	 g_siegeRoundLimit( "g_siegeRoundLimit", "0", siegeStateFlags, "Active Siege limit in milliseconds" );
static idCVar	 g_siegeObjectives1( "g_siegeObjectives1", "0", siegeStateFlags, "First Siege objective mask" );
static idCVar	 g_siegeObjectives2( "g_siegeObjectives2", "0", siegeStateFlags, "Second Siege objective mask" );
static idCVar	 g_siegeWinTeam( "g_siegeWinTeam", "0", siegeStateFlags, "Winning side of the timed Siege pair" );
static idCVar	 g_siegeTimeOverride( "g_siegeTimeOverride", "0", siegeStateFlags, "First Siege round time to beat" );

void idMultiplayerGame::PublishSiegeStateJK3MP( ) {
	g_siegeRoundLimit.SetInteger( siegeLimit );
	g_siegeObjectives1.SetInteger( objectiveMask[ TEAM_MARINE ] );
	g_siegeObjectives2.SetInteger( objectiveMask[ TEAM_STROGG ] );
	g_siegeWinTeam.SetInteger( siegeSecondRound ? siegeWinner : 0 );
	g_siegeTimeOverride.SetInteger( siegeSecondRound ? siegeLastTime : 0 );
}

void idMultiplayerGame::BeginSiegeClockJK3MP( ) {
	const char	 *name	 = gameLocal.serverInfo.GetString( "si_map" );
	const idDict *map	 = MultiplayerResolveMapDecl( name );
	const int	  first	 = map->GetInt( "siege1_timed" );
	const int	  second = map->GetInt( "siege2_timed" );
	siegeTimedSide		 = jkx::SiegeTimedSideJK3MP( first, second );
	if ( !g_siegeTeamSwitch.GetBool( ) || !siegeTimedSide || siegeSwitchMap.Icmp( name ) ) {
		siegeSecondRound = false;
		siegeLastSide	 = 0;
		siegeLastTime	 = 0;
		siegeSwitchMap.Clear( );
	}
	siegeLimit = jkx::SiegeLimitJK3MP( siegeTimedSide == 2 ? second : first, siegeSecondRound, siegeLastTime );
	PublishSiegeStateJK3MP( );
}

void idMultiplayerGame::UndoObjectiveMP( int side, int objective ) {
	if ( !SiegeRoundJK3MP( ) || side < 1 || side > 2 || objective < 1 || objective > 16 || objectiveRoundEnded ) {
		return;
	}
	const idDict *map	= MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	const int	  team	= side == 1 ? TEAM_MARINE : TEAM_STROGG;
	const int	  final = map->GetInt( va( "siege%d_obj%d_final", side, objective ) );
	if ( jkx::UndoSiegeGoalJK3MP( objectiveMask[ team ], goalsCompleted[ team ], objective, final,
								  objectiveRoundEnded ) ) {
		PublishSiegeStateJK3MP( );
	}
}

void idMultiplayerGame::CheckSiegeTimersJK3MP( ) {
	if ( !SiegeRoundJK3MP( ) || objectiveRoundEnded ) {
		return;
	}
	// Q4 shifts matchStartedTime during a pause, so both clocks stop together.
	const int winner = jkx::SiegeTimeoutWinnerJK3MP( siegeTimedSide, siegeLimit, gameLocal.time - matchStartedTime );
	if ( winner ) {
		SiegeRoundCompleteJK3MP( winner == 1 ? TEAM_MARINE : TEAM_STROGG, NULL );
	}
}

void idMultiplayerGame::SiegeEndTargetJK3MP( ) {
	if ( SiegeRoundJK3MP( ) ) {
		objectiveRoundEnded = true;
		siegeAwaitingEnd	= false;
	}
}

void idMultiplayerGame::SiegeRoundCompleteJK3MP( int team, idEntity *activator ) {
	if ( objectiveRoundEnded ) {
		return;
	}
	objectiveRoundEnded = true;
	siegeWinner			= team == TEAM_MARINE ? 1 : 2;
	int slot			= -1;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( !player || player->team != team || player->spectating || !IsInGame( i ) ) {
			continue;
		}
		if ( player == activator ) {
			slot = i;
		}
		AddPlayerScore( player, jkx::ObjectivePointsMP( true, true, player == activator, true ) );
	}
	AddTeamScore( team, 1 );
	CenterPrint( -1, "#str_41333", CPARM_TEAM, team, CPARM_INT, jkx::ObjectiveNoticeMP( 0, slot ), false );
	const char	 *name	 = gameLocal.serverInfo.GetString( "si_map" );
	const idDict *map	 = MultiplayerResolveMapDecl( name );
	const idStr	  target = map->GetString( va( "siege%d_roundTarget", siegeWinner ) );
	siegeAwaitingEnd	 = !target.IsEmpty( );
	if ( jkx::SiegeReplayJK3MP( g_siegeTeamSwitch.GetBool( ), siegeLimit, siegeSecondRound, siegeAwaitingEnd ) ) {
		siegeLastTime  = jkx::SiegeWinningTimeJK3MP( gameLocal.time - matchStartedTime );
		siegeLastSide  = siegeWinner;
		siegeSwitchMap = name;
	}
	PublishSiegeStateJK3MP( );
	if ( siegeAwaitingEnd ) {
		// SiegeRoundComplete credits only a friendly player, but uses the
		// original activator for the script. Timeouts use the first live slot.
		idEntity *source = activator;
		for ( int i = 0; !source && i < gameLocal.numClients; i++ ) {
			source = gameLocal.GetClientByNum( i );
		}
		if ( !source ) {
			source = gameLocal.world;
		}
		source->ActivateNamedTargets( target, source->GetName( ), source );
	}
}

bool idMultiplayerGame::SiegeExitLevelJK3MP( ) {
	if ( !SiegeRoundJK3MP( ) ) {
		return false;
	}
	const bool enabled = g_siegeTeamSwitch.GetBool( );
	const bool replay  = enabled && !siegeSecondRound && siegeLastSide && siegeLastTime > 0 &&
						 !siegeSwitchMap.Icmp( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( enabled ) {
		SiegeDoTeamAssignJK3MP( );
	}
	siegeSecondRound = replay;
	if ( !replay ) {
		siegeLastTime = 0;
		siegeLastSide = 0;
		siegeSwitchMap.Clear( );
	}
	return replay;
}
