// Copyright (C) 2026 JKX
#include "SiegeClock.h"

static bool DrawSiegeClockJK3MP( const idPlayer &viewer, float top ) {
	if ( !jkx::SiegeJK3MP( ) || !gameLocal.mpGame.GetGameState( ) ||
		 gameLocal.mpGame.GetGameState( )->GetMPGameState( ) != GAMEON ) {
		return false;
	}
	// CG_DrawSiegeDeathTimer paints the same frame and covers the round
	// clock. Resolve that precedence before updating the shared clock.
	const int	  wave = gameLocal.mpGame.SiegeReinforcementJK3MP( viewer );
	const idDict *map  = wave < 0 ? MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) ) : NULL;
	if ( wave < 0 && !map ) {
		return false;
	}
	const int first		   = map ? map->GetInt( "siege1_timed" ) : 0;
	const int second	   = map ? map->GetInt( "siege2_timed" ) : 0;
	const int overrideTime = cvarSystem->GetCVarInteger( "g_siegeTimeOverride" );
	const int limit =
		jkx::SiegeDisplayLimitJK3MP( first, second, overrideTime, gameLocal.mpGame.GetMatchLengthMsec( ) );
	const int seconds =
		jkx::SiegeClockSecondsJK3MP( gameLocal.mpGame.SiegeElapsedJK3MP( ), limit,
									 gameLocal.serverInfo.GetBool( "g_siegeTeamSwitch", "1" ), overrideTime, wave );
	if ( seconds < 0 ) {
		return false;
	}
	const idDict *layout = gameLocal.FindEntityDefDict( "academy_classic", false );
	if ( !layout ) {
		return false;
	}
	idVec4 color = layout->GetVec4( "color_mp_timer_deathtimer", "0 .6 0 1" );
	if ( wave < 0 ) {
		const int		timed		= first ? TEAM_MARINE : TEAM_STROGG;
		const idPlayer *member		= viewer.spectating ? MatchPlayerMP( viewer.spectator ) : &viewer;
		const bool		timedViewer = member && !member->spectating && member->team == timed;
		color						= timedViewer ? idVec4( .835f, .015f, .015f, 1 ) : idVec4( 0, .613f, .097f, 1 );
	}
	idUserInterface *doc = jkx::StatusDocument( jkx::STATUS_SIEGE );
	if ( !doc ) {
		return false;
	}
	const idVec4 frame		= layout->GetVec4( "mp_timer_frame" );
	const idVec4 frameColor = layout->GetVec4( "color_mp_timer_frame", "1 1 1 1" );
	const idVec4 text		= layout->GetVec4( wave < 0 ? "mp_timer_timer" : "mp_timer_deathtimer" );
	const char	*image		= layout->GetString( "pic_mp_timer_frame" );
	doc->SetStateString( "frame", *image ? va( "q4-decl/%s", image ) : "" );
	doc->SetStateString( "timer", va( "%d:%02d", seconds / 60, seconds % 60 ) );
	doc->SetStateFloat( "stack", top );
	for ( int i = 0; i < 4; ++i ) {
		doc->SetStateFloat( va( "frame.%c", "xywh"[ i ] ), frame[ i ] );
		doc->SetStateFloat( va( "frame.%c", "rgba"[ i ] ), frameColor[ i ] );
		doc->SetStateFloat( va( "timer.%c", "xywh"[ i ] ), text[ i ] );
		doc->SetStateFloat( va( "timer.%c", "rgba"[ i ] ), color[ i ] );
	}
	doc->StateChanged( gameLocal.realClientTime );
	doc->Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( false );
	return true;
}
