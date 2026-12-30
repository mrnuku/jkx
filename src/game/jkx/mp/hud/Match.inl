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

static int CurrentJoinStripMP( const jkx::controls_t &state ) {
	// A spectator can follow another player while queued for a Power Duel
	// role. Only the local client's accepted team or role belongs here.
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local ) {
		return -1;
	}
	const char *action = "team free";
	if ( state.academy && jkx::JoinModeMP( ) == 4 ) {
		const rvDuelGameState *duel = MatchDuelMP( );
		const jkx::duelTeam_t  role = duel ? MatchRoleMP( *duel, *local ) : jkx::duelTeam_t::UNASSIGNED;
		if ( role != jkx::duelTeam_t::LONE && role != jkx::duelTeam_t::DOUBLE ) {
			return -1;
		}
		action = role == jkx::duelTeam_t::LONE ? "duelteam single" : "duelteam double";
	} else if ( local->spectating ) {
		action = "team s";
	} else if ( gameLocal.IsTeamGame( ) ) {
		action = local->team == TEAM_MARINE ? "team red" : "team blue";
	}
	for ( int i = 0; i < state.page->GetInt( "join_count" ); ++i ) {
		if ( state.JoinVisible( i ) && jkx::MenuEqual( state.page->GetString( va( "join%d_command", i ) ), action ) ) {
			return state.page->GetInt( va( "join%d_strip", i ) );
		}
	}
	return -1;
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

static idUserInterface *MatchPanelMP( const char *phase ) {
	idUserInterface *doc = jkx::StatusDocument( jkx::STATUS_DUEL );
	if ( doc ) {
		doc->SetStateString( "phase", phase );
	}
	return doc;
}

static void PresentMatchMP( idUserInterface &doc ) {
	doc.StateChanged( gameLocal.realClientTime );
	doc.Redraw( gameLocal.realClientTime );
}

static void MatchIconMP( idUserInterface &doc, const char *key, const idMaterial *icon ) {
	doc.SetStateString( key, icon ? va( "q4-decl/%s", icon->GetName( ) ) : "" );
}

static void MatchNameMP( idUserInterface &doc, const char *key, const char *text, float points, float width,
						 int limit = 16, float scale = 1.f ) {
	const idStr name = text;
	PublishNameRunsMP( doc, key, name, colorWhite, limit );
	// Match the retained lowpixel spans, including the localized font and
	// text scale. Color escapes have no advance in the displayed name.
	const controlTypeface_t type( true );
	const char			   *plain = doc.GetStateString( va( "%splain", key ) );
	const float				size  = type.Fit( plain, width, TextScaleMP( points * scale ) );
	doc.SetStateFloat( va( "%sScale", key ), size / points );
}

static void MatchLineMP( const char *text, float y, float scale = 1.f ) {
	if ( idUserInterface *doc = MatchPanelMP( "announcement" ) ) {
		MatchNameMP( *doc, "notice", text, 20, 620, 48, scale );

		doc->SetStateFloat( "noticeY", y );

		PresentMatchMP( *doc );
	}
}

static void DrawDuelistHealthJK3MP( idUserInterface &doc, const char *key, const idPlayer &actor, bool spectator ) {
	doc.SetStateFloat( key, -1 );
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
	doc.SetStateFloat( key, jkx::DuelHealthRatioJK3MP( health ) );
}

static idStr DuelTitleMP( const rvDuelGameState &duel, idUserInterface *doc = nullptr ) {
	idPlayer *first	 = MatchPlayerMP( duel.GetContender( 0 ) );
	idPlayer *second = MatchPlayerMP( duel.GetContender( 1 ) );
	idPlayer *third	 = duel.PowerDuel( ) ? MatchPlayerMP( duel.GetContender( 2 ) ) : NULL;
	if ( !first || !second ) {
		return "";
	}
	const bool academy = MatchAcademyMP( );
	if ( doc ) {
		const idMaterial *left	= MatchPortraitMP( *first );
		const idMaterial *right = MatchPortraitMP( *second );
		if ( academy || ( left && right ) ) {
			MatchIconMP( *doc, "first", left );
			MatchIconMP( *doc, "second", right );
		}
		if ( third ) {
			MatchIconMP( *doc, "third", MatchPortraitMP( *third ) );
		} else if ( academy && !duel.PowerDuel( ) ) {
			DrawDuelistHealthJK3MP( *doc, "leftHealth", *first, true );
			DrawDuelistHealthJK3MP( *doc, "rightHealth", *second, true );
			const int limit = gameLocal.serverInfo.GetInt( "si_fragLimit" );
			doc->SetStateString( "leftScore", va( "%d/%d", gameLocal.mpGame.GetScore( first ), limit ) );
			doc->SetStateString( "rightScore", va( "%d/%d", gameLocal.mpGame.GetScore( second ), limit ) );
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
		if ( idUserInterface *doc = MatchPanelMP( "following" ) ) {
			doc->SetStateString( "role", MatchLabelMP( key, "#str_981135" ) );
			MatchNameMP( *doc, "followed", hud.GetStateString( "oq4_follow_name" ), 40, 620 );
			PresentMatchMP( *doc );
		}
	}
}

void jkxClassicMatchHud::DrawFreeSpectatorMP( ) {
	const idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || !local->spectating || local->spectator != local->entityNumber || jkx::SiegePanelActiveJK3MP( ) ||
		 jkx::CurrentForceMenuMP( ) ||
		 ( local->IsType( jkxMultiplayerPlayer::Type ) &&
		   static_cast<const jkxMultiplayerPlayer *>( local )->scoreDisplay.visible ) ) {
		return;
	}
	idUserInterface *doc = MatchPanelMP( "spectator" );
	if ( !doc )
		return;
	for ( const char *key : { "first", "second", "third", "leftScore", "rightScore" } )
		doc->SetStateString( key, "" );
	doc->SetStateFloat( "leftHealth", -1 );
	doc->SetStateFloat( "rightHealth", -1 );
	const rvDuelGameState *duel	   = MatchDuelMP( );
	const bool			   academy = MatchAcademyMP( );
	const idStr			   title   = duel ? DuelTitleMP( *duel, doc ) : idStr( "" );
	// Keep one em clear inside each portrait for the retained colored runs.
	const float titleWidth = 640 - 2 * ( 10 + 64 + 20 );
	MatchNameMP( *doc, "versus", title.IsEmpty( ) ? MatchLabelMP( "SPECTATOR", "#str_981206" ) : title.c_str( ), 20,
				 title.IsEmpty( ) ? 620 : titleWidth, 48 );
	doc->SetStateString( "join",
						 duel ? MatchLabelMP( "WAITING_TO_PLAY", "#str_981133" )
							  : MatchLabelMP( academy && gameLocal.IsTeamGame( ) ? "SPEC_TEAMJOIN" : "SPEC_CHOOSEJOIN",
											  academy ? "#str_91205168" : "#str_981206" ) );
	PresentMatchMP( *doc );
}

static idUserInterface *MatchOpponentMP( const idMaterial *icon, float top, const char *name, const char *label,
										 bool saber = false, bool leader = false ) {
	idUserInterface *doc = MatchPanelMP( "opposing" );
	if ( doc ) {
		const idStr text	 = name;
		const idStr standing = label;
		MatchIconMP( *doc, "portrait", icon );
		doc->SetStateBool( "saber", saber );
		doc->SetStateFloat( "top", top );
		doc->SetStateFloat( "step", leader ? TextScaleMP( 15 ) : 15 );
		doc->SetStateString( "standing", standing );
		doc->SetStateString( "score", "" );
		doc->SetStateFloat( "health", -1 );
		MatchNameMP( *doc, "rival", text, 15, leader ? 180 : 155 );
	}
	return doc;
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
		if ( idUserInterface *doc = MatchOpponentMP(
				 declManager->FindMaterial( image, false ), bottom + 5,
				 MatchLabelMP( "GET_SABER", MatchAcademyMP( ) ? "#str_91205202" : "#str_90000629" ), "", true ) )
			PresentMatchMP( *doc );
		bottom += 83;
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
	const char *label = master ? MatchLabelMP( "MASTERY7", MatchAcademyMP( ) ? "#str_91205161" : "#str_90000588" )
							   : MatchLabelMP( "DUELING", "#str_981134" );
	idUserInterface *doc   = MatchOpponentMP( icon, bottom + 5, other->GetUserInfo( )->GetString( "ui_name" ), label );
	bottom += 97;
	if ( MatchAcademyMP( ) && duel ) {
		bottom += 15;
		if ( doc ) {
			doc->SetStateString( "score", va( "%d/%d", gameLocal.mpGame.GetScore( other->entityNumber ),
											  gameLocal.serverInfo.GetInt( "si_fragLimit" ) ) );
			if ( slot == duel->GetContender( 0 ) || slot == duel->GetContender( 1 ) )
				DrawDuelistHealthJK3MP( *doc, "health", *other, false );
		}
	}
	if ( doc )
		PresentMatchMP( *doc );
	return true;
}
