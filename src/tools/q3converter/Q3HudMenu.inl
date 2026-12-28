// Copyright (C) 2026 JKX
static bool ReadHudSource( assetSet_t &assets, const char *path, idList<byte> &bytes ) {
	assetReference_t ref;
	if ( !assets.Find( path, ref ) || !assets.Read( ref, bytes, 1024u * 1024u ) || !bytes.Num( ) ) {
		return false;
	}
	bytes.Append( 0 );
	return true;
}

// The SP datapad is loaded separately from CG_LoadMenus. Only publish
// geometry and typed controls, never executable menu commands.
static bool ReadDatapadMenus( assetSet_t &assets, bool academy, idDict &layout ) {
	const char *const pages[] = { "mission", "weapons", academy ? "moves" : "inventory", "forcepowers" };
	for ( int page = 0; page < 4; ++page ) {
		const idStr	 path = va( "ui/datapad%s.menu", pages[ page ] );
		idList<byte> bytes;
		if ( !ReadHudSource( assets, path, bytes ) ) {
			common->Warning( "Cannot read datapad menu %s", path.c_str( ) );
			return false;
		}
		// Unquoted @MENUS_ labels use Raven's string-table prefix.
		// Treat them as identifiers for the geometry pass. The original
		// text is resolved by the separate localization importer.
		for ( int i = 0; i < bytes.Num( ); ++i ) {
			if ( bytes[ i ] == '@' ) {
				bytes[ i ] = '_';
			}
		}
		idLexer		lex( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path, hudLexerFlags );
		hudWindow_t menu;
		idList<hudWindow_t> items;
		if ( !lex.SkipUntilString( "menuDef" ) || !ReadHudWindow( lex, menu, &items ) || lex.HadError( ) ) {
			common->Warning( "Cannot parse datapad menu %s:%d after %d items", path.c_str( ), lex.GetLineNum( ), items.Num( ) );
			return false;
		}
		int count = 0;
		for ( int i = 0; i < items.Num( ); ++i ) {
			const hudWindow_t &item = items[ i ];
			if ( !item.visible || !item.sized ) {
				continue;
			}
			const float	 border = item.border ? item.borderSize : 0;
			const idVec4 rect	= MenuScreenRect( menu.rect, item.rect, menu.border ? menu.borderSize : 0, border );
			if ( academy && page == 2 &&
				 ( item.name == "move_titles_box" || item.name == "move_titles_outline" ||
				   item.name == "moveslist_title_box" || item.name == "character_box" || item.name == "character" ) ) {
				layout.SetVec4( va( "pad_moves_%s", item.name.c_str( ) ), rect );
				layout.SetFloat( va( "pad_moves_%s_border", item.name.c_str( ) ), border );
			}
			// Outcast leaves the current tab at zero size. Academy marks
			// it as decoration. A heading can repeat the button's name.
			if ( !item.action || item.decoration || rect.z <= 0 || rect.w <= 0 ) {
				continue;
			}
			const char *const names[] = { "mission",
										  "weapons",
										  academy ? "moves" : "inventory",
										  "force",
										  "exit",
										  page == 1	  ? "prevweapon"
										  : page == 2 ? "previnv"
													  : "prevpower",
										  page == 1	  ? "nextweapon"
										  : page == 2 ? "nextinv"
													  : "nextpower",
										  "move_titles",
										  "moveslist" };
			for ( int control = 0; control < 9; ++control ) {
				if ( item.name != names[ control ] ) {
					continue;
				}
				layout.SetInt( va( "pad%d_item%d", page, count++ ), control );
				layout.SetVec4( va( "pad%d_rect%d", page, control ), rect );
				if ( item.colored && ( control <= 4 || item.name == "move_titles" || item.name == "moveslist" ) ) {
					layout.Set( va( "pad%d_color%d", page, control ), item.color.ToString( 6 ) );
				}
				if ( item.glowRect.z > 0 ) {
					layout.SetVec4( va( "pad%d_glow%d", page, control ), item.glowRect );
				}
				if ( item.name == "moveslist" ) {
					if ( item.elementHeight <= 0 ) {
						return false;
					}
					layout.SetInt( "pad_moves_height", item.elementHeight );
					layout.SetFloat( "pad_moves_border", border );
				}
				break;
			}
		}
		layout.SetInt( va( "pad%d_count", page ), count );
	}
	return true;
}

static bool ExportHudMenu( assetSet_t &assets, bool academy, const char *list, const idStrList &media ) {
	const char	*standard = academy ? "ui/jahud.txt" : "ui/jk2hud.txt";
	idList<byte> bytes;
	// CG_LoadMenus retries the shipped list if the requested file is absent.
	if ( ( !list || !*list || !ReadHudSource( assets, list, bytes ) ) && !ReadHudSource( assets, standard, bytes ) ) {
		return false;
	}
	idStrList menus;
	if ( !HudMenuFiles( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, menus ) ) {
		return false;
	}
	idDict layout;
	for ( int i = 0; i < menus.Num( ); ++i ) {
		if ( ( !ReadHudSource( assets, menus[ i ], bytes ) && !ReadHudSource( assets, "ui/testhud.menu", bytes ) ) ||
			 !ReadHudMenus( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, academy, layout ) ) {
			return false;
		}
	}
	if ( !layout.FindKey( "lefthud" ) || !layout.FindKey( "righthud" ) ||
		 !ReadDatapadMenus( assets, academy, layout ) ) {
		return false;
	}
	idStr definition = academy ? "entityDef academy_classic\n{\n" : "entityDef outcast_classic\n{\n";
	int	  meters	 = 0;
	for ( int i = 0; i < layout.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = layout.GetKeyVal( i );
		if ( HudMeterItem( entry->GetKey( ) ) ) {
			++meters;
		}
		definition += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
	}
	if ( !academy ) {
		definition += "}\n";
		return PublishGeneratedFile( "def/jk2_hud_menu.def", definition.c_str( ), definition.Length( ) );
	}
	if ( meters != 23 ) {
		return false;
	}
	const char *const languages[] = { "english", "french", "german", "spanish" };
	for ( const char *language : languages ) {
		idStr labels = "{\n";
		if ( !ReadClassicLabels( assets, language, definition, labels ) ) {
			return false;
		}
		labels += "}\n";
		if ( !PublishGeneratedFile( va( "strings/%s_jk3_classic.lang", language ), labels.c_str( ),
									labels.Length( ) ) ) {
			return false;
		}
	}
	definition += "}\nentityDef academy_hud_media\n{\n";
	for ( int i = 0; i < media.Num( ); ++i ) {
		definition += va( "\"mtr_hud%d\" \"%s\"\n", i, media[ i ].c_str( ) );
	}
	idStr sounds;

	struct hudCue_t {
		const char *shader;
		const char *member;
	};

	const hudCue_t cues[] = { { "hud_select", "sound/interface/sub_select.mp3" },
							  { "hud_change", "sound/weapons/change.wav" },
							  { "noforce", "sound/weapons/force/noforce.mp3" } };
	for ( const hudCue_t &cue : cues ) {
		assetReference_t ref;
		idStr			 file;
		idStrList		 owned;
		if ( !assets.Find( cue.member, ref ) ||
			 !BindRetailSound( assets, ref, file, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
			return false;
		}
		definition += va( "\"snd_%s\" \"jk3/%s\"\n", cue.shader, cue.shader );
		sounds += va( "jk3/%s\n{\nglobal\n%s\n}\n", cue.shader, file.c_str( ) );
	}
	definition += "}\n";
	return PublishGeneratedFile( "sound/jk3_classic.sndshd", sounds.c_str( ), sounds.Length( ) ) &&
		   PublishGeneratedFile( "def/jk3_classic.def", definition.c_str( ), definition.Length( ) );
}
