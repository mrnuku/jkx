// Copyright (C) 2026 JKX
#include "ScoreFeedback.h"

namespace jkx {
static idStr ObituaryTextMP( const idDict &table, bool academy, const char *token ) {
	const idStr name = idStr( academy ? "mp_ingame_" : "INGAMETEXT_" ) + token;
	const char *key	 = table.GetString( name );
	return *key ? common->GetLocalizedString( key ) : "";
}

static idStr PlaceStringMP( const idDict &table, bool academy, idPlayer &attacker, int score, idPlayer &victim,
							int victimScore ) {
	// The reliable kill notice may precede the snapshot that updates both scores.
	int	 rank = 1;
	bool tied = false;
	for ( int i = 0; i < gameLocal.mpGame.GetNumRankedPlayers( ); ++i ) {
		idPlayer *other = gameLocal.mpGame.GetRankedPlayer( i );
		if ( !other || other == &attacker || other->GetInstance( ) != attacker.GetInstance( ) ) {
			continue;
		}
		const int points = other == &victim ? victimScore : gameLocal.mpGame.GetScore( other );
		if ( points > score ) {
			++rank;
		} else if ( points == score ) {
			tied = true;
		}
	}
	const char *suffixes[] = { "NUMBER_TH", "NUMBER_ST", "NUMBER_ND", "NUMBER_RD" };
	idStr		place;
	if ( tied ) {
		place = ObituaryTextMP( table, academy, "TIED_FOR" ) + " ";
	}
	place += va( "%d", rank );
	place += ObituaryTextMP( table, academy, suffixes[ PlaceSuffixMP( rank ) ] );
	place += " ";
	place += ObituaryTextMP( table, academy, "PLACE_WITH" );
	place += va( " %d.", score );
	return place;
}

static bool ObituaryMP( idPlayer *attacker, int score, idPlayer *victim, int victimScore, int method ) {
	const gameVariant_t variant = gameLocal.GameVariant( );
	const bool			academy = variant == gameVariant_t::JK3MP;
	if ( !victim || ( !academy && variant != gameVariant_t::JK2MP ) ) {
		return false;
	}
	const idDict *table = gameLocal.FindEntityDefDict( academy ? "jk3/hud/server" : "jk2/hud/server", false );
	if ( !table ) {
		return false;
	}
	const idDict &info	 = gameLocal.userInfo[ victim->entityNumber ];
	idStr		  target = info.GetString( "ui_name" );
	target.RemoveEscapes( S_ESCAPE_ICON | S_ESCAPE_COMMAND );
	target += "^7";
	const char *specific = ObituaryKeyMP( ObituaryCauseMP( method ), attacker == victim );
	idStr		token	 = "DIED_GENERIC";
	if ( attacker == victim ) {
		const char *sex = info.GetString( "sex", victim->spawnArgs.GetString( "gender", "male" ) );
		token			= specific ? specific : SuicideKeyMP( academy, method );
		token += !idStr::Icmp( sex, "female" ) || !idStr::Icmp( sex, "f" )	 ? "_FEMALE"
				 : !idStr::Icmp( sex, "neuter" ) || !idStr::Icmp( sex, "n" ) ? "_GENDERLESS"
																			 : "_MALE";
	} else if ( attacker ) {
		token = specific ? specific : method == MAX_WEAPONS + 1 ? "KILLED_TELEFRAG" : KillKeyMP( academy, method );
	}
	const idStr cause = ObituaryTextMP( *table, academy, token );
	if ( cause.IsEmpty( ) ) {
		return false;
	}
	if ( !attacker || attacker == victim ) {
		gameLocal.Printf( "%s %s\n", target.c_str( ), cause.c_str( ) );
		return true;
	}

	idStr killer = gameLocal.userInfo[ attacker->entityNumber ].GetString( "ui_name" );
	killer.RemoveEscapes( S_ESCAPE_ICON | S_ESCAPE_COMMAND );
	gameLocal.Printf( "%s %s %s^7\n", target.c_str( ), cause.c_str( ), killer.c_str( ) );
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && ( local == attacker || ( local->spectating && local->spectator == attacker->entityNumber ) ) ) {
		idStr notice = ObituaryTextMP( *table, academy, "KILLED_MESSAGE" ) + " " + target;
		// Academy comments out the Jedi Master warning. Duel and team games
		// keep only the kill line, even when the attacker is tied for first.
		if ( gameLocal.gameType == GAME_DM ) {
			if ( !academy && JediMasterMP( ) && !MasterPlayerMP( *attacker ) && !MasterPlayerMP( *victim ) ) {
				if ( FindMasterMP( attacker->GetInstance( ) ) ) {
					notice += "\n";
					notice += ObituaryTextMP( *table, academy, "JMKILLED_NOTJM" );
				}
			} else {
				notice += ".\n";
				notice += PlaceStringMP( *table, academy, *attacker, score, *victim, victimScore );
			}
		}
		jkxClassicMatchHud::CenterPrint( *local, notice );
	}
	return true;
}
}
