// Copyright (C) 2026 JKX
#include "../../jk3mp/SiegeClass.h"
#include "../ScoreFeedback.h"

static void BoardLabelMP( const char *text, int x, int y, int width, float scale = 1.f, bool smallFont = false ) {
	// CG_Text_Paint maps ITEM_TEXTSTYLE_OUTLINED to a single drop shadow.
	jkxClassicMatchHud::Proportional( text, x, y, width, colorWhite, scale, false, smallFont, true );
}

static idStr BoardPlaceMP( const jkxScoreRow *rows, int count, int rank ) {
	const char *suffixes[] = { "NUMBER_TH", "NUMBER_ST", "NUMBER_ND", "NUMBER_RD" };
	idStr		place;
	if ( rank + 1 < count ) {
		const jkxScoreRow &next = rows[ rank + 1 ];
		if ( jkx::BoardSharesRankMP( rows[ rank ].score, next.score, next.spectator, next.ping ) ) {
			place = MatchLabelMP( "TIED_FOR", "" );
			if ( !place.IsEmpty( ) ) {
				place += " ";
			}
		}
	}
	place += va( "%d", rank + 1 );
	place += MatchLabelMP( suffixes[ jkx::PlaceSuffixMP( rank + 1 ) ], "" );
	return place;
}

static void BoardSummaryMP( const jkxScoreRow *rows, int count, int mine, int rank, bool review ) {
	const bool			   academy = MatchAcademyMP( );
	const rvDuelGameState *duel	   = review ? MatchDuelMP( ) : NULL;
	idPlayer			  *winner  = duel ? duel->ReviewWinnerMP( ) : NULL;
	const idPlayer		  *viewer  = mine >= 0 && !rows[ mine ].spectator ? MatchPlayerMP( rows[ mine ].client ) : NULL;
	idPlayer			  *killer  = viewer && viewer->health <= 0 ? viewer->lastKiller.GetEntity( ) : NULL;
	const bool			   killed  = killer && killer != viewer && killer->GetInstance( ) == viewer->GetInstance( );
	idStr				   title   = duel && !winner ? DuelTitleMP( *duel, false ) : idStr( "" );
	const jkx::boardTitleMP_t line = jkx::BoardTitleMP( academy, review, winner != NULL, !title.IsEmpty( ), killed );
	if ( line == jkx::boardTitleMP_t::WINNER ) {
		title = winner->GetUserInfo( )->GetString( "ui_name" );
		title += academy ? "^7 " : " ";
		title += MatchLabelMP( "DUEL_WINS", "" );
	} else if ( line == jkx::boardTitleMP_t::KILLER ) {
		title = MatchLabelMP( "KILLEDBY", "" );
		title += " ";
		title += killer->GetUserInfo( )->GetString( "ui_name" );
	} else if ( line == jkx::boardTitleMP_t::DEFAULT ) {
		title = review ? common->GetLocalizedString( "#str_981207" ) : gameLocal.serverInfo.GetString( "si_name" );
	}
	if ( !title.IsEmpty( ) ) {
		title.RemoveEscapes( S_ESCAPE_ICON | S_ESCAPE_COMMAND );
		jkxClassicMatchHud::Proportional( title, 320, 40, 620, colorWhite, 1, true, false, true );
	}
	if ( gameLocal.IsTeamGame( ) ) {
		if ( jkx::SiegeJK3MP( ) ) {
			// Siege rounds announce a winner, never the running frag lead.
			const int winner = cvarSystem->GetCVarInteger( "g_siegeWinTeam" );
			if ( winner == 1 || winner == 2 ) {
				MatchLineMP( MatchLabelMP( winner == 1 ? "SIEGETEAM1WIN" : "SIEGETEAM2WIN", "#str_981207" ), 60 );
			}
			return;
		}
		const int red  = gameLocal.mpGame.GetScoreForTeam( TEAM_MARINE );
		const int blue = gameLocal.mpGame.GetScoreForTeam( TEAM_STROGG );
		if ( red == blue ) {
			MatchLineMP( va( "%s %d", MatchLabelMP( "TIEDAT", "#str_981138" ), red ), 60 );
		} else {
			const char *lead =
				red > blue ? MatchLabelMP( "RED_LEADS", "#str_981136" ) : MatchLabelMP( "BLUE_LEADS", "#str_981137" );
			MatchLineMP( va( "%s %d / %d", lead, Max( red, blue ), Min( red, blue ) ), 60 );
		}
	} else if ( rank >= 0 && !rvDuelGameState::PowerDuel( ) ) {
		const char *place = MatchLabelMP( "PLACE", "" );
		const char *of	  = MatchLabelMP( "OF", "" );
		const char *with  = MatchLabelMP( "WITH", "" );
		if ( *place && *of && *with ) {
			const idStr standing = BoardPlaceMP( rows, count, rank );
			MatchLineMP( va( "%s %s (%s %d) %s %d", standing.c_str( ), place, of, count, with, rows[ mine ].score ),
						 60 );
		} else {
			MatchLineMP(
				va( "%d/%d   %s %d", rank + 1, count, common->GetLocalizedString( "#str_981195" ), rows[ mine ].score ),
				60 );
		}
	}
}

static const idMaterial *BoardClassIconJK3MP( const jkxScoreRow &row ) {
	idPlayer *actor = MatchPlayerMP( row.client );
	if ( !actor || row.spectator || row.ping < 0 || ( row.team != TEAM_MARINE && row.team != TEAM_STROGG ) ) {
		return NULL;
	}
	idStr		  stem = gameLocal.serverInfo.GetString( "si_map" );
	const idDict *map  = MultiplayerResolveMapDecl( stem );
	const int	  side = row.team == TEAM_MARINE ? 1 : 2;
	if ( !map ) {
		return NULL;
	}
	// The approved loadout travels with the active life. Outside the
	// snapshot only the public class name can identify the class.
	const idPlayer *viewer	 = gameLocal.GetLocalPlayer( );
	const bool		current	 = !gameLocal.isClient || ( viewer && actor->snapshotSequence == viewer->snapshotSequence );
	const int		approved = actor->spawnArgs.GetInt( "siege_class_side" ) == side
								   ? jkx::FindSiegeClassJK3MP( *map, side, actor->spawnArgs.GetString( "siege_class" ) )
								   : 0;
	const idDict   *info	 = actor->GetUserInfo( );
	const int		requested = info ? jkx::FindSiegeClassJK3MP( *map, side, info->GetString( "siegeclass" ) ) : 0;
	const int		slot	  = jkx::BoardClassSlotJK3MP( approved, requested, current );
	if ( !slot ) {
		return NULL;
	}
	// Match the converted theme by team, slot and class name, as on the
	// class-selection page. Never take a shader path from userinfo.
	stem.StripPath( );
	stem.StripFileExtension( );
	const idDict *menu = gameLocal.FindEntityDefDict( "jk3/hud/" + stem, false );
	const idStr	  key  = va( "team%d_class%d_", side, slot );
	const char	 *name = map->GetString( va( "siege%d_class%d_name", side, slot ) );
	if ( !menu || !*name || idStr::Icmp( name, menu->GetString( key + "name" ) ) ) {
		return NULL;
	}
	const char *icon = menu->GetString( key + "icon" );
	return *icon ? declManager->FindMaterial( icon, false ) : NULL;
}

static void BoardMarkerMP( const jkxScoreRow &row, int y, float scale ) {
	const int flag = row.powerups & ( jkx::SCORE_NEUTRAL_FLAG | jkx::SCORE_RED_FLAG | jkx::SCORE_BLUE_FLAG );
	if ( flag && cg_drawIcons.GetBool( ) ) {
		const float side = jkx::FlagSideMP( MatchAcademyMP( ), scale == 1.f );
		if ( !DrawFlagModelMP( flag, y, side ) ) {
			if ( flag & jkx::SCORE_NEUTRAL_FLAG ) {
				const idMaterial *white = declManager->FindMaterial( "_white" );
				renderSystem->SetColor( colorWhite );
				renderSystem->DrawStretchPic( 81, y + 3, 2, 13, 0, 0, 1, 1, white );
				renderSystem->DrawStretchPic( 83, y + 3, 9, 6, 0, 0, 1, 1, white );
			} else {
				const char *image = va( "%s/classic/mpi_%sflag", MatchAcademyMP( ) ? "jk3" : "jk2",
										flag & jkx::SCORE_RED_FLAG ? "r" : "b" );
				MatchIconMP( declManager->FindMaterial( image, false ), jkx::FLAG_X_MP, y, side );
			}
		}
	} else if ( rvDuelGameState::PowerDuel( ) ) {
		const rvDuelGameState *duel	 = MatchDuelMP( );
		const idPlayer		  *actor = MatchPlayerMP( row.client );
		if ( duel && actor ) {
			const jkx::duelTeam_t role = MatchRoleMP( *duel, *actor );
			if ( role == jkx::duelTeam_t::LONE || role == jkx::duelTeam_t::DOUBLE ) {
				const char *icon =
					role == jkx::duelTeam_t::LONE ? "jk3/classic/pduel_icon_lone" : "jk3/classic/pduel_icon_double";
				// OpenJK fits role badges to the same column and row as carried flags.
				MatchIconMP( declManager->FindMaterial( icon, false ), jkx::FLAG_X_MP, y,
							 jkx::FlagSideMP( true, scale == 1.f ) );
			}
		}
	} else if ( jkx::SiegeJK3MP( ) ) {
		MatchIconMP( BoardClassIconJK3MP( row ), jkx::FLAG_X_MP, y, scale == 1.f ? 24 : 12 );
	}
	if ( row.reviewReady ) {
		BoardLabelMP( MatchLabelMP( "READY", "#str_41711" ), MatchAcademyMP( ) ? 51 : 36, y + 2, 47, .7f * scale );
	}
}
