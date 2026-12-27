// The menu uses repeated names in mutually exclusive visibility groups.
// Preserve file order and keep the original spelling beside each unique key.
static bool PlayerSetupLabelsMP( assetSet_t &assets, const idStr &title, const idStrList &labels ) {
	const bool academy = title == "jk3";
	const int  count   = labels.Num( );
	if ( count != ( academy ? 74 : 39 ) ) {
		common->Warning( "jkxQ3Convert: unexpected %d player setup labels for %s", count, title.c_str( ) );
		return false;
	}
	const char		  *keys[ 74 ];
	jk2ObjectiveText_t entries[ 40 ];
	for ( int i = 0; i < count; ++i ) {
		const idStr &key	= labels[ i ];
		const int	 prefix = key.Find( '_' );
		if ( prefix != ( academy ? 5 : 6 ) || key.Icmpn( "MENUS", 5 ) ) {
			return false;
		}
		keys[ i ] = key.c_str( ) + prefix + 1;
	}
	if ( !academy ) {
		for ( int package = 0; package < 4; ++package ) {
			const char *parts[ 40 ];
			for ( int i = 0; i < count; ++i ) {
				parts[ i ] = labels[ i ][ 5 ] == '0' + package ? keys[ i ] : "";
			}
			if ( !ReadJK2ObjectiveText( assets, va( "strip/menus%d.sp", package ), entries, parts, count ) ) {
				return false;
			}
		}
	}
	for ( int j = 0; j < jk2ObjectiveLanguageCount; ++j ) {
		const char *language = jk2ObjectiveLanguages[ j ].language;
		if ( !idStr::Icmp( language, "italian" ) || !idStr::Icmp( language, "british" ) ) {
			continue;
		}
		idStr output = "{\n";
		if ( academy ) {
			if ( !ReadAcademyMenuLabels( assets, language, keys, count, 91208000, output ) ) {
				common->Warning( "jkxQ3Convert: could not resolve player setup language %s", language );
				return false;
			}
		} else {
			for ( int i = 0; i < count; ++i ) {
				const idStr &value =
					entries[ i ].texts[ j ].IsEmpty( ) ? entries[ i ].texts[ 0 ] : entries[ i ].texts[ j ];
				if ( value.IsEmpty( ) ) {
					return false;
				}
				idStr	   utf8;
				const bool converted = LangDict_ConvertCodePageToUtf8( value, value.Length( ), LANGCP_WESTERN, utf8 );
				AppendJK2ObjectiveString( output, 90068000 + i, converted ? utf8 : value );
			}
		}
		output += "}\n";
		if ( !WriteAsset( idStr( "strings/" ) + language + "_" + title + "mp_player.lang", output.c_str( ),
						  output.Length( ) ) ) {
			return false;
		}
	}
	return true;
}

// UI_BuildQ3Model_List pairs a model skin and a matching icon. The shared
// portrait import already publishes these materials for both scoreboards.
static bool PlayerSetupHeadsMP( assetSet_t &assets, const idStr &title, idDict &fields ) {
	idList<assetReference_t> files;
	if ( !assets.List( "models/players", ".skin", files, bspSettings_t( ), true ) ) {
		return false;
	}
	idStrList choices;
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr path = files[ i ].name;
		path.ToLower( );
		path.StripLeadingOnce( "models/players/" );
		const int slash = path.Find( '/' );
		if ( slash < 1 ) {
			continue;
		}
		const idStr model = path.Left( slash );
		idStr		skin  = path.c_str( ) + slash + 1;
		skin.StripFileExtension( );
		if ( !skin.StripLeadingOnce( "model_" ) || ( title == "jk3" && model.Find( "rebel_pilot" ) >= 0 ) ||
			 !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ) {
			continue;
		}
		assetReference_t ref;
		if ( assets.Find( "models/players/" + model + "/icon_" + skin + ".jpg", ref ) ) {
			choices.AddUnique( model + "/" + skin );
		}
	}
	choices.Sort( );
	for ( int i = 0; i < choices.Num( ); ++i ) {
		fields.Set( va( "head%d", i ), choices[ i ] );
		fields.Set( va( "head%d_icon", i ), title + "/portraits/" + choices[ i ] );
	}
	fields.SetInt( "headcount", choices.Num( ) );
	return choices.Num( ) > 0;
}

static bool PlayerSetupArtMP( assetSet_t &assets, const idStr &title, idDict &fields, idStr &materials ) {
	idDict		images;
	const idStr root	 = title + "/hud/player/";
	const bool	academy	 = title == "jk3";
	const char *panels[] = { "menu_buttonback", "menu_blendbox", "menu_blendboxr" };
	for ( int i = 0; i < 3; ++i ) {
		const idStr name	= root + panels[ i ];
		const idStr overlay = root + ( i == 2 ? "static_menur" : "static_menu" );
		if ( !ArenaImageMP( assets, images, materials, name + "_base", idStr( "gfx/menus/" ) + panels[ i ] ) ||
			 !ArenaImageMP( assets, images, materials, overlay,
							i == 2 ? "gfx/hud/static_menur" : "gfx/hud/static_menu" ) ) {
			return false;
		}
		materials += name + "\n{\nnoShadows\ntranslucent\n{\nblend add\nmap " +
					 images.GetString( name + "_base_path" ) + "\nclamp\nvertexColor\n}\n";
		for ( int layer = 0; layer < 4; ++layer ) {
			const float rate =
				( layer % 2 ? -1.0f : 1.0f ) * ( i ? ( layer < 2 ? 1.0f : 1.7f ) : ( layer < 2 ? -1.0f : -1.3f ) );
			materials += va( "{\nblend gl_dst_color, gl_one\nmap %s\nscroll time * %g, 0\n}\n",
							 images.GetString( overlay + "_path" ), rate );
		}
		materials += "}\n";
	}
	if ( academy ) {
		const char *const frames[] = { "main_centerblue",  "menu_side_text", "menu_side_text_right",
									   "charmenu",		   "jediacademy",	 "menu_boxes_left",
									   "menu_boxes_right", "charmenu_bottom" };
		for ( const char *frame : frames ) {
			if ( !ArenaImageMP( assets, images, materials, root + frame, idStr( "gfx/menus/" ) + frame ) ) {
				return false;
			}
		}
		return ArenaImageMP( assets, images, materials, "jk3/player_setup/scrollbar_arrow_left",
							 "gfx/menus/scrollbar_arrow_left" ) &&
			   ArenaImageMP( assets, images, materials, "jk3/player_setup/scrollbar_arrow_right",
							 "gfx/menus/scrollbar_arrow_right" ) &&
			   ArenaImageMP( assets, images, materials, root + "configforce", "gfx/menus/configforce" ) &&
			   ArenaImageMP( assets, images, materials, root + "saberonly", "gfx/menus/saberonly" ) &&
			   ArenaImageMP( assets, images, materials, root + "custom_mp_default", "gfx/mp/custom_mp_default" );
	}
	const char *colors[] = { "red", "orange", "yellow", "green", "blue", "purple" };
	for ( int i = 0; i < 6; ++i ) {
		const idStr name   = root + "saber_" + colors[ i ];
		const idStr source = idStr( "menu/art/saber_" ) + colors[ i ];
		if ( !ArenaImageMP( assets, images, materials, name + "_base", source ) ||
			 !ArenaImageMP( assets, images, materials, name + "_glow", source + "_glow" ) ||
			 !ArenaImageMP( assets, images, materials, name + "_glow2", source + "_glow2" ) ) {
			return false;
		}
		materials += name + "\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap " +
					 images.GetString( name + "_base_path" ) + "\nclamp\nvertexColor\n}\n";
		materials +=
			va( "{\nblend add\nmap %s\nclamp\n}\n{\nblend gl_one, gl_one_minus_src_color\nmap %s\nclamp\n}\n}\n",
				images.GetString( name + "_glow_path" ), images.GetString( name + "_glow2_path" ) );
		fields.Set( va( "saber%d", i ), name );
	}
	const char *scroll[] = { "scrollbar", "scrollbar_arrow_left", "scrollbar_arrow_right", "scrollbar_thumb" };
	for ( int i = 0; i < 4; ++i ) {
		if ( !ArenaImageMP( assets, images, materials, idStr( "jk2/player_setup/" ) + scroll[ i ],
							idStr( "gfx/menus/" ) + scroll[ i ] ) ) {
			return false;
		}
	}
	return ArenaImageMP( assets, images, materials, root + "w_icon_stunbaton", "gfx/hud/w_icon_stunbaton" );
}

static bool PlayerSetupFieldMP( idLexer &lexer, const idStr &title, idStr key, idDict &item, idStrList &labels ) {
	key.ToLower( );
	idToken value;
	if ( key == "showcvar" || key == "hidecvar" || key == "enablecvar" || key == "disablecvar" ) {
		if ( !lexer.CheckTokenString( "{" ) ) {
			return false;
		}
		int mask = 0;
		while ( lexer.ReadToken( &value ) && value != "}" ) {
			if ( value == ";" ) {
				continue;
			}
			if ( value.Length( ) != 1 || value[ 0 ] < '0' || value[ 0 ] > '9' ) {
				return false;
			}
			mask |= 1 << ( value[ 0 ] - '0' );
		}
		item.SetInt( key, mask );
		return value == "}";
	}
	if ( key == "text" || key == "text2" || key == "desctext" ) {
		if ( !lexer.ReadToken( &value ) ) {
			return false;
		}
		// speciesbut leaves its caption blank. The species feeder supplies the current label.
		if ( key == "text" && value == " " ) {
			item.Set( key, value );
			return true;
		}
		if ( !value.StripLeadingOnce( "@" ) ) {
			return false;
		}
		const int index = labels.AddUnique( value );
		item.Set( key == "desctext" ? "desc" : key.c_str( ),
				  va( "#str_%d", ( title == "jk3" ? 91208000 : 90068000 ) + index ) );
		return true;
	}
	if ( key == "background" ) {
		if ( !lexer.ReadToken( &value ) || !value.StripLeadingOnce( "gfx/" ) ) {
			return false;
		}
		value.StripPath( );
		if ( !idGameDirPolicy::IsPortableSegment( value ) ) {
			return false;
		}
		item.Set( key, title + ( value == "menu_box_ingame" ? "/hud/" : "/hud/player/" ) + value );
		return true;
	}
	if ( key == "decoration" || key == "horizontalscroll" || key == "outofboundsclick" ) {
		item.SetInt( key, 1 );
		return true;
	}
	const bool bounds = key == "model_g2mins" || key == "model_g2maxs";
	if ( bounds || key == "rect" || key.Find( "color" ) >= 0 ) {
		idStr vector;
		for ( int i = 0; i < ( bounds ? 3 : 4 ); ++i ) {
			if ( !lexer.ReadToken( &value ) || !idStr::IsNumeric( value ) ) {
				return false;
			}
			// ItemParse_forecolor stops at the negative player-tint sentinel.
			if ( key == "forecolor" && atof( value ) < 0 ) {
				item.SetInt( "playercolor", 1 );
				return true;
			}
			if ( i ) {
				vector += " ";
			}
			vector += value;
		}
		item.Set( key, vector );
		return true;
	}
	if ( key == "textalign" || key == "descalignment" ) {
		if ( !lexer.ReadToken( &value ) ) {
			return false;
		}
		item.SetInt( key, value == "ITEM_ALIGN_CENTER" ? 1 : value == "ITEM_ALIGN_RIGHT" ? 2 : atoi( value ) );
		return true;
	}
	if ( lexer.CheckTokenString( "{" ) ) {
		if ( key == "action" || key == "onopen" || key == "onclose" || key == "onfocus" || key == "leavefocus" ) {
			return q3converter::ReadSetupScript( lexer, title == "jk3", key, item );
		}
		// Script bodies remain owned by the typed gameplay commands.
		// ONLYSTRINGS returns braces as names, not punctuation.
		int depth = 1;
		while ( depth && lexer.ReadToken( &value ) ) {
			if ( value == "{" ) {
				++depth;
			} else if ( value == "}" ) {
				--depth;
			}
		}
		return depth == 0;
	}
	if ( !lexer.ReadToken( &value ) ||
		 strspn( key, "abcdefghijklmnopqrstuvwxyz0123456789_" ) != size_t( key.Length( ) ) ||
		 strspn( value, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-." ) !=
			 size_t( value.Length( ) ) ) {
		return false;
	}
	item.Set( key, value );
	return true;
}

static bool PlayerSetupPageMP( assetSet_t &assets, const idStr &title, const char *source, int expected, idDict &fields,
							   idStrList &labels ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 128 * 1024 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) && token.Icmp( "menuDef" ) ) {
	}
	if ( !lexer.CheckTokenString( "{" ) ) {
		return false;
	}
	idDict	  seen;
	int		  count = 0;
	while ( lexer.ReadToken( &token ) && token != "}" ) {
		if ( token.Icmp( "itemDef" ) ) {
			if ( !PlayerSetupFieldMP( lexer, title, token, fields, labels ) ) {
				common->Warning( "jkxQ3Convert: unsupported menu field %s in %s", token.c_str( ), source );
				return false;
			}
			continue;
		}
		if ( !lexer.CheckTokenString( "{" ) || !fields.FindKey( "rect" ) ) {
			return false;
		}
		idDict item;
		while ( lexer.ReadToken( &token ) && token != "}" ) {
			if ( !PlayerSetupFieldMP( lexer, title, token, item, labels ) ) {
				common->Warning( "jkxQ3Convert: unsupported item field %s in %s at line %d", token.c_str( ), source,
								 lexer.GetLineNum( ) );
				return false;
			}
		}
		// All four predicates in this page's typed format use game type
		// numbers. Never interpret another cvar as a game type.
		if ( token != "}" || !item.FindKey( "name" ) || !item.FindKey( "rect" ) ||
			 idStr::Icmp( item.GetString( "cvartest", "ui_about_gametype" ), "ui_about_gametype" ) ) {
			return false;
		}
		const idStr name	   = item.GetString( "name" );
		const int	occurrence = seen.GetInt( name ) + 1;
		seen.SetInt( name, occurrence );
		const idStr unique = occurrence == 1 ? name : name + va( "_%d", occurrence );
		fields.Set( va( "item%d", count++ ), unique );
		const float parentBorder = fields.GetInt( "border" ) ? fields.GetFloat( "bordersize", "1" ) : 0;
		const float itemBorder	 = item.GetInt( "border" ) ? item.GetFloat( "bordersize", "1" ) : 0;
		item.SetVec4( "rect",
					  MenuScreenRect( fields.GetVec4( "rect" ), item.GetVec4( "rect" ), parentBorder, itemBorder ) );
		for ( int i = 0; i < item.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = item.GetKeyVal( i );
			fields.Set( unique + "_" + entry->GetKey( ), entry->GetValue( ) );
		}
	}
	if ( token != "}" || lexer.HadError( ) || count != expected ) {
		common->Warning( "jkxQ3Convert: expected %d setup items in %s, parsed %d", expected, source, count );
		return false;
	}
	fields.SetInt( "count", count );
	return true;
}

static void WriteSetupPageMP( idStr &defs, const idStr &name, const idDict &fields ) {
	defs += "entityDef " + name + "\n{\n";
	for ( int i = 0; i < fields.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = fields.GetKeyVal( i );
		defs += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
	}
	defs += "}\n";
}

static bool PlayerSetupMP( assetSet_t &assets, const idStr &title, idStr &defs, idStr &materials ) {
	const bool	academy = title == "jk3";
	const char *source	= academy ? "ui/jamp/ingame_player.menu" : "ui/jk2mp/ingame_player.menu";
	idDict		fields;
	idDict		custom;
	idDict		creation;
	idStrList	labels;
	if ( !PlayerSetupPageMP( assets, title, source, academy ? 45 : 44, fields, labels ) ) {
		return false;
	}
	if ( academy ) {
		const char *skins[] = { "MENUS_DEFAULT", "MENUS_TEAM_RED", "MENUS_TEAM_BLUE" };
		for ( int i = 0; i < 3; ++i ) {
			const int index = labels.AddUnique( skins[ i ] );
			fields.Set( va( "skin%d", i ), va( "#str_%d", 91208000 + index ) );
		}
		// Keep the first page's label IDs stable when opening the custom character subpage.
		if ( labels.Num( ) != 40 ||
			 !PlayerSetupPageMP( assets, title, "ui/jamp/ingame_player2.menu", 22, custom, labels ) ) {
			common->Warning( "jkxQ3Convert: could not import Academy custom player page (%d labels)", labels.Num( ) );
			return false;
		}
		const char *species[] = { "jedi_hf", "jedi_hm", "jedi_kdm", "jedi_rm", "jedi_tf", "jedi_zf" };
		custom.SetInt( "speciescount", 6 );
		for ( int i = 0; i < 6; ++i ) {
			idStr key = idStr( "MENUS_" ) + species[ i ];
			key.ToUpper( );
			const int index = labels.AddUnique( key );
			custom.Set( va( "species%d", i ), species[ i ] );
			custom.Set( va( "species%d_text", i ), va( "#str_%d", 91208000 + index ) );
		}
		// Append campaign labels after both arena pages. Existing localized
		// model and part keys keep their assigned numbers.
		if ( labels.Num( ) != 59 || !PlayerSetupPageMP( assets, title, "ui/character.menu", 38, creation, labels ) ) {
			return false;
		}
		creation.SetBool( "campaign", true );
		creation.SetInt( "speciescount", 6 );
		for ( int i = 0; i < 6; ++i ) {
			const idStr key = va( "species%d", i );
			creation.Set( key, custom.GetString( key ) );
			creation.Set( key + "_text", custom.GetString( key + "_text" ) );
		}
	}
	if ( !PlayerSetupLabelsMP( assets, title, labels ) || !PlayerSetupHeadsMP( assets, title, fields ) ||
		 !PlayerSetupArtMP( assets, title, fields, materials ) ) {
		return false;
	}
	WriteSetupPageMP( defs, title + "/hud/player_setup", fields );
	if ( academy ) {
		WriteSetupPageMP( defs, "jk3/hud/player_custom", custom );
		WriteSetupPageMP( defs, "jk3/hud/character", creation );
	}
	return true;
}
