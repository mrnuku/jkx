// Shared multiplayer spawn allocation and rank keys.
static idCVar forcePowersMP( "forcepowers", jkx::defaultForcePowers, CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
							 "Multiplayer rank, alignment and power levels" );
static idCVar g_maxForceRank( "g_maxForceRank", jkx::defaultMaxForceRankMP, CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE,
							  "Multiplayer mastery budget", 0, 7 );
static idCVar g_forcePowerDisable( "g_forcePowerDisable", "0", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE,
								   "Multiplayer disabled Force powers" );
static idCVar g_forceBasedTeams( "g_forceBasedTeams", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_ARCHIVE,
								 "Assign multiplayer team alignment" );

static const char *const forceKeysMP[] = { "force_heal_level",		 "force_jump_level",	  "force_speed_level",
										   "force_push_level",		 "force_pull_level",	  "force_mindtrick_level",
										   "force_grip_level",		 "force_lightning_level", "force_rage_level",
										   "force_protect_level",	 "force_absorb_level",	  "force_team_heal_level",
										   "force_team_force_level", "force_drain_level",	  "force_sight_level",
										   "saber_offense",			 "saber_defense",		  "saber_throw" };
static_assert( sizeof( forceKeysMP ) / sizeof( forceKeysMP[ 0 ] ) == jkx::forceLoadout_t::Count );

static void InitForcePowersMP( jkxMultiplayerPlayer &player, bool academy ) {
	const idDict &server	= gameLocal.serverInfo;
	const bool	  teams		= gameLocal.IsTeamGame( );
	const bool	  aligned	= teams && server.GetBool( "g_forceBasedTeams" );
	const int	  side		= !aligned ? 0 : ( player.team == TEAM_MARINE ? 2 : player.team == TEAM_STROGG ? 1 : 0 );
	const bool	  freeSaber = jkx::HasSetSaberOnly( ArenaWeaponMask( ), academy );
	const idDict *info		= player.GetUserInfo( );
	const char	 *request = info ? info->GetString( "forcepowers", jkx::defaultForcePowers ) : jkx::defaultForcePowers;
	const int	  rank	  = server.GetInt( "g_maxForceRank", jkx::defaultMaxForceRankMP );
	const int	  maxRank = jkx::MasteryRankMP( rank );
	if ( academy && gameLocal.isServer && rank != maxRank ) {
		g_maxForceRank.SetInteger( maxRank );
	}
	jkx::forceLoadout_t powers;
	if ( !academy || !jkx::InitClassPowersJK3MP( player, powers ) ) {
		powers = jkx::LegalizedForcePowers( request, maxRank, freeSaber, side, teams,
											server.GetInt( "g_forcePowerDisable" ), academy );
		if ( academy ) {
			jkx::BotPowersJK3MP( player, powers );
		}
	}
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
