// Copyright (C) 2026 JKX
#pragma once
#include "Q3MenuLayout.h"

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
	idStr  group;
	idVec4 glowRect		 = vec4_zero;
	int	   elementHeight = 0;
	int	   border		 = 0;
	float  borderSize	 = 1.0f;
	bool   visible		 = false;
	bool   decoration	 = false;
	bool   action		 = false;
	bool   fullScreen	 = false;
	idStr  name;
	idStr  background;
	idVec4 rect	   = vec4_zero;
	idVec4 color   = vec4_zero;
	bool   sized   = false;
	bool   colored = false;
};

inline bool HudVector( idLexer &lex, idVec4 &values ) {
	for ( int i = 0; i < 4; ++i ) {
		const bool negative = lex.CheckTokenString( "-" );
		idToken	   number;
		if ( !lex.ReadToken( &number ) || number.type != TT_NUMBER ) {
			return false;
		}
		values[ i ] = ( negative ? -1 : 1 ) * number.GetFloatValue( );
	}
	return true;
}

// Keep the authored hover bounds. Other script tokens never become native commands.
inline bool HudMouseEnter( idLexer &lex, hudWindow_t &window ) {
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
		} else if ( !token.Icmp( "setitemrect" ) ) {
			if ( !lex.ReadToken( &token ) || token == "}" ) {
				return false;
			}
			if ( !token.Icmp( "button_glow" ) && !HudVector( lex, window.glowRect ) ) {
				return false;
			}
		}
	}
	return false;
}

inline bool ReadHudWindow( idLexer &lex, hudWindow_t &window, idList<hudWindow_t> *items ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( items && window.fullScreen ) {
				window.rect	 = idVec4( 0, 0, 640, 480 );
				window.sized = true;
			}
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
		} else if ( !token.Icmp( "decoration" ) ) {
			window.decoration = true;
		} else if ( !token.Icmp( "action" ) ) {
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
			window.action = true;
		} else if ( !token.Icmp( "mouseEnter" ) ) {
			if ( !HudMouseEnter( lex, window ) ) {
				return false;
			}
		} else if ( !token.Icmp( "group" ) ) {
			if ( !lex.ReadToken( &token ) || token == "}" ) {
				return false;
			}
			window.group = token;
			window.group.ToLower( );
		} else if ( !token.Icmp( "border" ) || !token.Icmp( "borderSize" ) || !token.Icmp( "visible" ) ||
					!token.Icmp( "fullScreen" ) || !token.Icmp( "elementHeight" ) ) {
			idToken number;
			if ( !lex.ReadToken( &number ) || number.type != TT_NUMBER ) {
				return false;
			}
			if ( !token.Icmp( "border" ) ) {
				window.border = number.GetIntValue( );
			} else if ( !token.Icmp( "borderSize" ) ) {
				window.borderSize = number.GetFloatValue( );
			} else if ( !token.Icmp( "visible" ) ) {
				window.visible = number.GetIntValue( ) != 0;
			} else if ( !token.Icmp( "fullScreen" ) ) {
				window.fullScreen = number.GetIntValue( ) != 0;
			} else {
				window.elementHeight = number.GetIntValue( );
			}
		} else if ( !token.Icmp( "name" ) ) {
			if ( !lex.ReadToken( &token ) ) {
				return false;
			}
			window.name = token;
			window.name.ToLower( );
		} else if ( !token.Icmp( "background" ) ) {
			if ( !lex.ReadToken( &token ) ) {
				return false;
			}
			window.background = token;
			window.background.ToLower( );
		} else if ( !token.Icmp( "rect" ) || !token.Icmp( "forecolor" ) ) {
			const bool rect	  = !token.Icmp( "rect" );
			idVec4	  &values = rect ? window.rect : window.color;
			if ( !HudVector( lex, values ) ) {
				return false;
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

inline bool ReadHudAssets( idLexer &lex ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			return true;
		}
		// Academy's shipped HUD declares bigFont and small2Font. SP
		// consumes both operands without registering either. In MP the
		// proportional HUD maps FONT_LARGE to medium, never to bigFont.
		if ( !token.Icmp( "bigfont" ) || !token.Icmp( "small2font" ) || !token.Icmp( "smallfont" ) ||
			 !token.Icmp( "font" ) ) {
			if ( !lex.ReadToken( &token ) || token.IsEmpty( ) || !lex.ReadToken( &token ) || token.type != TT_NUMBER ) {
				return false;
			}
		} else if ( token == "{" && !lex.SkipBracedSection( false ) ) {
			return false;
		}
	}
	return false;
}

inline bool ReadHudMenus( const char *text, int length, bool academy, idDict &layout ) {
	idLexer lex( text, length, "HUD menu", hudLexerFlags );
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( !token.Icmp( "assetGlobalDef" ) ) {
			if ( !ReadHudAssets( lex ) ) {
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
		const bool selector = menu.name == "inventoryselecthud" || menu.name == "weaponselecthud" ||
							  menu.name == "forceselecthud" || ( !academy && menu.name == "iconbackground" );
		const bool auxiliary = academy && ( menu.name == "swoopvehiclehud" || menu.name == "tauntaunhud" ||
											menu.name == "atsthud" || menu.name == "mp_timer" );
		if ( !selector && !auxiliary && menu.name != "lefthud" && menu.name != "righthud" ) {
			continue;
		}
		if ( !menu.sized || layout.FindKey( menu.name ) ) {
			return false;
		}
		if ( !academy || selector ) {
			// Outcast looks up the window origin and uses C tables for the tics.
			layout.SetVec4( menu.name, menu.rect );
			continue;
		}
		for ( int i = 0; i < items.Num( ); ++i ) {
			const hudWindow_t &item = items[ i ];
			const idStr key = auxiliary ? menu.name + "_" + item.name : item.name == "frame" ? menu.name : item.name;
			if ( !auxiliary && key != menu.name && key != "score_line" && key != "ammoinfinite" &&
				 !HudMeterItem( key ) ) {
				continue;
			}
			if ( !item.sized || item.name.IsEmpty( ) || layout.FindKey( key ) ||
				 ( key == "score_line" && layout.FindKey( "score_x" ) ) ) {
				return false;
			}
			// Only identifier stems are serialized into native declaration keys.
			for ( int n = 0; n < key.Length( ); ++n ) {
				const char c = key[ n ];
				if ( c != '_' && !( c >= 'a' && c <= 'z' ) && !( c >= '0' && c <= '9' ) ) {
					return false;
				}
			}
			// Menu rectangles can have a negative extent. Adding the menu
			// origin does not flip the right panel's coordinate system.
			const idVec4 rect = MenuScreenRect( menu.rect, item.rect, menu.border ? menu.borderSize : 0,
												item.border ? item.borderSize : 0 );
			if ( key == "score_line" ) {
				layout.SetFloat( "score_x", rect.x );
				layout.SetFloat( "score_y", rect.y );
			} else {
				layout.SetVec4( key, rect );
				if ( item.colored ) {
					layout.Set( va( "color_%s", key.c_str( ) ), item.color.ToString( 6 ) );
				}
			}
			if ( !item.background.IsEmpty( ) ) {
				idStr image = item.background;
				image.StripFileExtension( );
				if ( menu.name == "atsthud" &&
					 ( image == "gfx/menus/radar/circle_base" || image == "gfx/menus/radar/circle_base_frame" ||
					   image == "gfx/menus/radar/atst_dam" ) ) {
					image.StripPath( );
					image = "jk3/classic/" + image;
				} else if ( image == "gfx/mp/count" ) {
					image = "jk3/hud/count";
				} else if ( !image.Icmpn( "gfx/hud/", 8 ) && image.Length( ) > 8 && image.Find( ".." ) < 0 &&
							image.Find( '"' ) < 0 && image.Find( '\\' ) < 0 && image.Find( '\n' ) < 0 &&
							image.Find( '\r' ) < 0 ) {
					image = "jk3/classic/" + image.Mid( 8, image.Length( ) - 8 );
				} else {
					return false;
				}
				layout.Set( va( "pic_%s", key.c_str( ) ), image );
			}
		}
	}
	return !lex.HadError( );
}
} // namespace q3converter
