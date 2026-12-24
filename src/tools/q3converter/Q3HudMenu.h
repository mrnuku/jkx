#pragma once

namespace q3converter {

// CG_LoadMenus reads a list of menu paths, not a menuDef itself.
constexpr int hudLexerFlags =
	LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWPATHNAMES;

inline bool HudMenuFiles( const char *text, int length, idStrList &files ) {
	idLexer lex( text, length, "HUD list", hudLexerFlags );
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "{" || token == "}" ) {
			continue;
		}
		if ( token.Icmp( "loadmenu" ) || !lex.ExpectTokenString( "{" ) ) {
			return false;
		}
		while ( !lex.CheckTokenString( "}" ) ) {
			if ( !lex.ReadToken( &token ) || token.IsEmpty( ) || files.Num( ) >= 64 || token.Find( ".." ) >= 0 ||
				 token.Find( ':' ) >= 0 || token[ 0 ] == '/' || token.Find( '\\' ) >= 0 ) {
				return false;
			}
			files.Append( token );
		}
	}
	return files.Num( ) != 0 && !lex.HadError( );
}

struct hudWindow_t {
	idStr  name;
	idVec4 rect	   = vec4_zero;
	idVec4 color   = vec4_zero;
	bool   sized   = false;
	bool   colored = false;
};

inline bool ReadHudWindow( idLexer &lex, hudWindow_t &window, idList<hudWindow_t> *items ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			return true;
		}
		if ( token == "{" ) {
			if ( !lex.SkipBracedSection( false ) ) {
				return false;
			}
		} else if ( !token.Icmp( "itemDef" ) && items ) {
			hudWindow_t item;
			if ( items->Num( ) >= 512 || !ReadHudWindow( lex, item, NULL ) ) {
				return false;
			}
			items->Append( item );
		} else if ( !token.Icmp( "name" ) ) {
			if ( !lex.ReadToken( &token ) ) {
				return false;
			}
			window.name = token;
			window.name.ToLower( );
		} else if ( !token.Icmp( "rect" ) || !token.Icmp( "forecolor" ) ) {
			const bool rect	  = !token.Icmp( "rect" );
			idVec4	  &values = rect ? window.rect : window.color;
			for ( int i = 0; i < 4; ++i ) {
				const bool negative = lex.CheckTokenString( "-" );
				if ( !lex.ReadToken( &token ) || token.type != TT_NUMBER ) {
					return false;
				}
				values[ i ] = ( negative ? -1 : 1 ) * token.GetFloatValue( );
			}
			( rect ? window.sized : window.colored ) = true;
		}
	}
	return false;
}

inline bool HudMeterItem( const idStr &name ) {
	static const char *const groups[] = { "health", "armor", "ammo", "force" };
	for ( const char *group : groups ) {
		const int len = idStr::Length( group );
		if ( !name.Icmpn( group, len ) ) {
			const char *suffix = name.c_str( ) + len;
			return !idStr::Cmp( suffix, "amount" ) ||
				   ( !idStr::Cmpn( suffix, "_tic", 4 ) && suffix[ 4 ] >= '1' && suffix[ 4 ] <= '4' && !suffix[ 5 ] );
		}
	}
	return name == "saberstyle_fast" || name == "saberstyle_medium" || name == "saberstyle_strong";
}

inline bool ReadHudMenus( const char *text, int length, bool academy, idDict &layout ) {
	idLexer lex( text, length, "HUD menu", hudLexerFlags );
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( !token.Icmp( "assetGlobalDef" ) ) {
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
			continue;
		}
		if ( token.Icmp( "menuDef" ) ) {
			continue;
		}
		hudWindow_t			menu;
		idList<hudWindow_t> items;
		if ( !ReadHudWindow( lex, menu, &items ) ) {
			return false;
		}
		if ( menu.name != "lefthud" && menu.name != "righthud" ) {
			continue;
		}
		if ( !menu.sized || layout.FindKey( menu.name ) ) {
			return false;
		}
		if ( !academy ) {
			// Outcast looks up the window origin and uses C tables for the tics.
			layout.SetVec4( menu.name, menu.rect );
			continue;
		}
		for ( int i = 0; i < items.Num( ); ++i ) {
			const hudWindow_t &item = items[ i ];
			const idStr		  &key	= item.name == "frame" ? menu.name : item.name;
			if ( key != menu.name && key != "score_line" && key != "ammoinfinite" && !HudMeterItem( key ) ) {
				continue;
			}
			if ( !item.sized || layout.FindKey( key ) ) {
				return false;
			}
			// Menu rectangles can have a negative extent. Adding the menu
			// origin does not flip the right panel's coordinate system.
			const idVec4 rect( menu.rect.x + item.rect.x, menu.rect.y + item.rect.y, item.rect.z, item.rect.w );
			if ( key == "score_line" ) {
				layout.SetFloat( "score_x", rect.x );
				layout.SetFloat( "score_y", rect.y );
			} else {
				layout.SetVec4( key, rect );
				if ( item.colored && ( key.Find( "amount" ) >= 0 || key == "ammoinfinite" ) ) {
					layout.Set( va( "color_%s", key.c_str( ) ), item.color.ToString( 6 ) );
				}
			}
		}
	}
	return !lex.HadError( );
}
} // namespace q3converter
