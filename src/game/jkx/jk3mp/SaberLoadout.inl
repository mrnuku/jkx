// Academy ClientSpawn admits userinfo at spawn. Never read remote hilt requests on clients.
static idCVar saber1JK3( "saber1", "Kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Academy right hilt" );
static idCVar saber2JK3( "saber2", "none", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Academy left hilt" );
static idCVar color1JK3( "color1", "4", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_INTEGER,
						 "Academy right blade color", 0, 5 );
static idCVar color2JK3( "color2", "4", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_INTEGER,
						 "Academy left blade color", 0, 5 );

namespace jkx {
// Stable snapshot identities for the 15 player hilts. Never send local declaration indices.
static const char *const hiltNames[] = { "",		 "kyle",	 "single_1", "single_2", "single_3", "single_4",
										 "single_5", "single_6", "single_7", "single_8", "single_9", "dual_1",
										 "dual_2",	 "dual_3",	 "dual_4",	 "dual_5" };
static_assert( sizeof( hiltNames ) / sizeof( hiltNames[ 0 ] ) == 16 );
static const char *const bladeColors[] = { "red", "orange", "yellow", "green", "blue", "purple" };

static int PlayerHilt( const char *name, bool offhand ) {
	if ( offhand && ( !*name || !idStr::Icmp( name, "none" ) || !idStr::Icmp( name, "remove" ) ) ) {
		return 0;
	}
	for ( int id = 1; id < 16; ++id ) {
		if ( idStr::Icmp( name, hiltNames[ id ] ) ) {
			continue;
		}
		const idDict *def = SaberDefinition( hiltNames[ id ] );
		if ( ValidHilt( def ) && !def->GetBool( "notInMP" ) ) {
			return offhand && def->GetBool( "twoHanded" ) ? 0 : id;
		}
		break;
	}
	return 1;
}

static int SaberColorMP( int color ) {
	return color >= 0 && color < 6 ? color : 4;
}

static void BindPlayerSabers( idPlayer &player, int first, int second, int color, int otherColor ) {
	idDict	 &args = player.spawnArgs;
	const int bits = first | ( second << 4 ) | ( color << 8 ) | ( otherColor << 11 );
	if ( args.GetInt( "mp_sabers", "-1" ) == bits ) {
		return;
	}
	const idDict *primary	= SaberDefinition( hiltNames[ first ] );
	const idDict *secondary = second ? SaberDefinition( hiltNames[ second ] ) : NULL;
	if ( !ValidHilt( primary ) || ( second && !ValidHilt( secondary ) ) || color >= 6 || otherColor >= 6 ) {
		gameLocal.Error( "Invalid Academy MP saber loadout %d", bits );
		return;
	}
	BindSabersJK3( args, primary, secondary, hiltNames[ first ], hiltNames[ second ], bladeColors[ color ],
				   bladeColors[ otherColor ] );
	args.SetInt( "mp_sabers", bits );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_HILTS slot=%d primary=%s secondary=%s masks=%d/%d colors=%s/%s\n", player.entityNumber,
						  hiltNames[ first ], second ? hiltNames[ second ] : "none", args.GetInt( "sab_mask1" ),
						  args.GetInt( "sab_mask2" ), bladeColors[ color ], bladeColors[ otherColor ] );
	}
}

// All admitted two-handed player hilts are two-bladed staffs with a medium single-blade stance.
static int PairedStyleJK3MP( const idDict &args ) {
	const int bits = args.GetInt( "mp_sabers" );
	return ( bits & 15 ) >= 11 ? 7 : ( bits & 240 ) ? 6 : 0;
}

static bool SecondBladeActive( const idDict &args ) {
	return ( args.GetInt( "sab_mask1" ) & 2 ) || args.GetInt( "sab_mask2" );
}

static void SetSecondBlade( idPlayer &player, bool active ) {
	idDict	 &args	= player.spawnArgs;
	const int style = PairedStyleJK3MP( args );
	if ( !style || SecondBladeActive( args ) == active ) {
		return;
	}
	if ( style == 7 ) {
		args.SetInt( "sab_mask1", active ? 3 : 1 );
	} else {
		args.SetInt( "sab_mask2", active ? 1 : 0 );
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_BLADE slot=%d active=%d masks=%d/%d\n", player.entityNumber, active,
						  args.GetInt( "sab_mask1" ), args.GetInt( "sab_mask2" ) );
	}
}

static void CyclePairedSaber( idPlayer &player, saberStyle_t &style, int paired, bool busy, bool inFlight ) {
	const bool activate = !SecondBladeActive( player.spawnArgs );
	if ( !player.spawnArgs.GetBool( "saber_active", "1" ) || ( paired == 7 && activate && inFlight ) ) {
		return;
	}
	SetSecondBlade( player, activate );
	style.saberCycleQueue = activate ? paired : paired == 7 ? 2 : 1;
	style.Update( paired == 7 && busy );
	if ( gameLocal.isNewFrame && player.IsLocalClient( ) ) {
		const idDict *def =
			SaberDefinition( player.spawnArgs.GetString( paired == 7 ? "sab_primary" : "sab_secondary" ) );
		if ( def ) {
			PlayHiltSound( player, player.GetEyePosition( ), def->GetString( activate ? "soundOn" : "soundOff" ) );
		}
	}
}

static int SpawnSabersJK3MP( idPlayer &player, int previous ) {
	const idDict &info		= *player.GetUserInfo( );
	const int	  first		= PlayerHilt( info.GetString( "saber1", "Kyle" ), false );
	const idDict *primary	= SaberDefinition( hiltNames[ first ] );
	const bool	  staff		= primary && primary->GetBool( "twoHanded" );
	const int	  second	= staff ? 0 : PlayerHilt( info.GetString( "saber2", "none" ), true );
	const bool	  teams		= gameLocal.IsTeamGame( );
	const int	  teamColor = player.team == TEAM_MARINE ? 0 : 4;
	BindPlayerSabers( player, first, second, teams ? teamColor : SaberColorMP( info.GetInt( "color1", "4" ) ),
					  teams ? teamColor : SaberColorMP( info.GetInt( "color2", "4" ) ) );
	SetSecondBlade( player, true );
	return staff ? 7 : second ? 6 : SpawnSaberStyleJK3MP( previous, player.spawnArgs.GetInt( "saber_offense" ) );
}

static void ReadSabersJK3MP( idPlayer &player, const idBitMsgDelta &msg ) {
	const int bits = msg.ReadBits( 14 );
	BindPlayerSabers( player, bits & 15, ( bits >> 4 ) & 15, ( bits >> 8 ) & 7, ( bits >> 11 ) & 7 );
	SetSecondBlade( player, msg.ReadBits( 1 ) != 0 );
}
} // namespace jkx
