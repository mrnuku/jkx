// Copyright (C) 2026 JKX
// Shared multiplayer spawn allocation and rank keys.
static idCVar forcePowersMP( "forcepowers", jkx::defaultForcePowers, CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
							 "Multiplayer rank, alignment and power levels" );
static idCVar g_maxForceRank( "g_maxForceRank", jkx::defaultMaxForceRankMP,
							  CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
							  "Multiplayer mastery budget", 0, 7 );
static idCVar g_forcePowerDisable( "g_forcePowerDisable", "0",
								   CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
								   "Multiplayer disabled Force powers" );
static idCVar g_jediVmerc( "g_jediVmerc", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
						   "Separate Academy Jedi and mercenary equipment" );
static idCVar g_forceBasedTeams( "g_forceBasedTeams", "0",
								 CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_MAPLATCH,
								 "Assign multiplayer team alignment" );

static const char *const forceKeysMP[] = { "force_heal_level",		 "force_jump_level",	  "force_speed_level",
										   "force_push_level",		 "force_pull_level",	  "force_mindtrick_level",
										   "force_grip_level",		 "force_lightning_level", "force_rage_level",
										   "force_protect_level",	 "force_absorb_level",	  "force_team_heal_level",
										   "force_team_force_level", "force_drain_level",	  "force_sight_level",
										   "saber_offense",			 "saber_defense",		  "saber_throw" };
static_assert( sizeof( forceKeysMP ) / sizeof( forceKeysMP[ 0 ] ) == jkx::forceLoadout_t::Count );

static jkx::forceLoadout_t SpawnPowersMP( jkxMultiplayerPlayer &player, bool academy, int &maxRank ) {
	const idDict &server	= gameLocal.serverInfo;
	const bool	  teams		= gameLocal.IsTeamGame( );
	const bool	  aligned	= teams && server.GetBool( "g_forceBasedTeams" );
	const int	  side		= !aligned ? 0 : ( player.team == TEAM_MARINE ? 2 : player.team == TEAM_STROGG ? 1 : 0 );
	const bool	  freeSaber = jkx::HasSetSaberOnly( ArenaWeaponMask( ), academy );
	const idDict *info		= player.GetUserInfo( );
	const char	 *request = info ? info->GetString( "forcepowers", jkx::defaultForcePowers ) : jkx::defaultForcePowers;
	const int	  rank		= server.GetInt( "g_maxForceRank", jkx::defaultMaxForceRankMP );
	maxRank					= jkx::MasteryRankMP( rank );
	jkx::forceLoadout_t powers;
	if ( !academy || !jkx::InitClassPowersJK3MP( player, powers ) ) {
		powers = jkx::LegalizedForcePowers( request, maxRank, freeSaber, side, teams,
											server.GetInt( "g_forcePowerDisable" ), academy );
		if ( academy ) {
			jkx::BotPowersJK3MP( player, powers );
		}
	}
	if ( jkx::HolocronMP( ) || jkx::JediMasterMP( ) ) {
		for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
			powers.level[ i ] =
				jkx::HolocronMP( ) ? jkx::HolocronRankMP( i, 0, freeSaber ) : jkx::MasterRankMP( i, false );
		}
	}
	return powers;
}

static idCVar ui_rankChange( "ui_rankChange", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ROM,
							 "Local multiplayer mastery limit" );
static idCVar ui_myteam( "ui_myteam", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ROM, "Local Force menu team" );

void jkxMultiplayerPlayer::PresentForceRankMP( ) {
	if ( !gameLocal.isNewFrame || gameLocal.GetLocalPlayer( ) != this || jkx::SiegeJK3MP( ) || !GetUserInfo( ) ) {
		return;
	}
	const int side = spectating ? 3 : !gameLocal.IsTeamGame( ) ? 0 : team == TEAM_MARINE ? 1 : 2;
	int		  rank = jkx::MasteryRankMP( gameLocal.serverInfo.GetInt( "g_maxForceRank", jkx::defaultMaxForceRankMP ) );
	if ( rankLife == predicted.life && rankTeam == side && lastMastery == rank ) {
		return;
	}
	// ClientSpawn only rereads the allocation when forceDoInit was set.
	// An ordinary death must not repeat a rejected request's menu prompt.
	const char *request = GetUserInfo( )->GetString( "forcepowers", jkx::defaultForcePowers );
	const bool	first	= lastMastery < 0;
	rankLife			= predicted.life;
	if ( rankTeam == side && lastMastery == rank && rankRequest == request ) {
		return;
	}
	rankRequest = request;
	rankTeam	= side;
	lastMastery = rank;
	ui_rankChange.SetInteger( rank );
	ui_myteam.SetInteger( side );
	// The native replicated team and mastery limit supply nfr's two values.
	// A covered screen still consumes the update without stealing input.
	const bool covered = gameLocal.mpGame.GetCurrentMenu( ) != 0 || gameLocal.mpGame.RetainedMenuCovered( ) ||
						 jkx::CurrentForceMenuMP( ) != NULL || cvarSystem->GetCVarBool( "ui_voiceMenu" );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool valid   = SpawnPowersMP( *this, academy, rank ).valid;
	const bool duel	   = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	jkx::ApplyForceRankMP( jkx::PromptForceRankMP( valid, covered, gameLocal.GetDemoState( ) == DEMO_PLAYING, first,
												   academy, duel, cvarSystem->GetCVarBool( "ui_autoJoin" ),
												   jkx::HolocronMP( ) || jkx::JediMasterMP( ) ) );
	ui_rankChange.SetInteger( 0 );
}

static void InitForcePowersMP( jkxMultiplayerPlayer &player, bool academy ) {
	int						  maxRank;
	const jkx::forceLoadout_t powers = SpawnPowersMP( player, academy, maxRank );
	player.spawnArgs.SetInt( "force_rank", powers.side ? maxRank : 0 );
	player.spawnArgs.SetInt( "force_side", powers.side );
	idStr levels;
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		player.spawnArgs.SetInt( forceKeysMP[ i ], powers.level[ i ] );
		levels += char( '0' + powers.level[ i ] );
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isServer ) {
		gameLocal.Printf( "JKX_LOADOUT slot=%d side=%d powers=%s team=%d\n", player.entityNumber, powers.side,
						  levels.c_str( ), player.team );
	}
}
