#include "../mp/SaberLoadout.h"
#include "SaberStyle.h"

// Hilt admission belongs to the server. Both arena titles use color1.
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
	BindSabersJK3( player, primary, secondary, hiltNames[ first ], hiltNames[ second ], bladeColors[ color ],
				   bladeColors[ otherColor ] );
	args.SetInt( "mp_sabers", bits );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_HILTS slot=%d primary=%s secondary=%s masks=%d/%d colors=%s/%s\n", player.entityNumber,
						  hiltNames[ first ], second ? hiltNames[ second ] : "none", args.GetInt( "sab_mask1" ),
						  args.GetInt( "sab_mask2" ), bladeColors[ color ], bladeColors[ otherColor ] );
	}
}

// The admitted two-handed player hilts are two-bladed staffs. The profile
// controls their single-blade stance independently of this equipment index.
static int PairedStyleJK3MP( const idDict &args ) {
	const int bits = args.GetInt( "mp_sabers" );
	return SaberPairStyleJK3MP( bits & 15, ( bits >> 4 ) & 15 );
}

static bool SecondBladeActive( const idDict &args ) {
	return ( args.GetInt( "sab_mask1" ) & 2 ) || args.GetInt( "sab_mask2" );
}

static saberStylesJK3MP_t EquippedStylesJK3MP( const idDict &args ) {
	const int	  paired	= PairedStyleJK3MP( args );
	const idDict *primary	= SaberDefinition( args.GetString( "sab_primary" ) );
	const idDict *secondary = paired == 6 ? SaberDefinition( args.GetString( "sab_secondary" ) ) : NULL;
	return { paired,
			 HiltStylesLearnedJK3( primary ),
			 HiltStylesForbiddenJK3( primary ),
			 HiltStylesLearnedJK3( secondary ),
			 HiltStylesForbiddenJK3( secondary ),
			 primary ? HiltStyleJK3( primary->GetString( "singleBladeStyle" ) ) : 0,
			 args.GetInt( "siege_saber_stance" ) };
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

static void RestorePairedStyleJK3MP( idPlayer &player, saberStyle_t &style ) {
	SetSecondBlade( player, true );
	const saberStylesJK3MP_t rules = EquippedStylesJK3MP( player.spawnArgs );
	if ( rules.paired ) {
		style.Select( rules.Correct( rules.paired, true, false ), false );
	}
}

static void CyclePairedSaber( idPlayer &player, saberStyle_t &style, const saberStylesJK3MP_t &rules, bool busy,
							  bool inFlight ) {
	const int  paired	= rules.paired;
	const bool activate = !SecondBladeActive( player.spawnArgs );
	if ( !player.spawnArgs.GetBool( "saber_active", "1" ) || ( paired == 7 && activate && inFlight ) ) {
		return;
	}
	const idDict *def = SaberDefinition( player.spawnArgs.GetString( paired == 7 ? "sab_primary" : "sab_secondary" ) );
	if ( !def ) {
		return;
	}
	// OpenJK checks both profile groups before manually shutting down an
	// entire second hilt or the back blade of a staff.
	const int start = def->GetInt( "bladeStyle2Start" );
	if ( !activate && ( !ManualBladeOffJK3( *def, 0 ) || ( start > 0 && !ManualBladeOffJK3( *def, start ) ) ) ) {
		return;
	}
	SetSecondBlade( player, activate );
	if ( paired == 6 ) {
		style.Select( activate ? 6 : 1, false );
	} else if ( activate ) {
		// The original staff's saberStyle restores its full stance. OpenJK
		// generalizes this to profiles with independent forbidden masks.
		style.Select( rules.FirstValid( rules.learned == ( 1 << 7 ) ? 7 : style.DrawLevel( ), true, false ), busy );
	} else if ( rules.single ) {
		style.Select( rules.single, busy );
	}
	if ( gameLocal.isNewFrame && player.IsLocalClient( ) ) {
		PlayHiltSound( player, player.GetEyePosition( ), def->GetString( activate ? "soundOn" : "soundOff" ) );
	}
}

static void CycleSaberJK3MP( idPlayer &player, saberStyle_t &style, int offense, bool busy, bool inFlight ) {
	const idDict			&args  = player.spawnArgs;
	const saberStylesJK3MP_t rules = EquippedStylesJK3MP( args );
	if ( rules.paired ) {
		CyclePairedSaber( player, style, rules, busy, inFlight );
		return;
	}
	const int next = rules.siegeMask
						 ? ClassSaberStyleJK3MP( rules.siegeMask, style.DrawLevel( ), true )
						 : rules.FirstValid( style.Next( offense ), args.GetBool( "saber_active", "1" ), false );
	style.Select( next, busy );
}

static void CheckSaberStyleJK3MP( const idDict &args, saberStyle_t &style ) {
	if ( !PairedStyleJK3MP( args ) && !args.GetInt( "siege_saber_stance" ) ) {
		return;
	}
	const saberStylesJK3MP_t rules	 = EquippedStylesJK3MP( args );
	const bool				 active	 = args.GetBool( "saber_active", "1" );
	const bool				 partial = active && rules.paired && !SecondBladeActive( args );
	style.saberAnimLevel			 = rules.Correct( style.saberAnimLevel, active, partial );
}

static void ConfigureSabersJK3MP( idPlayer &player, const idDict &info, saberStyle_t &style, bool spawning ) {
	idDict		 &args	= player.spawnArgs;
	const int	  old	= args.GetInt( "mp_sabers" );
	const bool	  siege = SiegeJK3MP( );
	const int	  slot	= args.GetInt( "siege_class_slot" );
	const int	  side	= player.team == TEAM_MARINE ? 1 : player.team == TEAM_STROGG ? 2 : 0;
	const idDict *map =
		siege && slot && side ? MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) ) : NULL;
	const idStr key	  = va( "siege%d_class%d_", side, slot );
	const int	mask  = map ? map->GetInt( key + "saberStance" ) : 0;
	const char *right = map ? map->GetString( key + "saber1" ) : "";
	const char *left  = map ? map->GetString( key + "saber2" ) : "";
	// G_SetSaber locks both slots when the class dictates even a stance.
	const bool locked = mask || *right || *left;
	// The release ClientUserinfoChanged experiment is active for Duel and
	// Power Duel. OpenJK moved even those changes to the next ClientSpawn.
	const bool admit  = spawning || gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	int		   first  = old & 15;
	int		   second = ( old >> 4 ) & 15;
	if ( admit ) {
		first				  = PlayerHilt( locked ? right : info.GetString( "saber1", "Kyle" ), false );
		const idDict *primary = SaberDefinition( hiltNames[ first ] );
		second				  = primary && primary->GetBool( "twoHanded" )
									? 0
									: PlayerHilt( locked ? left : info.GetString( "saber2", "none" ), true );
	}
	const int  team	  = side == 1 ? 0 : side == 2 ? 4 : -1;
	const int  color  = SaberColorMP( info.GetInt( "color1", "4" ), gameLocal.IsTeamGame( ), team, siege,
									  map ? map->GetInt( key + "saberColor", "-1" ) : -1 );
	const int  other  = SaberColorMP( info.GetInt( "color2", "4" ), gameLocal.IsTeamGame( ), team, siege,
									  map ? map->GetInt( key + "saber2Color", "-1" ) : -1 );
	const bool active = SecondBladeActive( args );
	BindPlayerSabers( player, first, second, color, other );
	if ( !spawning && ( old & 255 ) == ( first | ( second << 4 ) ) ) {
		// A live recolor must not ignite a holstered secondary blade.
		SetSecondBlade( player, active );
		return;
	}
	SetSecondBlade( player, true );
	const saberStylesJK3MP_t rules = EquippedStylesJK3MP( args );
	style.Select( rules.Initial( style.saberAnimLevel, args.GetInt( "saber_offense" ), siege ), false );
}

static int SpawnSabersJK3MP( idPlayer &player, int previous ) {
	saberStyle_t style;
	style.saberAnimLevel = previous;
	ConfigureSabersJK3MP( player, *player.GetUserInfo( ), style, true );
	return style.saberAnimLevel;
}

static void ReadSabersJK3MP( idPlayer &player, const idBitMsgDelta &msg ) {
	const int bits = msg.ReadBits( 14 );
	BindPlayerSabers( player, bits & 15, ( bits >> 4 ) & 15, ( bits >> 8 ) & 7, ( bits >> 11 ) & 7 );
	SetSecondBlade( player, msg.ReadBits( 1 ) != 0 );
}
} // namespace jkx
