#include "Match.h"

static idCVar cg_drawEnemyInfo( "cg_drawEnemyInfo", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								"Show Classic duel opponent information" );

static bool MatchAcademyMP( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
}

static const char *MatchLabelMP( const char *leaf, const char *fallback ) {
	const bool	  academy = MatchAcademyMP( );
	const idDict *table	  = gameLocal.FindEntityDefDict( academy ? "jk3/hud/server" : "jk2/hud/server", false );
	const char	 *key	  = table ? table->GetString( va( "%s_%s", academy ? "MP_INGAME" : "INGAMETEXT", leaf ) ) : "";
	return common->GetLocalizedString( *key ? key : fallback );
}

static idPlayer *MatchPlayerMP( int slot ) {
	return slot >= 0 && slot < gameLocal.numClients && slot < MAX_CLIENTS ? gameLocal.GetClientByNum( slot ) : NULL;
}

static const rvDuelGameState *MatchDuelMP( ) {
	const rvGameState *state = gameLocal.mpGame.GetGameState( );
	return gameLocal.gameType == GAME_DUEL && state && state->IsType( rvDuelGameState::GetClassType( ) )
			   ? static_cast<const rvDuelGameState *>( state )
			   : NULL;
}

static jkx::duelTeam_t MatchRoleMP( const rvDuelGameState &duel, const idPlayer &actor ) {
	if ( gameLocal.isClient && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		return static_cast<const jkxMultiplayerPlayer &>( actor ).DuelRoleMP( );
	}
	return duel.GetDuelTeam( actor.entityNumber );
}

static const idMaterial *MatchPortraitMP( const idPlayer &actor ) {
	const bool	  academy = MatchAcademyMP( );
	const idDict *icons	  = gameLocal.FindEntityDefDict( academy ? "jk3/hud/portraits" : "jk2/hud/portraits", false );
	if ( !icons ) {
		return NULL;
	}
	idStr model = actor.spawnArgs.GetString( "model" );
	if ( academy ) {
		// CG_RegisterClientModelname uses the head from a compound skin.
		const idStr skin  = actor.spawnArgs.GetString( "skin" );
		const int	head  = skin.Find( "/head_" );
		const int	torso = skin.Find( "_torso_" );
		if ( head >= 0 && torso > head ) {
			model += idStr( skin, head, torso );
		}
	}
	const char *material = icons->GetString( model );
	return *material ? declManager->FindMaterial( material, false ) : NULL;
}

static void MatchIconMP( const idMaterial *icon, float x, float y, float size ) {
	if ( icon ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic( x, y, size, size, 0, 0, 1, 1, icon );
	}
}

static void MatchLineMP( const char *text, float y, float scale = 1.f ) {
	jkxClassicMatchHud::Text( text, 320, y + 10 * scale, 620, colorWhite, scale * 20 / 15 );
}

static idStr DuelTitleMP( const rvDuelGameState &duel, bool icons ) {
	idPlayer *first	 = MatchPlayerMP( duel.GetContender( 0 ) );
	idPlayer *second = MatchPlayerMP( duel.GetContender( 1 ) );
	idPlayer *third	 = duel.PowerDuel( ) ? MatchPlayerMP( duel.GetContender( 2 ) ) : NULL;
	if ( !first || !second ) {
		return "";
	}
	const bool academy = MatchAcademyMP( );
	if ( icons ) {
		const idMaterial *left	= MatchPortraitMP( *first );
		const idMaterial *right = MatchPortraitMP( *second );
		if ( academy || ( left && right ) ) {
			MatchIconMP( left, academy ? 70 : 10, academy ? 368 : 384, 64 );
			MatchIconMP( right, academy ? 516 : 566, academy ? 368 : 384, 64 );
		}
		if ( third ) {
			MatchIconMP( MatchPortraitMP( *third ), 516, 480 - 64 * 2.8f, 64 );
		} else if ( academy && !duel.PowerDuel( ) ) {
			const int limit = gameLocal.serverInfo.GetInt( "si_fragLimit" );
			jkxClassicMatchHud::FontLine( va( "%d/%d", gameLocal.mpGame.GetScore( first ), limit ), 90, 340,
										  colorWhite );
			jkxClassicMatchHud::FontLine( va( "%d/%d", gameLocal.mpGame.GetScore( second ), limit ), 536, 340,
										  colorWhite );
		}
	}
	idStr title = first->GetUserInfo( )->GetString( "ui_name" );
	title += "^7 ";
	title += MatchLabelMP( "SPECHUD_VERSUS", academy ? "#str_91205163" : "#str_90008230" );
	title += " ";
	title += second->GetUserInfo( )->GetString( "ui_name" );
	if ( third ) {
		title += "^7 ";
		title += MatchLabelMP( "AND", "#str_91205231" );
		title += " ";
		title += third->GetUserInfo( )->GetString( "ui_name" );
	}
	return title;
}

static void DrawSpectatorMP( const idPlayer &view, idUserInterface &hud ) {
	const rvDuelGameState *duel = MatchDuelMP( );
	if ( hud.GetStateBool( "oq4_following" ) ) {
		const jkx::duelTeam_t role = duel && duel->PowerDuel( ) ? MatchRoleMP( *duel, view ) : jkx::duelTeam_t::FREE;
		const char			 *key  = role == jkx::duelTeam_t::LONE	   ? "FOLLOWINGLONE"
									 : role == jkx::duelTeam_t::DOUBLE ? "FOLLOWINGDOUBLE"
																	   : "FOLLOWING";
		MatchLineMP( MatchLabelMP( key, "#str_981135" ), 60 );
		MatchLineMP( hud.GetStateString( "oq4_follow_name" ), 80, 2 );
		return;
	}
	const bool	academy = MatchAcademyMP( );
	const idStr title	= duel ? DuelTitleMP( *duel, true ) : idStr( "" );
	MatchLineMP( title.IsEmpty( ) ? MatchLabelMP( "SPECTATOR", "#str_981206" ) : title.c_str( ),
				 academy && title.IsEmpty( ) ? 400 : 420 );
	if ( duel ) {
		MatchLineMP( MatchLabelMP( "WAITING_TO_PLAY", "#str_981133" ), academy ? 50 : 440 );
	} else {
		MatchLineMP( MatchLabelMP( academy && gameLocal.IsTeamGame( ) ? "SPEC_TEAMJOIN" : "SPEC_CHOOSEJOIN",
								   academy ? "#str_91205168" : "#str_981206" ),
					 academy ? 420 : 440 );
	}
}

static bool DrawDuelOpponentMP( const idPlayer &view, float &bottom ) {
	if ( !cg_drawEnemyInfo.GetBool( ) || view.health <= 0 || view.spectating || rvDuelGameState::PowerDuel( ) ) {
		return false;
	}
	const rvDuelGameState *duel		   = MatchDuelMP( );
	const int			   privateSlot = view.spawnArgs.GetInt( "privateDuelOpponent" ) - 1;
	const int slot	= privateSlot >= 0 || !duel
						  ? privateSlot
						  : jkx::DuelOpponentMP( view.entityNumber, duel->GetContender( 0 ), duel->GetContender( 1 ) );
	idPlayer *other = MatchPlayerMP( slot );
	if ( !other || other->GetInstance( ) != view.GetInstance( ) ||
		 ( privateSlot >= 0 && other->spawnArgs.GetInt( "privateDuelOpponent" ) != view.entityNumber + 1 ) ) {
		return false;
	}
	const idMaterial *icon = MatchPortraitMP( *other );
	if ( !icon && !MatchAcademyMP( ) ) {
		return false;
	}
	MatchIconMP( icon, 575, bottom, 60 );
	bottom += 60;
	jkxClassicMatchHud::Text( other->GetUserInfo( )->GetString( "ui_name" ), 630, bottom + 8, 155, colorWhite, 1,
							  true );
	jkxClassicMatchHud::Text( MatchLabelMP( "DUELING", "#str_981134" ), 630, bottom + 23, 155, colorWhite, 1, true );
	bottom += 32;
	if ( MatchAcademyMP( ) && duel ) {
		jkxClassicMatchHud::Text( va( "%d/%d", gameLocal.mpGame.GetScore( other->entityNumber ),
									  gameLocal.serverInfo.GetInt( "si_fragLimit" ) ),
								  630, bottom + 7, 120, colorWhite, .93f, true );
		bottom += 15;
	}
	return true;
}
