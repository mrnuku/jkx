#include "Objective.h"

namespace jkx {
static idStr ObjectiveMessageMP( int team, int notice ) {
	const idPlayer *local	  = gameLocal.GetLocalPlayer( );
	const int		objective = NoticeObjectiveMP( notice );
	if ( !local || local->wantSpectate || ( local->team != TEAM_MARINE && local->team != TEAM_STROGG ) ||
		 ( team != TEAM_MARINE && team != TEAM_STROGG ) || notice < 0 || objective > 16 ||
		 NoticeActivatorMP( notice ) >= MAX_CLIENTS ) {
		return "";
	}
	const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
	if ( !map ) {
		return "";
	}
	// CG_SagaObjectiveCompleted and CG_SiegeObjectiveCompleted index the
	// winning side first. Round results instead belong to the viewer's side.
	const int	side	= team == TEAM_MARINE ? 1 : 2;
	const int	viewer	= local->team == TEAM_MARINE ? 1 : 2;
	const bool	won		= team == local->team;
	const char *message = objective ? map->GetString( va( "siege%d_obj%d_message%d", side, objective, viewer ) )
									: map->GetString( va( "siege%d_%s", viewer, won ? "wonround" : "lostround" ) );
	const char *sound	= objective
							  ? map->GetString( va( "siege%d_obj%d_sound%d", side, objective, viewer ) )
							  : map->GetString( va( "siege%d_roundover_sound_%s", viewer, won ? "wewon" : "welost" ) );
	if ( *sound ) {
		soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound );
	}
	if ( *message ) {
		const char *text = !idStr::Icmpn( message, "#str_", 5 ) ? common->GetLocalizedString( message ) : message;
		if ( gameLocal.GameVariant( ) == gameVariant_t::JK2MP ) {
			gameLocal.Printf( "%s\n", text );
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
