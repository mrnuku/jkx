#include "Interface.h"
#include "../CampaignCvars.h"

static idCVar cg_drawStatus( "cg_drawStatus", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							 "Draw campaign status instruments" );

bool jkx::HideCampaignStatus( ) {
	return !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && !cg_drawStatus.GetInteger( );
}

void idEntity::Event_SetInterface( float enabled ) {
	if ( !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		cg_drawStatus.SetInteger( enabled != 0.f );
	}
}

static idVec4 ScriptTextColor( const char *name ) {
	const char *const names[] = { "BLACK", "RED", "GREEN", "YELLOW", "BLUE", "MAGENTA", "CYAN" };
	for ( int i = 0; i < 7; ++i ) {
		if ( !idStr::Icmp( name, names[ i ] ) ) {
			return idVec4( i & 1 ? 1.f : 0.f, i & 2 ? 1.f : 0.f, i & 4 ? 1.f : 0.f, 1.f );
		}
	}
	return colorWhite;
}

static const char *ScriptTextLookup( const char *reference ) {
	if ( *reference == '@' ) {
		++reference;
	}
	if ( !*reference ) {
		return NULL;
	}
	const idDict *aliases = gameLocal.FindEntityDefDict( "script_text", false );
	const char	 *key	  = aliases ? aliases->GetString( reference, reference ) : reference;
	if ( *key == '#' ) {
		++key;
	}
	if ( !idStr::Icmpn( key, "str_", 4 ) ) {
		key += 4;
	}
	// The native dictionary hashes only decimal IDs. Never feed an unmapped
	// Raven package name into its numeric key parser.
	const int digits = idStr::Length( key );
	if ( !digits || digits > 9 ) {
		return NULL;
	}
	for ( int i = 0; i < digits; ++i ) {
		if ( key[ i ] < '0' || key[ i ] > '9' ) {
			return NULL;
		}
	}
	return common->GetLanguageDict( )->FindString( va( "#str_%s", key ) );
}

static float ScrollWidth( const idStr &line ) {
	idList<uiHudPrimitive_t> glyphs;
	uiManager->BuildHudText( line, .18f, 2048, 15, glyphs );
	float left	= 2048;
	float right = 0;
	for ( int i = 0; i < glyphs.Num( ); ++i ) {
		for ( const idVec2 &p : glyphs[ i ].points ) {
			left  = Min( left, p.x );
			right = Max( right, p.x );
		}
	}
	return right - left;
}

static void StartScrollTextSP( idDict &state, const char *text ) {
	// CG_ScrollText wraps once, when the server command arrives. Keep the
	// original 128-line limit and never divide a UTF-8 character at the edge.
	const int	oldCount = state.GetInt( "script_scroll_lines" );
	const float aspect =
		640.f * Max( 1, renderSystem->GetScreenHeight( ) ) / ( 480.f * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float scale = 1.3f * idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	int			count = 0;
	while ( *text && count < 128 ) {
		while ( *text == ' ' ) {
			++text;
		}
		idStr		line;
		const char *space = NULL;
		const char *begin = text;
		while ( *text && *text != '\n' ) {
			const char *next = text + 1;
			while ( ( *next & 0xc0 ) == 0x80 ) {
				++next;
			}
			if ( *text == ' ' ) {
				space = text;
			}
			line.Append( text, int( next - text ) );
			if ( text != begin && ( line.Length( ) >= 128 || ( ( *next == ' ' || !*next || *next == '\n' ) &&
															   ScrollWidth( line ) * scale * aspect >= 624.f ) ) ) {
				text = space ? space : text;
				line.CapLength( int( text - begin ) );
				break;
			}
			text = next;
		}
		if ( *text == '\n' ) {
			++text;
		}
		state.Set( va( "script_scroll_%d", count ), line );
		++count;
	}
	for ( int i = count; i < oldCount; ++i ) {
		state.Delete( va( "script_scroll_%d", i ) );
	}
	state.SetInt( "script_scroll_lines", count );
	state.SetInt( "script_scroll_time", gameLocal.time );
}

void idEntity::Event_SetDisplayText( const char *field, const char *value ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	idDict &state = gameLocal.world->spawnArgs;
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK2 && !idStr::Icmp( field, "SET_MISSION_STATUS_SCREEN" ) ) {
		jkx::SetMissionStatusJK2( true );
	} else if ( !idStr::Icmp( field, "SET_CAPTIONTEXTCOLOR" ) ) {
		state.SetVec4( "script_caption_color", ScriptTextColor( value ) );
	} else if ( !idStr::Icmp( field, "SET_CENTERTEXTCOLOR" ) ) {
		state.SetVec4( "script_center_color", ScriptTextColor( value ) );
	} else if ( !idStr::Icmp( field, "SET_SCROLLTEXTCOLOR" ) ) {
		state.SetVec4( "script_scroll_color", ScriptTextColor( value ) );
	} else if ( !idStr::Icmp( field, "SET_LCARSTEXT" ) ) {
		// In both games the lt server command only reports the request.
		gameLocal.Printf( "CG_LCARSText: %s\n", value );
	} else if ( !idStr::Icmp( field, "SET_SCROLLTEXT" ) ) {
		const char *text = ScriptTextLookup( value );
		if ( text ) {
			StartScrollTextSP( state, text );
		} else {
			gameLocal.Warning( "CG_ScrollText: missing reference '%s'", value );
		}
	} else if ( !idStr::Icmp( field, "ID_PRINT" ) ||
				( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( field, "SET_CENTERTEXT" ) ) ) {
		// ICARUS prints without either prefix are developer notes. The cp
		// receiver displays unresolved references verbatim, unlike st.
		if ( *value == '!' ) {
			++value;
		} else if ( *value != '@' && idStr::Cmpn( value, "#str_", 5 ) ) {
			return;
		}
		const char *text = *value == '@' || !idStr::Cmpn( value, "#str_", 5 ) ? ScriptTextLookup( value ) : NULL;
		state.Set( "script_center", text ? text : value );
		state.SetInt( "script_center_time", gameLocal.time );
	}
}
