// Copyright (C) 2026 JKX
#include "Match.h"
#include "../ArenaSpecial.h"

static idCVar g_showDuelHealths( "g_showDuelHealths", "0", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO,
								 "Academy Duel health bars: 1 spectator, 2 also opponent" );

static idCVar cg_drawEnemyInfo( "cg_drawEnemyInfo", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
								"Show Classic duel opponent information" );

static bool MatchAcademyMP( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
}

static const char *MatchLabelMP( const char *leaf, const char *fallback ) {
	const char *value = jkxClassicMatchHud::LocalizedTokenMP( jkx::TokenSectionMP( MatchAcademyMP( ), false ), leaf );
	return value ? value : common->GetLocalizedString( fallback );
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

static void DrawDuelistHealthJK3MP( const idPlayer &actor, float x, float y, bool spectator ) {
	const idPlayer		  *viewer = gameLocal.GetLocalPlayer( );
	const rvDuelGameState *duel	  = MatchDuelMP( );
	if ( !viewer || !duel || actor.GetInstance( ) != viewer->GetInstance( ) ) {
		return;
	}
	const bool current =
		!gameLocal.isClient || ( !actor.fl.networkStale && actor.snapshotSequence == viewer->snapshotSequence );
	const int health = current ? actor.health : duel->PublishedHealthJK3MP( actor );
	if ( !MatchAcademyMP( ) || !jkx::ShowDuelHealthJK3MP( gameLocal.serverInfo.GetInt( "g_showDuelHealths" ), spectator,
														  gameLocal.gameType == GAME_DUEL,
														  rvDuelGameState::PowerDuel( ), current || health >= 0 ) ) {
		return;
	}
	// CG_DrawHealthBarRough uses 100 as a fixed interface reference, even
	// for a fresh spawn with bonus health. Outside PVS use the server pair.
	const float		  ratio = jkx::DuelHealthRatioJK3MP( health );
	const float		  fill	= 62 * ratio;
	const float		  red	= .5f + .2f * ratio;
	const idMaterial *white = declManager->FindMaterial( "_white" );
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( x, y, 64, 1, 0, 0, 1, 1, white );
	renderSystem->DrawStretchPic( x, y + 7, 64, 1, 0, 0, 1, 1, white );
	renderSystem->DrawStretchPic( x, y + 1, 1, 6, 0, 0, 1, 1, white );
	renderSystem->DrawStretchPic( x + 63, y + 1, 1, 6, 0, 0, 1, 1, white );
	if ( fill > 0 ) {
		renderSystem->SetColor4( red, 0, 0, .7f );
		renderSystem->DrawStretchPic( x + 1, y + 1, fill, 6, 0, 0, 1, 1, white );
	}
	if ( fill < 62 ) {
		renderSystem->SetColor4( red * .5f, 0, 0, .7f );
		renderSystem->DrawStretchPic( x + 1 + fill, y + 1, 62 - fill, 6, 0, 0, 1, 1, white );
	}
	renderSystem->SetColor( colorWhite );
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
			DrawDuelistHealthJK3MP( *first, 70, 356, true );
			// Raven's second bar kept its old coordinates after the PC
			// portraits moved inward. Anchor both to the current portraits.
			DrawDuelistHealthJK3MP( *second, 516, 356, true );
			const int limit = gameLocal.serverInfo.GetInt( "si_fragLimit" );
			jkxClassicMatchHud::FontLine( va( "%d/%d", gameLocal.mpGame.GetScore( first ), limit ), 90, 340,
										  colorWhite );
			jkxClassicMatchHud::FontLine( va( "%d/%d", gameLocal.mpGame.GetScore( second ), limit ), 536, 340,
										  colorWhite );
		}
	}
	idStr title = first->GetUserInfo( )->GetString( "ui_name" );
	title += academy ? "^7 " : " ";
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

static void DrawFollowMP( const idPlayer &view, idUserInterface &hud ) {
	const rvDuelGameState *duel = MatchDuelMP( );
	if ( hud.GetStateBool( "oq4_following" ) ) {
		const jkx::duelTeam_t role = duel && duel->PowerDuel( ) ? MatchRoleMP( *duel, view ) : jkx::duelTeam_t::FREE;
		const char			 *key  = role == jkx::duelTeam_t::LONE	   ? "FOLLOWINGLONE"
									 : role == jkx::duelTeam_t::DOUBLE ? "FOLLOWINGDOUBLE"
																	   : "FOLLOWING";
		jkxClassicMatchHud::Proportional( MatchLabelMP( key, "#str_981135" ), 320, 60, 620, colorWhite, 1, true );
		jkxClassicMatchHud::Proportional( hud.GetStateString( "oq4_follow_name" ), 320, 80, 620, colorWhite, 2, true );
	}
}

void jkxClassicMatchHud::DrawFreeSpectatorMP( ) {
	const rvDuelGameState *duel	   = MatchDuelMP( );
	const bool			   academy = MatchAcademyMP( );
	const idStr			   title   = duel ? DuelTitleMP( *duel, true ) : idStr( "" );
	Proportional( title.IsEmpty( ) ? MatchLabelMP( "SPECTATOR", "#str_981206" ) : title.c_str( ), 320,
				  academy && title.IsEmpty( ) ? 400 : 420, 620, colorWhite, 1, true );
	if ( duel ) {
		Proportional( MatchLabelMP( "WAITING_TO_PLAY", "#str_981133" ), 320, academy ? 50 : 440, 620, colorWhite, 1,
					  true );
	} else {
		Proportional( MatchLabelMP( academy && gameLocal.IsTeamGame( ) ? "SPEC_TEAMJOIN" : "SPEC_CHOOSEJOIN",
									academy ? "#str_91205168" : "#str_981206" ),
					  320, academy ? 420 : 440, 620, colorWhite, 1, true );
	}
}

static bool DrawDuelOpponentMP( const idPlayer &view, float &bottom ) {
	if ( !cg_drawEnemyInfo.GetBool( ) || view.health <= 0 || view.spectating || rvDuelGameState::PowerDuel( ) ) {
		return false;
	}
	const rvDuelGameState *duel		   = MatchDuelMP( );
	const int			   privateSlot = view.spawnArgs.GetInt( "privateDuelOpponent" ) - 1;
	const int  slot = privateSlot >= 0 || !duel
						  ? privateSlot
						  : jkx::DuelOpponentMP( view.entityNumber, duel->GetContender( 0 ), duel->GetContender( 1 ) );
	const bool master = jkx::JediMasterMP( );
	idPlayer  *other  = master ? jkx::FindMasterMP( view.GetInstance( ) ) : MatchPlayerMP( slot );
	if ( master && !other ) {
		const char *image = MatchAcademyMP( ) ? "jk3/classic/w_icon_lightsaber" : "textures/jk2/saber_icon";
		MatchIconMP( declManager->FindMaterial( image, false ), 568, bottom + 5, 60 );
		bottom += 65;
		jkxClassicMatchHud::Text( MatchLabelMP( "GET_SABER", MatchAcademyMP( ) ? "#str_91205202" : "#str_90000629" ),
								  630, bottom + 8, 155, colorWhite, 1, true );
		bottom += 18;
		return true;
	}
	if ( !other || other->GetInstance( ) != view.GetInstance( ) ||
		 ( !master && privateSlot >= 0 &&
		   other->spawnArgs.GetInt( "privateDuelOpponent" ) != view.entityNumber + 1 ) ) {
		return false;
	}
	const idMaterial *icon = MatchPortraitMP( *other );
	if ( !icon && !MatchAcademyMP( ) ) {
		return false;
	}
	bottom += 5;
	MatchIconMP( icon, 575, bottom, 60 );
	bottom += 60;
	jkxClassicMatchHud::Text( other->GetUserInfo( )->GetString( "ui_name" ), 630, bottom + 8, 155, colorWhite, 1,
							  true );
	const char *label = master ? MatchLabelMP( "MASTERY7", MatchAcademyMP( ) ? "#str_91205161" : "#str_90000588" )
							   : MatchLabelMP( "DUELING", "#str_981134" );
	jkxClassicMatchHud::Text( label, 630, bottom + 23, 155, colorWhite, 1, true );
	bottom += 32;
	if ( MatchAcademyMP( ) && duel ) {
		jkxClassicMatchHud::Text( va( "%d/%d", gameLocal.mpGame.GetScore( other->entityNumber ),
									  gameLocal.serverInfo.GetInt( "si_fragLimit" ) ),
								  630, bottom + 7, 120, colorWhite, .93f, true );
		bottom += 15;
		if ( slot == duel->GetContender( 0 ) || slot == duel->GetContender( 1 ) ) {
			DrawDuelistHealthJK3MP( *other, 575, bottom, false );
		}
	}
	return true;
}
