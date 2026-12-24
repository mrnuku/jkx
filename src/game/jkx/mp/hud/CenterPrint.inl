#include "CenterPrint.h"
#include "../../gamesys/ViewOverlay.h"

idStr jkxClassicMatchHud::ServerText( const char *text ) {
	if ( !text || !*text || idStr::Length( text ) >= 1024 ) {
		return text ? text : "";
	}
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *table	  = gameLocal.FindEntityDefDict( academy ? "jk3/hud/server" : "jk2/hud/server", false );
	if ( !table ) {
		return text;
	}
	if ( academy && text[ 0 ] == '@' && text[ 1 ] != '@' ) {
		// Academy cps and CG_GetLocationString use a qualified reference.
		const char *key = table->GetString( text + 1 );
		return *key ? common->GetLocalizedString( key ) : text;
	}
	idStr result;
	while ( *text ) {
		if ( text[ 0 ] != '@' || text[ 1 ] != '@' || text[ 2 ] != '@' || !text[ 3 ] ) {
			result.Append( *text++ );
			continue;
		}
		const char *start = text;
		while ( *text == '@' ) {
			++text;
		}
		const char *token = text;
		while ( !jkx::ServerTokenStopMP( *text ) ) {
			++text;
		}
		const idStr name = idStr( academy ? "MP_SVGAME_" : "SVINGAME_" ) + idStr( token, 0, int( text - token ) );
		const char *key	 = table->GetString( name );
		if ( *key ) {
			result += common->GetLocalizedString( key );
		} else {
			result.Append( start, int( text - start ) );
		}
	}
	return result;
}

void jkxClassicMatchHud::CenterPrint( idPlayer &viewer, const idStr &message, int y ) {
	// Keep the receiver's message while following another player's view.
	viewer.spawnArgs.Set( "centerPrint", message );
	viewer.spawnArgs.SetInt( "centerPrintTime", gameLocal.time );
	viewer.spawnArgs.SetInt( "centerPrintY", y );
}

void jkxClassicMatchHud::DrawCenterString( const idPlayer &viewer ) {
	const int start = viewer.spawnArgs.GetInt( "centerPrintTime" );
	if ( !start || start > gameLocal.time || viewer.scoreBoardOpen ) {
		return;
	}
	const float seconds	 = cvarSystem->GetCVarFloat( "cg_centertime" );
	const int	duration = SEC2MS( idMath::ClampFloat( 0, 2147483, seconds ) );
	const float alpha	 = jkx::FadeColor( duration, gameLocal.time - start );
	if ( alpha <= 0 ) {
		return;
	}
	const char *text  = viewer.spawnArgs.GetString( "centerPrint" );
	int			lines = 1;
	for ( const char *c = text; *c; ++c ) {
		if ( *c == '\n' ) {
			++lines;
		}
	}
	int		  y		 = jkx::CenterTopMP( viewer.spawnArgs.GetInt( "centerPrintY" ), lines );
	const int height = 20;
	while ( *text ) {
		const idStr line( text, 0, jkx::CenterLineBytesMP( text ) );
		Text( line, 320, y + height * 1.5f, 640, idVec4( 1, 1, 1, alpha ), height / 15.0f );
		const char *next = strchr( text, '\n' );
		if ( !next ) {
			break;
		}
		text = next + 1;
		y += height + 6;
	}
}
