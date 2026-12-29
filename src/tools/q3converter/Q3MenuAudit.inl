// Copyright (C) 2026 JKX
// Menu references are relative to the winning PK3, never the active map.
// Report alternatives separately without changing retail shader precedence.
struct menuDependencies_t {
	assetSet_t	   &assets;
	shaderLibrary_t shaders;
	idFile_Memory	report;

	bool Row( const assetReference_t &menu, int line, const char *field, const char *name, const char *status,
			  const assetReference_t &source ) {
		const idStrList &names = ConversionContext( ).index.Names( );
		if ( report.Length( ) >= 32 * 1024 * 1024 || strpbrk( name, "\t\r\n" ) || strpbrk( menu.name, "\t\r\n" ) ||
			 strpbrk( source.name, "\t\r\n" ) ) {
			return false;
		}
		report.Printf( "%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\n", names[ menu.archive ].c_str( ), menu.name, line, field, name,
					   status, source.archive < 0 ? "-" : names[ source.archive ].c_str( ),
					   source.archive < 0 && !source.builtin ? "-" : source.name );
		return true;
	}

	bool Record( const assetReference_t &menu, int line, const idStr &field, const idStr &name ) {
		if ( name.IsEmpty( ) ) {
			return true;
		}
		assetReference_t ref;
		if ( field == "font" || field == "smallfont" || field == "mediumfont" || field == "bigfont" ||
			 field == "small2font" ) {
			const idStr stem	= !name.Icmpn( "fonts/", 6 ) ? name : "fonts/" + name;
			const bool	metrics = assets.Find( stem + ".fontdat", ref );
			if ( !Row( menu, line, field, name, metrics ? "resolved" : "missing", ref ) ) {
				return false;
			}
			const bool atlas = assets.Image( stem, ref );
			return Row( menu, line, "atlas", name, atlas ? "resolved" : "missing", ref );
		}
		// ItemParse_asset_model expands the current character. Siege icons
		// are cvar references filled from team objectives by cg_saga.
		if ( ( field == "asset_model" && !name.Icmp( "ui_char_model" ) ) ||
			 ( field == "background" && name[ 0 ] == '*' ) ) {
			return Row( menu, line, field, name, !name.Icmp( "*white" ) ? "builtin" : "runtime", ref );
		}
		if ( field == "background" || field == "asset_shader" || field == "cursor" || field == "gradientbar" ) {
			const int first = shaders.FindModelShader( name );
			if ( first >= 0 ) {
				const libraryDefinition_t *def	= shaders.Definition( first );
				int						   next = shaders.Find( def->name, first );
				if ( !Row( menu, line, field, name, next >= 0 ? "ambiguous" : "shader",
						   shaders.File( def->file )->source ) ) {
					return false;
				}
				while ( next >= 0 ) {
					const libraryDefinition_t *other = shaders.Definition( next );
					if ( !Row( menu, line, field, name, "shadowed", shaders.File( other->file )->source ) ) {
						return false;
					}
					next = shaders.Find( def->name, next );
				}
				return true;
			}
			const bool image = assets.Image( name, ref );
			return Row( menu, line, field, name, image ? "image" : "missing", ref );
		}
		bool found = assets.Find( name, ref );
		if ( !found && field != "asset_model" ) {
			idStr stem = name;
			stem.StripFileExtension( );
			found = assets.Find( stem + ".wav", ref ) || assets.Find( stem + ".mp3", ref );
		}
		return Row( menu, line, field, name, found ? "resolved" : "missing", ref );
	}
};

// Offline inventory only. Keep the unexpanded ownerdraw names and script
// entry points for review, including definitions outside the startup lists.
static bool InventoryMenu( const assetReference_t &file, const char *text, int length, idFile_Memory &report,
						   menuDependencies_t &dependencies ) {
	const char *path = file.name;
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
	int		globals = -1;
	while ( lex.ReadToken( &token ) ) {
		if ( token.type == TT_PUNCTUATION && token == "{" ) {
			++depth;
			continue;
		}
		if ( token.type == TT_PUNCTUATION && token == "}" ) {
			if ( depth == globals ) {
				globals = -1;
			}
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
		if ( token == "assetglobaldef" ) {
			globals = depth + 1;
			continue;
		}
		if ( depth == globals &&
			 ( token == "font" || token == "smallfont" || token == "small2font" || token == "mediumfont" ||
			   token == "bigfont" || token == "cursor" || token == "gradientbar" || token == "itemfocussound" ||
			   token == "menubuzzsound" || token == "menuentersound" || token == "menuexitsound" ||
			   token == "moverollsound" || token == "movejumpsound" ) ) {
			idToken value;
			if ( !lex.ReadToken( &value ) || !dependencies.Record( file, token.line, token, value ) ) {
				return false;
			}
			continue;
		}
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
				if ( ( token == "background" || token == "asset_shader" || token == "asset_model" ) &&
					 !dependencies.Record( file, token.line, token, part ) ) {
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
							// Record direct sound operands, never evaluate a menu script.
							if ( !part.Icmpn( "sound/", 6 ) &&
								 !dependencies.Record( file, part.line, "sound", part ) ) {
								return false;
							}
							if ( !part.Icmpn( "music music/", 12 ) &&
								 !dependencies.Record( file, part.line, "music", part.Mid( 6, part.Length( ) - 6 ) ) ) {
								return false;
							}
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
	menuDependencies_t dependencies{ assets, { }, { } };
	if ( !dependencies.shaders.Open( assets ) ) {
		return false;
	}
	dependencies.report.Printf( "archive\tconsumer\tline\tfield\trequest\tstatus\tprovider\tmember\n" );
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
		if ( !InventoryMenu( files[ i ], reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, report,
							 dependencies ) ) {
			common->Warning( "jkxQ3Convert: incomplete menu inventory %s", path );
			report.Printf( "%s\t0\tincomplete\t\n", path );
		}
	}
	const char *output = outputNamespace.academy ? "q3convert/jk3-menus.tsv" : "q3convert/jk2-menus.tsv";
	const char *manifest =
		outputNamespace.academy ? "q3convert/jk3-menu-dependencies.tsv" : "q3convert/jk2-menu-dependencies.tsv";
	return report.Length( ) &&
		   fileSystem->WriteFile( manifest, dependencies.report.GetDataPtr( ), dependencies.report.Length( ),
								  "fs_savepath" ) == dependencies.report.Length( ) &&
		   fileSystem->WriteFile( output, report.GetDataPtr( ), report.Length( ), "fs_savepath" ) == report.Length( );
}
