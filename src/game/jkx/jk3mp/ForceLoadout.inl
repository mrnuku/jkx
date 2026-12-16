// Included by the multiplayer player implementation. Only Academy consumes these settings.
static const char defaultForcePowers[] = "7-1-032330000000001333";
static idCVar	  forcePowersJK3( "forcepowers", defaultForcePowers, CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
								  "Academy multiplayer rank, alignment and power levels" );
static idCVar	  g_maxForceRank( "g_maxForceRank", "7", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO,
								  "Academy mastery budget", 0, 7 );
static idCVar	  g_forcePowerDisable( "g_forcePowerDisable", "0", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO,
									   "Academy disabled Force powers" );
static idCVar	  g_forceBasedTeams( "g_forceBasedTeams", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO,
									 "Assign Academy team alignment" );

static const char *const forceKeysJK3[] = { "force_heal_level",		  "force_jump_level",	   "force_speed_level",
											"force_push_level",		  "force_pull_level",	   "force_mindtrick_level",
											"force_grip_level",		  "force_lightning_level", "force_rage_level",
											"force_protect_level",	  "force_absorb_level",	   "force_team_heal_level",
											"force_team_force_level", "force_drain_level",	   "force_sight_level",
											"saber_offense",		  "saber_defense",		   "saber_throw" };
static_assert( sizeof( forceKeysJK3 ) / sizeof( forceKeysJK3[ 0 ] ) == jkx::forceLoadout_t::Count );

// WP_InitForcePowers normalizes the server setting before allocating points.
// Rank zero remains a valid index in the shared cost table.
constexpr int MasteryRankJK3MP( int rank ) {
	return rank <= 0 || rank > 7 ? 7 : rank;
}

static_assert( MasteryRankJK3MP( -1 ) == 7 && MasteryRankJK3MP( 0 ) == 7 && MasteryRankJK3MP( 8 ) == 7 );
static_assert( MasteryRankJK3MP( 1 ) == 1 && MasteryRankJK3MP( 6 ) == 6 && MasteryRankJK3MP( 7 ) == 7 );

static void InitForcePowersJK3( jkxMultiplayerPlayer &player ) {
	const idDict &server  = gameLocal.serverInfo;
	const bool	  teams	  = gameLocal.IsTeamGame( );
	const bool	  aligned = teams && server.GetBool( "g_forceBasedTeams" );
	const int	  side	  = !aligned ? 0 : ( player.team == TEAM_MARINE ? 2 : player.team == TEAM_STROGG ? 1 : 0 );
	const bool				  freeSaber	   = jkx::HasSetSaberOnly( ArenaWeaponMask( ), true );
	const char				 *request	   = player.GetUserInfo( )->GetString( "forcepowers", defaultForcePowers );
	const int				  rank		   = server.GetInt( "g_maxForceRank", "7" );
	const int				  maxRank	   = MasteryRankJK3MP( rank );
	if ( gameLocal.isServer && rank != maxRank ) {
		g_maxForceRank.SetInteger( maxRank );
	}
	const jkx::forceLoadout_t powers =
		jkx::LegalizedForcePowers( request, maxRank, freeSaber, side, teams, server.GetInt( "g_forcePowerDisable" ) );
	player.spawnArgs.SetInt( "force_side", powers.side );
	idStr levels;
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		player.spawnArgs.SetInt( forceKeysJK3[ i ], powers.level[ i ] );
		levels += char( '0' + powers.level[ i ] );
	}
	if ( d_predictionLog.GetBool( ) && gameLocal.isServer ) {
		gameLocal.Printf( "JKX_LOADOUT slot=%d side=%d powers=%s team=%d\n", player.entityNumber, powers.side,
						  levels.c_str( ), player.team );
	}
}

bool jkxMultiplayerPlayer::HasForcePowersJK3MP( ) const {
	for ( const char *key : forceKeysJK3 ) {
		if ( spawnArgs.GetInt( key ) > 0 ) {
			return true;
		}
	}
	return false;
}

static void WriteForceLoadoutJK3( const idDict &args, idBitMsgDelta &msg ) {
	msg.WriteBits( args.GetInt( "force_side" ) == 2, 1 );
	for ( const char *key : forceKeysJK3 ) {
		msg.WriteBits( args.GetInt( key ), 2 );
	}
}

static void ReadForceLoadoutJK3( idDict &args, const idBitMsgDelta &msg ) {
	const int side = msg.ReadBits( 1 ) + 1;
	if ( args.GetInt( "force_side" ) != side ) {
		args.SetInt( "force_side", side );
	}
	for ( const char *key : forceKeysJK3 ) {
		const int level = msg.ReadBits( 2 );
		if ( args.GetInt( key, "-1" ) != level ) {
			args.SetInt( key, level );
		}
	}
}
