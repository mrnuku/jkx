// Copyright (C) 2026 JKX
// Offline inventory only. Keep the unexpanded ownerdraw names and script
// entry points for review, including definitions outside the startup lists.
static bool InventoryMenu( const char *path, const char *text, int length, idFile_Memory &report ) {
	idLexer lex( text, length, path, hudLexerFlags | LEXFL_ALLOWNUMBERNAMES );
	// Unquoted @ localization references are legal in both titles. Keep
	// braces separate even when adjacent to other tokens in event scripts.
	static const punctuation_t punctuation[] = { { "{", P_BRACEOPEN },
												 { "}", P_BRACECLOSE },
												 { "@", 55 },
												 { "-", P_SUB },
												 { ";", P_SEMICOLON },
												 { ",", P_COMMA },
												 { "(", P_PARENTHESESOPEN },
												 { ")", P_PARENTHESESCLOSE },
												 { "[", P_SQBRACKETOPEN },
												 { "]", P_SQBRACKETCLOSE },
												 { "#", P_PRECOMP },
												 { "$", P_DOLLAR },
												 { "=", P_ASSIGN },
												 { "!", P_LOGIC_NOT },
												 { "+", P_ADD },
												 { "*", P_MUL },
												 { "?", P_QUESTIONMARK },
												 { "<", P_LOGIC_LESS },
												 { ">", P_LOGIC_GREATER },
												 { "|", P_BIN_OR },
												 { "&", P_BIN_AND },
												 { "%", P_MOD },
												 { "^", P_BIN_XOR },
												 { "~", P_BIN_NOT },
												 { nullptr, 0 } };
	lex.SetPunctuations( punctuation );
	idToken token;
	int		depth = 0;
	int		menu  = -1;
	int		item  = -1;
	while ( lex.ReadToken( &token ) ) {
		if ( token.type == TT_PUNCTUATION && token == "{" ) {
			++depth;
			continue;
		}
		if ( token.type == TT_PUNCTUATION && token == "}" ) {
			if ( depth == item ) {
				item = -1;
			}
			if ( depth == menu ) {
				menu = -1;
			}
			if ( --depth < 0 ) {
				return false;
			}
			continue;
		}
		if ( token.type != TT_NAME ) {
			continue;
		}
		token.ToLower( );
		if ( token == "menudef" && menu < 0 ) {
			menu = depth + 1;
		} else if ( token == "itemdef" && depth == menu ) {
			item = depth + 1;
		} else if ( depth != item && depth != menu ) {
			continue;
		}
		const char *const fields[] = { "menudef",	  "itemdef",	"text",			 "desctext",   "name",
									   "group",		  "type",		"rect",			 "background", "asset_shader",
									   "asset_model", "ownerdraw",	"ownerdrawflag", "cvar",	   "cvartest",
									   "visible",	  "showcvar",	"hidecvar",		 "enablecvar", "disablecvar",
									   "onopen",	  "onclose",	"onesc",		 "action",	   "onfocus",
									   "leavefocus",  "mouseenter", "mouseexit",	 "doubleclick" };
		for ( const char *field : fields ) {
			if ( token != field ) {
				continue;
			}
			report.Printf( "%s\t%d\t%s\t", path, token.line, field );
			const int values = token == "rect" ? 4 : token == "menudef" || token == "itemdef" ? 0 : 1;
			for ( int i = 0; i < values; ++i ) {
				idToken part;
				if ( !lex.ReadToken( &part ) ) {
					return false;
				}
				if ( part.type == TT_PUNCTUATION && part == "}" ) {
					lex.UnreadToken( &part );
					break;
				}
				if ( part.type == TT_PUNCTUATION && part == "{" ) {
					++depth;
					// Collect conditions and event bodies without executing them.
					const int outer = depth - 1;
					while ( depth > outer && lex.ReadToken( &part ) ) {
						if ( part.type == TT_PUNCTUATION && part == "{" ) {
							++depth;
						} else if ( part.type == TT_PUNCTUATION && part == "}" ) {
							--depth;
						}
						if ( depth > outer ) {
							part.Replace( "\t", " " );
							part.Replace( "\n", " " );
							part.Replace( "\r", " " );
							report.Printf( "%s ", part.c_str( ) );
						}
					}
					break;
				}
				if ( i ) {
					report.Printf( " " );
				}
				if ( part.type == TT_PUNCTUATION && ( part == "@" || ( part == "-" && token == "rect" ) ) ) {
					report.Printf( "%s", part.c_str( ) );
					if ( !lex.ReadToken( &part ) ) {
						return false;
					}
				}
				part.Replace( "\t", " " );
				part.Replace( "\n", " " );
				part.Replace( "\r", " " );
				report.Printf( "%s", part.c_str( ) );
			}
			report.Printf( "\n" );
			break;
		}
	}
	return !lex.HadError( ) && !depth;
}

static bool AuditRetailMenus( const char *base ) {
	assetSet_t				 assets;
	idList<assetReference_t> files;
	if ( !OpenSources( base, assets ) || !assets.List( "ui", ".menu", files, bspSettings_t( ), true ) ||
		 !files.Num( ) ) {
		return false;
	}
	idFile_Memory report;
	int			  remaining = 32 * 1024 * 1024;
	for ( int i = 0; i < files.Num( ); ++i ) {
		idList<byte> bytes;
		if ( !assets.Read( files[ i ], bytes, Min( remaining, 2 * 1024 * 1024 ) ) || !bytes.Num( ) ) {
			return false;
		}
		remaining -= bytes.Num( );
		bytes.Append( 0 );
		const char *path = files[ i ].name;
		if ( !InventoryMenu( path, reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, report ) ) {
			common->Warning( "jkxQ3Convert: incomplete menu inventory %s", path );
			report.Printf( "%s\t0\tincomplete\t\n", path );
		}
	}
	const char *output = outputNamespace.academy ? "q3convert/jk3-menus.tsv" : "q3convert/jk2-menus.tsv";
	return report.Length( ) &&
		   fileSystem->WriteFile( output, report.GetDataPtr( ), report.Length( ), "fs_savepath" ) == report.Length( );
}
