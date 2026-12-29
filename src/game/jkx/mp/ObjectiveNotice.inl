// Copyright (C) 2026 JKX
#include "Objective.h"

namespace jkx {
static idStr ObjectiveMessageMP( int team, int notice ) {
	idPlayer *local		= gameLocal.GetLocalPlayer( );
	const int objective = NoticeObjectiveMP( notice );
	if ( !local || ( team != TEAM_MARINE && team != TEAM_STROGG ) || notice < 0 || objective > 16 ||
		 NoticeActivatorMP( notice ) >= MAX_CLIENTS ) {
		return "";
	}
	const bool		saga = gameLocal.GameVariant( ) == gameVariant_t::JK2MP;
	const idPlayer *view = local;
	if ( saga && local->spectating ) {
		// SpectatorClientEndFrame copies the followed player's state.
		// A free spectator has no faction and hears no team announcement.
		const int slot = local->spectator;
		view		   = slot >= 0 && slot < gameLocal.numClients ? gameLocal.GetClientByNum( slot ) : NULL;
		if ( !view || view->spectating || view->GetInstance( ) != local->GetInstance( ) ) {
			return "";
		}
	}
	if ( view->wantSpectate || ( view->team != TEAM_MARINE && view->team != TEAM_STROGG ) ) {
		return "";
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( !map ) {
		return "";
	}
	const objectiveAudienceMP_t audience =
		ObjectiveAudienceMP( team == TEAM_MARINE ? 1 : 2, view->team == TEAM_MARINE ? 1 : 2, objective );
	const char *message =
		objective ? map->GetString( va( "siege%d_obj%d_message%d", audience.group, objective, audience.viewer ) )
				  : map->GetString( va( "siege%d_%s", audience.group, audience.won ? "wonround" : "lostround" ) );
	const char *sound =
		objective
			? map->GetString( va( "siege%d_obj%d_sound%d", audience.group, objective, audience.viewer ) )
			: map->GetString( va( "siege%d_roundover_sound_%s", audience.group, audience.won ? "wewon" : "welost" ) );
	if ( saga ) {
		// Saga prints literal text first. An absent key does not borrow
		// Siege's generic center notice, even when a sound was supplied.
		if ( *message ) {
			gameLocal.Printf( "%s\n", message );
		}
		if ( *sound ) {
			const idSoundShader *shader = declManager->FindSound( sound, false );
			if ( shader ) {
				local->StartSoundShader( shader, SND_CHANNEL_MP_ANNOUNCER, SSF_NO_CAPTION | SSF_MP_ANNOUNCER, false,
										 NULL );
			}
		}
		return "";
	}
	if ( *sound ) {
		soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound );
	}
	if ( *message ) {
		const idStr text = !idStr::Icmpn( message, "#str_", 5 ) ? common->GetLocalizedString( message ) : message;
		// CG_SiegeRoundOver opens siege_popmenu. Mid-round objectives never capture input.
		if ( !objective && !text.IsEmpty( ) && OpenSiegeRoundJK3MP( text ) ) {
			return "";
		}
		return text;
	}
	// Existing compiled maps may have only the objective number.
	if ( objective ) {
		return va( "%s  %s  %d", MPFormatCenterPrintParm( idMultiplayerGame::CPARM_TEAM, team ),
				   common->GetLocalizedString( "#str_233564" ), objective );
	}
	return MPFormatLocalizedTemplate( common->GetLocalizedString( "#str_41333" ),
									  MPFormatCenterPrintParm( idMultiplayerGame::CPARM_TEAM, team ), NULL );
}
}
