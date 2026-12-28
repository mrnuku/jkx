// Copyright (C) 2026 JKX
// Both rules screens select a description by "show" target, not declaration
// order. A target can own a scroll field and multiple pictures (Academy bacta).
static bool RulesItemsMP( assetSet_t &assets, const idStr &source, const idStr &title, idList<idDict> &items,
						  idStrList &stances, idStr &initial ) {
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
	idToken token, value;
	int		depth = 0;
	bool	item  = false;
	idDict	fields;
	while ( lexer.ReadToken( &token ) ) {
		token.ToLower( );
		if ( token == "{" ) {
			++depth;
		} else if ( token == "}" ) {
			if ( depth == 3 && item ) {
				items.Append( fields );
				item = false;
			}
			if ( --depth < 0 ) {
				return false;
			}
		} else if ( depth == 2 && token == "itemdef" ) {
			if ( items.Num( ) >= 256 ) {
				return false;
			}
			item = true;
			fields.Clear( );
		} else if ( token == "show" && ( depth == 4 || ( depth == 3 && !item ) ) ) {
			if ( !lexer.ReadToken( &value ) ) {
				return false;
			}
			if ( value.Right( 5 ) == "_desc" ) {
				if ( item ) {
					fields.Set( "show", value );
				} else {
					initial = value;
				}
			}
		} else if ( depth == 4 && item && token == "open" ) {
			if ( !lexer.ReadToken( &value ) ) {
				return false;
			}
			fields.Set( "open", value );
		} else if ( depth == 3 && item ) {
			if ( token == "cvarfloatlist" && !idStr::Icmp( fields.GetString( "name" ), "move_titles" ) ) {
				if ( !lexer.CheckTokenString( "{" ) ) {
					return false;
				}
				while ( lexer.ReadToken( &value ) && value != "}" ) {
					idToken number;
					if ( !value.StripLeadingOnce( "@" ) || !lexer.ReadToken( &number ) ||
						 number != va( "%d", stances.Num( ) ) ) {
						return false;
					}
					stances.Append( value );
				}
				if ( value != "}" ) {
					return false;
				}
			} else if ( token == "text" || token == "desctext" || token == "background" ) {
				if ( !lexer.ReadToken( &value ) ) {
					return false;
				}
				if ( token == "background" || value.StripLeadingOnce( "@" ) ) {
					fields.Set( token, value );
				}
			} else if ( token == "name" || token == "group" || token == "rect" || token == "lineheight" ||
						token == "maxlinechars" || token == "elementheight" || token == "forecolor" ||
						token == "font" || token == "textscale" || token == "textstyle" ||
						!token.Icmpn( "textalign", 9 ) ) {
				if ( !PlayerSetupFieldMP( lexer, title, token, fields, stances ) ) {
					return false;
				}
			}
		}
	}
	return !lexer.HadError( ) && !depth;
}

static void RulesLabelMP( idDict &page, const idStr &key, const idStr &value, int base, idStrList &labels ) {
	if ( !value.IsEmpty( ) ) {
		page.Set( key, va( "#str_%d", base + labels.AddUnique( value ) ) );
	}
}

static void RulesStyleMP( idDict &page, const idStr &key, const idDict &item, int base, idStrList &labels ) {
	const char *style[] = { "rect",		 "font",	  "textalign", "textalignx",   "textaligny",
							"textscale", "textstyle", "forecolor", "elementheight" };
	for ( const char *field : style ) {
		if ( item.FindKey( field ) ) {
			page.Set( key + "_" + field, item.GetString( field ) );
		}
	}
	RulesLabelMP( page, key + "_text", item.GetString( "text" ), base, labels );
	RulesLabelMP( page, key + "_hint", item.GetString( "desctext" ), base, labels );
}

static void RulesViewMP( idDict &page, const idStr &prefix, const idDict &item ) {
	page.Set( prefix + "view", item.GetString( "rect" ) );
	page.SetInt( prefix + "viewy", item.GetInt( "textaligny" ) );
	page.SetInt( prefix + "height", item.GetInt( "lineheight" ) );
	page.SetInt( prefix + "chars", item.GetInt( "maxlinechars" ) );
}

// The MP move feeder omits SP's long jump. Its dual stance also has
// different roll-stab instructions from the single and staff stances.
static bool RulesMovesMP( idDict &page, int base, idStrList &labels, const idStrList &stances ) {
	static const char *const moves[ 6 ][ 12 ] = {
		{ "FORCE_JUMP1", "FORCE_FLIP", "ROLL", "BACKFLIP_OFF_WALL", "SIDEFLIP_OFF_WALL", "WALL_RUN", "WALL_GRAB_JUMP",
		  "RUN_UP_WALL_BACKFLIP", "JUMPUP_FROM_KNOCKDOWN", "JUMPKICK_FROM_KNOCKDOWN", "ROLL_FROM_KNOCKDOWN" },
		{ "STAB_BACK", "LUNGE_ATTACK", "FAST_ATTACK_KATA", "ATTACK_ENEMYONGROUND", "CARTWHEEL", "BOTH_ROLL_STAB" },
		{ "SLASH_BACK", "FLIP_ATTACK", "MEDIUM_ATTACK_KATA", "ATTACK_ENEMYONGROUND", "CARTWHEEL", "BOTH_ROLL_STAB" },
		{ "SLASH_BACK", "JUMP_ATTACK", "STRONG_ATTACK_KATA", "ATTACK_ENEMYONGROUND", "CARTWHEEL", "BOTH_ROLL_STAB" },
		{ "SLASH_BACK", "FLIP_FORWARD_ATTACK", "DUAL_SABERS_TWIRL", "ATTACK_ENEMYONGROUND", "DUAL_SABER_BARRIER",
		  "DUAL_STAB_FRONT_BACK", "DUAL_STAB_LEFT_RIGHT", "CARTWHEEL", "BOTH_ROLL_STAB" },
		{ "STAB_BACK", "BACK_FLIP_ATTACK", "SABER_STAFF_TWIRL", "ATTACK_ENEMYONGROUND", "SPINNING_KATA", "KICK1",
		  "JUMP_KICK", "BUTTERFLY_ATTACK", "BOTH_ROLL_STAB" } };
	if ( stances.Num( ) != 6 ) {
		return false;
	}
	page.SetInt( "page5_initial", 2 );
	page.SetInt( "page5_count", stances.Num( ) );
	for ( int i = 0; i < stances.Num( ); ++i ) {
		const idStr prefix = va( "page5_%d_", i );
		RulesLabelMP( page, prefix + "text", stances[ i ], base, labels );
		int count = 0;
		while ( moves[ i ][ count ] ) {
			const idStr key	 = prefix + va( "%d_", count );
			const idStr move = idStr( "MENUS_" ) + moves[ i ][ count++ ];
			RulesLabelMP( page, key + "text", move, base, labels );
			RulesLabelMP( page, key + "desc", move + ( i != 4 && move == "MENUS_BOTH_ROLL_STAB" ? "2_DESC" : "_DESC" ),
						  base, labels );
		}
		page.SetInt( prefix + "count", count );
	}
	return true;
}

static bool RulesPageMP( assetSet_t &assets, const idStr &title, const idStr &source, int index, idDict &page,
						 idStrList *banks, idDict &images, idStr &materials ) {
	idList<idDict> items;
	idStrList	   stances;
	idStr		   initial;
	if ( !RulesItemsMP( assets, source, title, items, stances, initial ) ) {
		return false;
	}
	const int	bank   = index == 5 ? CONTROL_RULES_MOVES : index >= 3 ? CONTROL_RULES_EQUIPMENT : CONTROL_RULES;
	const int	base   = ControlsLabelBase( title ) + controlsBankSize * bank;
	idStrList  &labels = banks[ bank ];
	const idStr prefix = va( "page%d_", index );
	page.SetInt( prefix + "initial", index ? -1 : 0 );
	int count = 0;
	for ( int i = 0; i < items.Num( ); ++i ) {
		const idDict &item	= items[ i ];
		const idStr	  group = item.GetString( "group" );
		const idStr	  name	= item.GetString( "name" );
		// The weapons header is unnamed in Outcast and has group "none" in Academy.
		const bool weaponTitle = index == 3 &&
								 !idStr::Icmp( item.GetString( "background" ), "gfx/menus/menu_blendbox" ) &&
								 item.FindKey( "text" );
		if ( weaponTitle || ( !group.Icmp( "rulesheader" ) && ( index || name == "default_rulesheader" ) ) ) {
			RulesStyleMP( page, prefix + "header", item, base, labels );
			page.Set( prefix + "header", page.GetString( prefix + "header_text" ) );
		} else if ( name == "backbutton" ) {
			RulesStyleMP( page, prefix + "back", item, base, labels );
		} else if ( index == 5 ) {
			if ( name == "item_desc" ) {
				RulesViewMP( page, prefix, item );
			} else if ( name == "move_titles_title" || name == "moveslist_title" || name == "move_titles" ||
						name == "moveslist" ) {
				const char *slot = name == "move_titles_title" ? "titles"
								   : name == "moveslist_title" ? "moves"
								   : name == "move_titles"	   ? "type"
															   : "list";
				RulesStyleMP( page, prefix + slot, item, base, labels );
			}
		} else if ( group.Right( 8 ) == "_submenu" && item.FindKey( "text" ) ) {
			const idStr row = prefix + va( "%d", count );
			RulesStyleMP( page, row, item, base, labels );
			if ( !index ) {
				const char *targets[] = { "rulesMenu_games", "rulesMenu_force", "rulesMenu_weapons", "rulesMenu_items",
										  "rulesMenu_moves" };
				for ( int n = 0; n < 5; ++n ) {
					if ( !idStr::Icmp( targets[ n ], item.GetString( "open" ) ) ) {
						page.SetInt( row + "_target", n + 1 );
					}
				}
				if ( !page.FindKey( row + "_target" ) ) {
					return false;
				}
			} else {
				const idStr target = item.GetString( "show" );
				if ( !target.Icmp( initial ) ) {
					page.SetInt( prefix + "initial", count );
				}
				for ( int j = 0; j < items.Num( ); ++j ) {
					const idDict &part = items[ j ];
					if ( target.IsEmpty( ) || target.Icmp( part.GetString( "name" ) ) ||
						 idStr::Icmp( part.GetString( "group" ), "gamedesc" ) ) {
						continue;
					}
					if ( part.FindKey( "text" ) ) {
						RulesLabelMP( page, row + "_desc", part.GetString( "text" ), base, labels );
						RulesViewMP( page, row + "_", part );
					} else if ( part.FindKey( "background" ) ) {
						idStr image = part.GetString( "background" );
						image.ToLower( );
						const idStr material = title + "/controls/" + image;
						if ( !ArenaImageMP( assets, images, materials, material, image ) ) {
							return false;
						}
						const bool second = page.FindKey( row + "_icon" ) != NULL;
						page.Set( row + ( second ? "_icon2" : "_icon" ), material );
						page.Set( row + ( second ? "_iconrect2" : "_iconrect" ), part.GetString( "rect" ) );
					}
				}
				if ( !page.FindKey( row + "_desc" ) ) {
					return false;
				}
			}
			++count;
		}
	}
	if ( !page.FindKey( prefix + "header" ) ) {
		return false;
	}
	if ( index == 5 ) {
		return RulesMovesMP( page, base, labels, stances );
	}
	page.SetInt( prefix + "count", count );
	return count > 0;
}
