// Copyright (C) 2026 JKX
#include "Interface.h"
#include "../../common/hud/CenterText.h"
#include "../../mp/hud/ClassicHud.h"
#include "../CampaignCvars.h"

static idCVar cg_drawStatus( "cg_drawStatus", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							 "Draw campaign status instruments" );

bool jkx::HideCampaignStatus( ) {
	return !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET &&
		   ( !cg_drawStatus.GetInteger( ) ||
			 ( gameLocal.world && gameLocal.world->spawnArgs.GetBool( "script_hide_hud" ) ) );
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
	if ( !aliases || !aliases->FindKey( reference ) ) {
		const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
		aliases			   = gameLocal.FindEntityDefDict( academy ? "jk3_presentation" : "jk2_presentation", false );
	}
	const char *key = aliases ? aliases->GetString( reference, reference ) : reference;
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

void jkx::ExitViewPromptSP( bool vehicle ) {
	const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	CenterPrintSP( academy ? "#str_91130204" : "#str_90067054", ExitViewYSP( vehicle ) );
}

bool jkx::CenterPrintSP( const char *message, int y ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return false;
	}
	// cp has one slot, regardless of whether a trigger, a secret or ICARUS wrote it.
	const idStr source = message;
	const char *text   = source[ 0 ] == '@' || !source.Icmpn( "#str_", 5 ) ? ScriptTextLookup( source ) : NULL;
	if ( !text && source[ 0 ] == '@' ) {
		gameLocal.Warning( "CG_CenterPrint: missing reference '%s'", source.c_str( ) );
	}
	idDict &state = gameLocal.world->spawnArgs;
	const char *display = text ? text : source.c_str( );
	state.Set( "script_center", idStr( display, 0, CenterTextBytes( display ) ) );
	state.SetInt( "script_center_y", y );
	state.SetInt( "script_center_time", gameLocal.time );
	return true;
}

static void ClearScrollTextSP( idDict &state ) {
	const int count = state.GetInt( "script_scroll_lines" );
	for ( int i = 0; i < count; ++i ) {
		state.Delete( va( "script_scroll_%d", i ) );
	}
	if ( count > 0 ) {
		state.Delete( "script_scroll_lines" );
		state.Delete( "script_scroll_time" );
	}
}

static void StartScrollTextSP( idDict &state, const char *text ) {
	// CG_ScrollText wraps once, when the server command arrives. Keep the
	// original 128-line limit and never divide a UTF-8 character at the edge.
	ClearScrollTextSP( state );
	// Captions and scrolling text replace one another without stopping the voice.
	state.Delete( "captionSpeaker" );
	state.Delete( "captionShader" );
	const char *end	  = text + idStr::Length( text );
	int			count = 0;
	while ( *text && count < 128 ) {
		while ( *text == ' ' ) {
			++text;
		}
		idStr		line;
		const char *space = NULL;
		const char *begin = text;
		while ( *text && *text != '\n' ) {
			unsigned int letter	 = 0;
			const int	 advance = Max( 1, LangDict_DecodeUtf8( text, int( end - text ), letter ) );
			const char	*next	 = text + advance;
			line.Append( text, advance );
			if ( line.Length( ) < 128 && jkx::ScrollBreakSP( letter ) ) {
				space = next;
			}
			// A string without break points must still advance one complete glyph.
			if ( text != begin && ( line.Length( ) >= 128 || jkxClassicMatchHud::FontMetrics( line ).x >= 624.f ) ) {
				text = space ? space : text;
				line.CapLength( int( text - begin ) );
				break;
			}
			text = next;
		}
		state.Set( va( "script_scroll_%d", count ), line );
		++count;
		if ( *text == '\n' ) {
			++text;
			// A terminal newline also starts a line in CG_ScrollText.
			if ( !*text && count < 128 ) {
				state.Set( va( "script_scroll_%d", count ), "" );
				++count;
			}
		}
	}
	state.SetInt( "script_scroll_lines", count );
	state.SetInt( "script_scroll_time", gameLocal.time );
}

void idEntity::Event_SetDisplayText( const char *field, const char *value ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	idDict &state = gameLocal.world->spawnArgs;
	if ( !idStr::Icmp( field, "SET_HUD" ) ) {
		// Both CG_Init paths enable cg_drawHUD on map entry. Keep this
		// script gate with the level, separate from archived preferences.
		state.SetBool( "script_hide_hud", idStr::Icmp( value, "true" ) != 0 );
	} else if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK2 && !idStr::Icmp( field, "SET_MISSION_STATUS_SCREEN" ) ) {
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
		if ( text && *text ) {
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
		jkx::CenterPrintSP( value );
	}
}
