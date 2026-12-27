// The SP page and arena popup reuse item names within each binding group.
// Preserve itemDef order, including Academy's weapon 13 ahead of weapon 9.
static int ControlsLabelBase( const idStr &title ) {
	return title == "jk3" ? 91209000 : 90069000;
}

// Keep the published movement, join and status IDs independent of which
// combat page comes first in the source menu.
static constexpr int controlsCombatOffset = 100;

static bool ControlsLabels( assetSet_t &assets, const idStr &title, const idStrList &labels, const idStrList &combat ) {
	const bool		   academy = title == "jk3";
	const int		   first   = ControlsLabelBase( title );
	const int		   count   = labels.Num( ) + combat.Num( );
	const char		  *keys[ 128 ];
	jk2ObjectiveText_t entries[ 129 ];
	if ( !labels.Num( ) || labels.Num( ) >= controlsCombatOffset || !combat.Num( ) || count > 128 ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		const idStr &key = i < labels.Num( ) ? labels[ i ] : combat[ i - labels.Num( ) ];
		if ( key.Icmpn( "MENUS", 5 ) || key.Find( '_' ) != ( academy ? 5 : 6 ) ||
			 ( !academy && ( key[ 5 ] < '0' || key[ 5 ] > '3' ) ) ) {
			return false;
		}
		keys[ i ] = key.c_str( ) + ( academy ? 6 : 7 );
	}
	// UI_DrawKeyBindStatus uses the arena notice. Neither SP menu table
	// contains the old WAITINGFORKEY reference.
	const char *waiting = "WAITING_FOR_NEW_KEY";
	if ( !academy ) {
		for ( int package = 0; package < 4; ++package ) {
			const char *parts[ 128 ];
			for ( int i = 0; i < count; ++i ) {
				const idStr &key = i < labels.Num( ) ? labels[ i ] : combat[ i - labels.Num( ) ];
				parts[ i ]		 = key[ 5 ] == '0' + package ? keys[ i ] : "";
			}
			if ( !ReadJK2ObjectiveText( assets, va( "strip/menus%d.sp", package ), entries, parts, count ) ) {
				return false;
			}
		}
		if ( !ReadJK2ObjectiveText( assets, "strip/mp_ingame.sp", entries + count, &waiting, 1 ) ) {
			return false;
		}
	}
	for ( int lang = 0; lang < jk2ObjectiveLanguageCount; ++lang ) {
		const char *language = jk2ObjectiveLanguages[ lang ].language;
		if ( !idStr::Icmp( language, "british" ) || !idStr::Icmp( language, "italian" ) ) {
			continue;
		}
		idStr output = "{\n";
		if ( academy ) {
			idDict arena;
			if ( !ReadAcademyMenuLabels( assets, language, keys, labels.Num( ), first, output ) ||
				 !ReadAcademyMenuLabels( assets, language, keys + labels.Num( ), combat.Num( ),
										 first + controlsCombatOffset, output ) ||
				 !ReadArenaTextTable( assets, language, "mp_ingame", arena ) || !*arena.GetString( waiting ) ) {
				return false;
			}
			AppendJK2ObjectiveString( output, first + labels.Num( ), arena.GetString( waiting ) );
		} else {
			for ( int i = 0; i <= count; ++i ) {
				const idStr &value =
					entries[ i ].texts[ lang ].IsEmpty( ) ? entries[ i ].texts[ 0 ] : entries[ i ].texts[ lang ];
				if ( value.IsEmpty( ) ) {
					common->Warning( "jkxQ3Convert: missing %s controls label %s", language,
									 i == count ? waiting : keys[ i ] );
					return false;
				}
				idStr	   utf8;
				const bool converted = LangDict_ConvertCodePageToUtf8( value, value.Length( ), LANGCP_WESTERN, utf8 );
				const int  index	 = i == count		   ? labels.Num( )
									   : i < labels.Num( ) ? i
														   : controlsCombatOffset + i - labels.Num( );
				AppendJK2ObjectiveString( output, first + index, converted ? utf8 : value );
			}
		}
		output += "}\n";
		if ( !WriteAsset( idStr( "strings/" ) + language + "_" + title + "_controls.lang", output.c_str( ),
						  output.Length( ) ) ) {
			return false;
		}
	}
	return true;
}

static bool ControlsCommand( const idStr &command, bool weapons ) {
	if ( weapons ) {
		if ( command == "weapnext" || command == "weapprev" || command == "weapon 10" || command == "weapon 13" ) {
			return true;
		}
		return command.Length( ) == 8 && !command.Cmpn( "weapon ", 7 ) && command[ 7 ] >= '1' && command[ 7 ] <= '9';
	}
	return command == "cg_thirdperson !" || command == "saberAttackCycle" || command == "centerview" ||
		   command == "invnext" || command == "invprev" || command == "+button2" ||
		   ( command.Length( ) > 1 && command[ 0 ] == '+' &&
			 strspn( command.c_str( ) + 1, "abcdefghijklmnopqrstuvwxyz" ) == size_t( command.Length( ) - 1 ) );
}

static bool ControlsItem( const idStr &title, const idDict &item, idDict &page, idStrList &labels, idStrList &combat ) {
	const idStr name = item.GetString( "name" );
	const idStr group	   = item.GetString( "group" );
	const bool	attack	   = !group.Icmp( "attackcontrols" );
	const bool	weapons	   = !group.Icmp( "weaponcontrols" );
	bool		combatPage = false;
	idStr		slot;
	if ( ( attack || weapons || !group.Icmp( "movecontrols" ) ) &&
		 !idStr::Icmp( item.GetString( "type" ), "ITEM_TYPE_BIND" ) ) {
		const char *command = item.GetString( "cvar" );
		const char *count	= attack ? "attack_count" : weapons ? "weapon_count" : "count";
		const int	row		= page.GetInt( count );
		if ( row >= 13 || !ControlsCommand( command, weapons ) || !item.FindKey( "desctext" ) ) {
			return false;
		}
		combatPage = attack || weapons;
		slot	   = va( "%s%d", attack ? "attack" : weapons ? "weapon" : "row", row );
		page.SetInt( count, row + 1 );
		page.Set( slot + "_command", command );
	} else if ( !name.Icmp( "playerconfigtitle" ) || !name.Icmp( "control_title" ) ) {
		slot = "heading";
	} else if ( !name.Icmp( "movementcontrolbutton" ) ) {
		slot = "movement";
	} else if ( !name.Icmp( "attackcontrolbutton" ) || !name.Icmp( "weaponscontrolbutton" ) ) {
		slot	   = !name.Icmp( "attackcontrolbutton" ) ? "attack" : "weapons";
		combatPage = true;
	} else if ( !name.Icmp( "backbutton" ) ) {
		slot = "back";
	} else if ( !name.Icmp( "resume" ) ) {
		slot = "resume";
	} else if ( !name.Icmp( "keyBindStatus" ) ) {
		slot = "status";
	} else {
		return true;
	}
	if ( !page.FindKey( "rect" ) || !item.FindKey( "rect" ) || page.FindKey( slot + "_rect" ) ) {
		return false;
	}
	const float parentBorder = page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0;
	const float itemBorder	 = item.GetInt( "border" ) ? item.GetFloat( "bordersize", "1" ) : 0;
	page.SetVec4( slot + "_rect",
				  MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ), parentBorder, itemBorder ) );
	const char *layout[] = { "font", "textscale", "textalign", "textalignx", "textaligny", "forecolor" };
	for ( const char *key : layout ) {
		page.Set( slot + "_" + key, item.GetString( key, "0" ) );
	}
	if ( slot == "status" ) {
		return true;
	}
	for ( int i = 0; i < 2; ++i ) {
		idStr token = item.GetString( i ? "desctext" : "text" );
		if ( i && token.IsEmpty( ) ) {
			continue;
		}
		if ( !token.StripLeadingOnce( "@" ) ) {
			return false;
		}
		const int index = combatPage ? controlsCombatOffset + combat.AddUnique( token ) : labels.AddUnique( token );
		page.Set( slot + ( i ? "_desc" : "_text" ), va( "#str_%d", ControlsLabelBase( title ) + index ) );
	}
	return true;
}

static bool ControlsPage( assetSet_t &assets, const idStr &title, const char *source, idDict &page, idStrList &labels,
						  idStrList &combat, bool multiplayer ) {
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
	int	   depth  = 1;
	bool   inItem = false;
	idDict item;
	while ( depth && lexer.ReadToken( &token ) ) {
		token.ToLower( );
		if ( token == "{" ) {
			++depth;
			continue;
		}
		if ( token == "}" ) {
			if ( depth == 2 && inItem ) {
				if ( !ControlsItem( title, item, page, labels, combat ) ) {
					common->Warning( "jkxQ3Convert: invalid controls item in %s at line %d", source,
									 lexer.GetLineNum( ) );
					return false;
				}
				inItem = false;
			}
			--depth;
			continue;
		}
		if ( depth == 1 && token == "itemdef" ) {
			if ( !lexer.CheckTokenString( "{" ) ) {
				return false;
			}
			item.Clear( );
			inItem = true;
			++depth;
			continue;
		}
		if ( depth > 2 || ( depth == 2 && !inItem ) ) {
			continue;
		}
		if ( depth == 2 && ( token == "name" || token == "group" || token == "type" || token == "cvar" ||
							 token == "text" || token == "desctext" ) ) {
			idToken value;
			if ( !lexer.ReadToken( &value ) ) {
				return false;
			}
			item.Set( token, value );
		} else if ( token == "rect" || token == "border" || token == "bordersize" ||
					( depth == 1 && ( token == "descx" || token == "descy" || token == "descscale" ||
									  token == "desccolor" || token == "descalignment" || token == "focuscolor" ) ) ||
					( depth == 2 && ( token == "font" || token == "textscale" || token == "textalign" ||
									  token == "textalignx" || token == "textaligny" || token == "forecolor" ) ) ) {
			if ( !PlayerSetupFieldMP( lexer, title, token, depth == 1 ? page : item, labels ) ) {
				common->Warning( "jkxQ3Convert: invalid controls layout in %s at line %d", source,
								 lexer.GetLineNum( ) );
				return false;
			}
		}
	}
	const bool academy = title == "jk3";
	const int  attacks = academy ? ( multiplayer ? 11 : 8 ) : ( multiplayer ? 8 : 9 );
	page.Set( "heading", page.GetString( "heading_text" ) );
	return !depth && !lexer.HadError( ) && page.GetInt( "count" ) == 10 && page.GetInt( "attack_count" ) == attacks &&
		   page.GetInt( "weapon_count" ) == ( academy ? 13 : 12 ) && page.FindKey( "attack_text" ) &&
		   page.FindKey( "weapons_text" ) && page.FindKey( "heading_text" ) && page.FindKey( "movement_text" ) &&
		   page.FindKey( "status_rect" );
}

static bool ExportControls( assetSet_t &assets, const idStr &title ) {
	const bool	academy = title == "jk3";
	idStrList	labels;
	idStrList	combat;
	idDict		pages[ 2 ];
	const char *sources[] = { "ui/ingamecontrols.menu",
							  academy ? "ui/jamp/ingame_controls.menu" : "ui/jk2mp/ingame_controls.menu" };
	for ( int i = 0; i < 2; ++i ) {
		if ( !ControlsPage( assets, title, sources[ i ], pages[ i ], labels, combat, i != 0 ) ) {
			common->Warning( "jkxQ3Convert: incomplete %s controls in %s", title.c_str( ), sources[ i ] );
			return false;
		}
	}
	const int join = labels.AddUnique( academy ? "MENUS_KEYBIND_OR" : "MENUS3_KEYBIND_OR" );
	if ( !ControlsLabels( assets, title, labels, combat ) ) {
		return false;
	}
	idStr defs;
	for ( int i = 0; i < 2; ++i ) {
		pages[ i ].Set( "join_text", va( "#str_%d", ControlsLabelBase( title ) + join ) );
		pages[ i ].Set( "status_text", va( "#str_%d", ControlsLabelBase( title ) + labels.Num( ) ) );
		WriteSetupPageMP( defs, title + ( i ? "/hud/controls_mp" : "/hud/controls_sp" ), pages[ i ] );
	}
	return WriteAsset( "def/" + title + "/controls.def", defs.c_str( ), defs.Length( ) );
}
