// Copyright (C) 2026 JKX
#include "CenterPrint.h"
#include "../../gamesys/ViewOverlay.h"

// CG_GetStripEdString and CG_GetStringEdString join the two parts
// before lookup. Academy location messages already carry a full name.
// Native language entries are stable, including during nested lookups.
const char *jkxClassicMatchHud::LocalizedTokenMP( const char *section, const char *name ) {
	if ( !name || !*name ) {
		return NULL;
	}
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *table	  = gameLocal.FindEntityDefDict( academy ? "jk3/hud/server" : "jk2/hud/server", false );
	if ( !table ) {
		return NULL;
	}
	const idStr token = section && *section ? idStr( section ) + "_" + name : idStr( name );
	const char *key	  = table->GetString( token );
	return *key ? common->GetLanguageDict( )->FindString( key ) : NULL;
}

idStr jkxClassicMatchHud::ServerText( const char *text ) {
	if ( !text || !*text || idStr::Length( text ) >= 1024 ) {
		return text ? text : "";
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	// CG_CheckSVStringEdRef expands embedded @@@ tokens only. A single
	// prefix in an ICARUS cp remains literal, even for a known package.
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
		const idStr name( token, 0, int( text - token ) );
		const char *translated = LocalizedTokenMP( jkx::TokenSectionMP( academy, true ), name );
		if ( translated ) {
			result += translated;
		} else {
			result.Append( start, int( text - start ) );
		}
	}
	result.CapLength( jkx::CenterTextBytes( result ) );
	return result;
}

void jkxClassicMatchHud::CenterPrint( idPlayer &viewer, const idStr &message, int y ) {
	// Keep the receiver's message while following another player's view.
	viewer.spawnArgs.Set( "centerPrint", idStr( message, 0, jkx::CenterTextBytes( message ) ) );
	viewer.spawnArgs.SetInt( "centerPrintTime", gameLocal.time );
	viewer.spawnArgs.SetInt( "centerPrintY", y );
}

// Submit a few rows together without imposing a second chat history or
// truncating a message that wraps beyond the document's last row.
struct arenaMessageRowsMP_t {
	idUserInterface *gui;
	int				 count = 0;

	explicit arenaMessageRowsMP_t( jkx::statusPage_t page ) : gui( jkx::StatusDocument( page ) ) {
	}

	void Present( ) {
		if ( !count ) {
			return;
		}
		gui->SetStateInt( "rowCount", count );
		gui->StateChanged( gameLocal.realClientTime );
		gui->Redraw( gameLocal.realClientTime );
		renderSystem->SetUseUIViewportFor2D( false );
		count = 0;
	}

	void Add( const idStr &text, float top, float size, float width, float x = 0, bool smallFont = false,
			  bool right = false, float alpha = 1.f ) {
		if ( !gui || text.IsEmpty( ) || top > 480 || top + size < 0 ) {
			return;
		}
		const idStr	 key	 = va( "row%d", count++ );
		const idVec2 metrics = jkxClassicMatchHud::FontMetrics( text, smallFont );
		if ( metrics.x > 0 ) {
			size = Min( size, width * metrics.y / metrics.x );
		}
		PublishNameRunsMP( *gui, key, text, idVec4( 1, 1, 1, alpha ) );
		gui->SetStateFloat( key + "top", top );
		gui->SetStateFloat( key + "size", size );
		gui->SetStateFloat( key + "left", right ? x - width : x );
		gui->SetStateFloat( key + "width", width );
		gui->SetStateBool( key + "right", right );
		if ( count == 4 ) {
			Present( );
		}
	}
};

void jkxClassicMatchHud::DrawCenterString( const idPlayer &viewer ) {
	const int start = viewer.spawnArgs.GetInt( "centerPrintTime" );
	if ( viewer.scoreBoardOpen ) {
		return;
	}
	const float seconds	 = cvarSystem->GetCVarFloat( "cg_centertime" );
	const int	duration = SEC2MS( idMath::ClampFloat( 0, 2147483, seconds ) );
	const float alpha	 = jkx::FadeColorMP( start, duration, gameLocal.time );
	if ( alpha <= 0 ) {
		return;
	}
	const char *text  = viewer.spawnArgs.GetString( "centerPrint" );
	const bool	academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const int	lines	= jkx::CenterLineCountMP( text, academy );
	float		y		= jkx::CenterTopMP( viewer.spawnArgs.GetInt( "centerPrintY" ), lines );
	const float height	= FontMetrics( "" ).y;
	arenaMessageRowsMP_t rows( jkx::STATUS_CENTER );
	while ( *text ) {
		const jkx::centerLineMP_t span = jkx::CenterLineMP( text, academy );
		const idStr				  line( text, 0, span.length );
		rows.Add( line, y + height, height, 640, 0, false, false, alpha );
		text += span.advance;
		y += height + 6;
	}
	rows.Present( );
}
