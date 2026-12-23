// Included by MultiplayerGame.cpp. Raven's team assignment operates on the
// authoritative session, including clients waiting to spawn on a chosen side.
static idCVar g_teamAutoJoin( "g_teamAutoJoin", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							  "Automatically assign a side on joining an arena team game" );
static idCVar g_teamForceBalance( "g_teamForceBalance", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								  "Refuse arena team requests that create a spread greater than two" );
static idCVar g_maxGameClients( "g_maxGameClients", "0",
								CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_MAPLATCH,
								"Maximum active arena players, zero for no limit" );

static bool ArenaTeamsMP( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	return ( variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP ) &&
		   !gameLocal.mpGame.IsManagedMatch( ) && !gameLocal.mpGame.IsArenaCampaignMatch( );
}

bool idMultiplayerGame::TeamAutoJoinMP( ) const {
	return gameLocal.isServer && gameLocal.IsTeamGame( ) && g_teamAutoJoin.GetBool( ) && ArenaTeamsMP( );
}

static int CountArenaTeamsMP( const idPlayer *ignore, int *counts ) {
	int active = 0;
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idEntity *ent = gameLocal.entities[ i ];
		if ( !ent || ent == ignore || !ent->IsType( idPlayer::Type ) || !gameLocal.mpGame.IsInGame( i ) ||
			 ( ignore && ent->GetInstance( ) != ignore->GetInstance( ) ) ) {
			continue;
		}
		const idPlayer *candidate = static_cast<idPlayer *>( ent );
		if ( candidate->wantSpectate || candidate->IsFakeClient( ) ) {
			continue;
		}
		++active;
		if ( candidate->team >= 0 && candidate->team < TEAM_MAX ) {
			++counts[ candidate->team ];
		}
	}
	return active;
}

bool idMultiplayerGame::CheckTeamAdmissionMP( idPlayer *player, bool &spectator, idDict &info ) {
	if ( spectator || !ArenaTeamsMP( ) || player->entityNumber == matchTeamApplicationSlot ) {
		return false;
	}
	const int  side		= !idStr::Icmp( info.GetString( "ui_team" ), "Strogg" ) ? TEAM_STROGG : TEAM_MARINE;
	const bool entering = player->wantSpectate || ( gameLocal.IsTeamGame( ) && player->latchedTeam < 0 ) ||
						  !IsInGame( player->entityNumber );
	if ( !entering && ( !gameLocal.IsTeamGame( ) || side == player->latchedTeam ) ) {
		return false;
	}
	int		   counts[ TEAM_MAX ] = { };
	const int  active			  = CountArenaTeamsMP( player, counts );
	const int  limit			  = gameLocal.serverInfo.GetInt( "g_maxGameClients" );
	const bool full				  = entering && limit > 0 && active >= limit;
	// SetTeam checks the raw g_trueJedi setting before the loadout code
	// decides whether a Jedi or mercenary can actually spawn.
	const bool unbalanced =
		gameLocal.IsTeamGame( ) &&
		jkx::TeamTooLargeMP( gameLocal.GameVariant( ), g_teamForceBalance.GetBool( ),
							 gameLocal.serverInfo.GetBool( "g_jediVmerc" ), counts[ side ], counts[ 1 - side ] );
	if ( !full && !unbalanced ) {
		return false;
	}
	if ( entering ) {
		spectator = true;
		info.Set( "ui_spectate", "Spectate" );
	} else {
		info.Set( "ui_team", teamNames[ player->latchedTeam ] );
	}
	gameLocal.ServerSendChatMessage( player->entityNumber, "server",
									 full				   ? "#str_41105"
									 : side == TEAM_MARINE ? "#str_202039"
														   : "#str_202041",
									 "" );
	return true;
}

void idMultiplayerGame::RequestTeamMP( idPlayer *player, int value, bool forced ) {
	if ( !gameLocal.isServer || !player || !player->IsType( jkxMultiplayerPlayer::Type ) || player->IsFakeClient( ) ||
		 !ArenaTeamsMP( ) || !gameState || !jkx::ValidTeamRequestMP( value ) || !IsInGame( player->entityNumber ) ) {
		return;
	}
	const int				 slot		  = player->entityNumber;
	const jkx::gameVariant_t variant	  = gameLocal.GameVariant( );
	const bool				 duel		  = gameLocal.gameType == GAME_DUEL;
	const bool				 active		  = !player->spectating && !player->wantSpectate;
	const int				 previousSide = player->latchedTeam;
	if ( !forced ) {
		const mpGameState_t phase = gameState->GetMPGameState( );
		if ( phase == GAMEREVIEW || phase == NEXTGAME ) {
			return;
		}
		if ( !jkx::TeamPermittedMP( variant, gameLocal.time, player->spawnArgs.GetInt( "switchTeamTime" ), duel, active,
									duel && rvDuelGameState::PowerDuel( ) ) ) {
			gameLocal.ServerSendChatMessage( slot, "server",
											 variant == jkx::gameVariant_t::JK2MP ? "#str_42388" : "#str_42385", "" );
			return;
		}
		if ( variant == jkx::gameVariant_t::JK2MP ) {
			// Outcast charges even an unchanged request, unlike Svcmd_ForceTeam.
			player->spawnArgs.SetInt( "switchTeamTime", gameLocal.time + 5000 );
			if ( duel && active ) {
				jkxMultiplayerPlayer *duelist = static_cast<jkxMultiplayerPlayer *>( player );
				duelist->duelLosses			  = Min( duelist->duelLosses + 1, MP_PLAYER_MAXWINS );
			}
		}
	}
	const jkx::teamRequestMP_t request = static_cast<jkx::teamRequestMP_t>( value );
	const bool				   watch   = request >= jkx::teamRequestMP_t::SPECTATOR;
	idDict					   updated = *player->GetUserInfo( );
	updated.SetBool( "ui_joined", true );
	updated.Set( "ui_spectate", watch ? "Spectate" : "Play" );
	if ( !watch && gameLocal.IsTeamGame( ) ) {
		const int side = request == jkx::teamRequestMP_t::AUTO	? AutoJoinTeam( player )
						 : request == jkx::teamRequestMP_t::RED ? TEAM_MARINE
																: TEAM_STROGG;
		updated.Set( "ui_team", teamNames[ side ] );
	}
	gameLocal.SetUserInfo( slot, updated, false );
	cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "updateUI %d\n", slot ) );
	if ( player->wantSpectate != watch ) {
		return;
	}
	if ( watch && !player->spectating ) {
		StartVoluntarySpectate( player );
	}
	if ( watch && player->spectator != slot ) {
		player->SpectateFreeFly( true );
	}
	if ( !watch && !active && variant == jkx::gameVariant_t::JK2MP ) {
		if ( gameLocal.IsTeamGame( ) && player->team == player->latchedTeam ) {
			// A spectator can retain a side. Only a change of side reaches SwitchToTeam.
			if ( player->team == previousSide ) {
				CenterPrint( -1, "#str_104280", CPARM_CLIENT, slot, CPARM_TEAM, player->team );
			}
		} else if ( !duel ) {
			CenterPrint( -1, "#str_107177", CPARM_CLIENT, slot );
		}
	}
	player->ForceScoreboard( request == jkx::teamRequestMP_t::SCOREBOARD, 0 );
	player->spawnArgs.SetInt( "followRank", jkx::FollowRankMP( request ) );
}
