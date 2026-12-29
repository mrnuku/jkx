// Copyright (C) 2026 JKX
// UI_SiegeInit resolves the theme before indexing portraits. Keep archive
// order out of the identity and reuse images across teams and maps.
static bool ArenaImageMP( assetSet_t &assets, idDict &images, idStr &materials, const idStr &name,
						  const idStr &source ) {
	if ( images.FindKey( name ) ) {
		return !source.Icmp( images.GetString( name ) );
	}
	if ( source.IsEmpty( ) || strspn( source, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-/" ) !=
								  size_t( source.Length( ) ) ) {
		return false;
	}
	assetReference_t ref;
	idList<byte>	 bytes;
	const char		*extensions[] = { ".tga", ".png", ".jpg" };
	for ( const char *extension : extensions ) {
		if ( !assets.Find( source + extension, ref ) ) {
			continue;
		}
		idStr path = "textures/" + name + extension;
		if ( !assets.Read( ref, bytes, 4194304 ) || !BindCampaignImage( ref, bytes, path ) ) {
			return false;
		}
		// Keep the retail radar name (yt-1300) intact through both declaration and image lexing.
		const char *quote = name.Find( '-' ) >= 0 ? "\"" : "";
		// Classic draws white vertices. Team tint, radar pulses and menu
		// focus come from SetColor on the submitted surface.
		materials += va( "%s%s%s\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap %s%s%s\nclamp\ncolored\n}\n}\n", quote,
						 name.c_str( ), quote, quote, path.c_str( ), quote );
		images.Set( name, source );
		images.Set( name + "_path", path );
		return true;
	}
	common->Warning( "jkxQ3Convert: missing team image %s", source.c_str( ) );
	return false;
}

// Lit icons in gfx.shader draw the objective first, then add a second
// clamped stage. The overlay sometimes borrows another icon's outline.
static bool SiegeHighlightJK3MP( assetSet_t &assets, idDict &images, idStr &materials, const idStr &name,
								 const idStr &source ) {
	if ( images.FindKey( name ) ) {
		return true;
	}
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( "shaders/gfx.shader", ref ) || !assets.Read( ref, bytes, 1024 * 1024 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "gfx.shader" ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token.Icmp( source ) || !lexer.CheckTokenString( "{" ) ) {
			continue;
		}
		int		  depth = 1;
		idStrList stages;
		while ( depth && lexer.ReadToken( &token ) ) {
			if ( token == "{" ) {
				++depth;
			} else if ( token == "}" ) {
				--depth;
			} else if ( depth == 2 && !token.Icmp( "clampmap" ) && lexer.ReadToken( &token ) ) {
				stages.Append( token );
			}
		}
		if ( depth || stages.Num( ) != 2 ) {
			return false;
		}
		idStr body = name + "\n{\nnoShadows\ntranslucent\n";
		for ( int i = 0; i < 2; ++i ) {
			idStr leaf = "jk3/hud/siege/" + stages[ i ];
			leaf.ToLower( );
			const idStr	 raw	= leaf + "_stage";
			const idStr &target = leaf == name || leaf.Right( 8 ) == "_outline" ? raw : leaf;
			if ( !ArenaImageMP( assets, images, materials, target, stages[ i ] ) ) {
				return false;
			}
			body += i ? "{\nblend add\n" : "{\nblend blend\n";
			body += "map " + idStr( images.GetString( target + "_path" ) ) + "\nclamp\nvertexColor\n}\n";
		}
		materials += body + "}\n";
		images.Set( name, source );
		return true;
	}
	return false;
}

static void SiegeImageJK3MP( assetSet_t &assets, idDict &images, idStr &materials, idStr &defs, const idStr &key,
							 const idStr &source ) {
	if ( source.IsEmpty( ) ) {
		return;
	}
	idStr name = "jk3/hud/siege/" + source;
	name.ToLower( );
	if ( source.Right( 8 ) == "_outline" ? SiegeHighlightJK3MP( assets, images, materials, name, source )
										 : ArenaImageMP( assets, images, materials, name, source ) ) {
		defs += va( "\"%s\" \"%s\"\n", key.c_str( ), name.c_str( ) );
	} else {
		common->Warning( "jkxQ3Convert: unresolved Siege menu image %s (%s)", source.c_str( ), key.c_str( ) );
	}
}

static void SiegeLabelJK3MP( idStrList &keys, idStr &defs, const idStr &key, idStr value ) {
	if ( value.StripLeadingOnce( "@SIEGE_" ) ) {
		const int index = keys.AddUnique( value );
		defs += va( "\"%s\" \"#str_%d\"\n", key.c_str( ), 91207000 + index );
	}
}

// UI_SetSiegeClassCvars packs each feed in retail enum order. An item without a
// description keeps its slot with an empty tooltip. Only learned powers get rows.
struct siegeFeedItem_t {
	const char *icon;
	const char *description;
};

static void SiegeFeedJK3MP( idStr &defs, idStrList &menus, idStrList &ingame, const idStr &key,
							const siegeFeedItem_t *items, int total, int mask, const char *levels = NULL ) {
	int count = 0;
	for ( int i = 0; i < total; ++i ) {
		if ( levels ? levels[ i ] == '0' : !( mask & ( 1 << i ) ) ) {
			continue;
		}
		const idStr row = key + va( "%d_", count++ );
		defs += va( "\"%sicon\" \"jk3/classic/%s\"\n", row.c_str( ), items[ i ].icon );
		if ( levels ) {
			defs += va( "\"%slevel\" \"%c\"\n", row.c_str( ), levels[ i ] );
		}
		idStr label = items[ i ].description;
		if ( !label.IsEmpty( ) ) {
			const int id = label.StripLeadingOnce( "SP_INGAME_" ) ? 91206880 + ingame.AddUnique( label )
																  : 91206820 + menus.AddUnique( label );
			defs += va( "\"%sdesc\" \"#str_%d\"\n", row.c_str( ), id );
		}
	}
	defs += va( "\"%sCount\" \"%d\"\n", key.c_str( ), count );
}

static void SiegeClassFeedsJK3MP( idStr &defs, idStrList &menus, idStrList &ingame, const idDict &types,
								  const idStr &key, const siegeClass_t &entry ) {
	siegeFeedItem_t				 weapons[]	 = { { "", "" },
												 { "w_icon_stunbaton", "" },
												 { "w_icon_melee", "MELEE_DESC" },
												 { "w_icon_lightsaber", "AN_ELEGANT_WEAPON_FOR" },
												 { "w_icon_blaster_pistol", "BLASTER_PISTOL_DESC" },
												 { "w_icon_blaster", "THE_PRIMARY_WEAPON_OF" },
												 { "w_icon_disruptor", "THIS_NEFARIOUS_WEAPON" },
												 { "w_icon_bowcaster", "THIS_ARCHAIC_LOOKING" },
												 { "w_icon_repeater", "THIS_DESTRUCTIVE_PROJECTILE" },
												 { "w_icon_demp2", "COMMONLY_REFERRED_TO" },
												 { "w_icon_flechette", "WIDELY_USED_BY_THE_CORPORATE" },
												 { "w_icon_merrsonn", "THE_PLX_2M_IS_AN_EXTREMELY" },
												 { "w_icon_thermal", "THE_THERMAL_DETONATOR" },
												 { "w_icon_tripmine", "TRIP_MINES_CONSIST_OF" },
												 { "w_icon_detpack", "A_DETONATION_PACK_IS" },
												 { "w_icon_c_rifle", "CONC_RIFLE_DESC" },
												 { "w_icon_briar", "SP_INGAME_BLASTER_PISTOL" },
												 { "w_icon_blaster", "" },
												 { "w_icon_blaster", "" } };
	static const siegeFeedItem_t inventory[] = { { "", "" },
												 { "i_icon_seeker", "AN_ATTACK_DRONE_SIMILAR" },
												 { "i_icon_shieldwall", "THIS_STATIONARY_ENERGY" },
												 { "i_icon_bacta", "SP_INGAME_BACTA_DESC" },
												 { "i_icon_big_bacta", "SP_INGAME_BACTA_DESC" },
												 { "i_icon_zoom", "SP_INGAME_LA_GOGGLES_DESC" },
												 { "i_icon_sentrygun", "THIS_DEADLY_WEAPON_IS" },
												 { "i_icon_jetpack", "JETPACK_DESC" },
												 { "i_icon_healthdisp", "" },
												 { "i_icon_ammodisp", "" },
												 { "i_icon_eweb", "EWEB_DESC" },
												 { "i_icon_cloak", "CLOAK_DESC" } };
	static const siegeFeedItem_t powers[]	 = { { "f_icon_lt_heal", "OF_EFFECT_JEDI_ONLY_NEFFECT" },
												 { "f_icon_levitation", "DURATION_IMMEDIATE_NAREA" },
												 { "f_icon_speed", "DURATION_5_SECONDS_NAREA" },
												 { "f_icon_push", "DURATION_INSTANTANEOUS" },
												 { "f_icon_pull", "INSTANTANEOUS_EFFECT_NAREA" },
												 { "f_icon_lt_telepathy", "DURATION_VARIABLE_20" },
												 { "f_icon_dk_grip", "DURATION_INSTANTANEOUS_NAREA" },
												 { "f_icon_dk_l1", "OF_EFFECT_LIVING_PERSONS" },
												 { "f_icon_dk_rage", "DURATION_VARIABLE_10" },
												 { "f_icon_lt_protect", "DURATION_VARIABLE_NAREA" },
												 { "f_icon_lt_absorb", "DURATION_CONTINUOUS_NAREA" },
												 { "f_icon_lt_healother", "OF_EFFECT_JEDI_ALLIES_NEFFECT" },
												 { "f_icon_dk_forceother", "EFFECT_JEDI_ALLIES_NEFFECT" },
												 { "f_icon_dk_drain", "VARIABLE_NAREA_OF_EFFECT" },
												 { "f_icon_sight", "EFFECT_NAREA_OF_EFFECT" },
												 { "f_icon_saber_attack", "SP_INGAME_FORCE_SABER_OFFENSE_DESC" },
												 { "f_icon_saber_defend", "SP_INGAME_FORCE_SABER_DEFENSE_DESC" },
												 { "f_icon_saber_throw", "SP_INGAME_FORCE_SABER_THROW_DESC" } };
	if ( !entry.saber1.IsEmpty( ) ) {
		if ( !entry.saber2.IsEmpty( ) ) {
			weapons[ 3 ].icon = "w_icon_duallightsaber";
		} else if ( !idStr::Icmp( types.GetString( entry.saber1 ), "SABER_STAFF" ) ) {
			weapons[ 3 ].icon = "w_icon_saberstaff";
		}
	}
	static_assert( sizeof( powers ) / sizeof( powers[ 0 ] ) == sizeof( entry.forcePowers ) - 1 );
	SiegeFeedJK3MP( defs, menus, ingame, key + "weapon", weapons, sizeof( weapons ) / sizeof( weapons[ 0 ] ),
					entry.weapons & ~1 );
	SiegeFeedJK3MP( defs, menus, ingame, key + "inventory", inventory, sizeof( inventory ) / sizeof( inventory[ 0 ] ),
					entry.holdables & ~1 );
	SiegeFeedJK3MP( defs, menus, ingame, key + "force", powers, sizeof( powers ) / sizeof( powers[ 0 ] ), 0,
					entry.forcePowers );
}

static bool SiegeScreenJK3MP( assetSet_t &assets, idDict &images, idStr &materials, idStr &defs ) {
	idStrList labels, menus, ingame;
	idDict	  types;
	if ( !ReadSiegeSaberTypes( assets, types ) ) {
		return false;
	}
	const char *maps[] = { "siege_korriban", "siege_hoth", "siege_desert" };
	for ( const char *map : maps ) {
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( va( "maps/mp/%s.siege", map ), ref ) || !assets.Read( ref, bytes, 16384 ) ) {
			return false;
		}
		bytes.Append( 0 );
		arena_t arena;
		arena.siege = true;
		if ( !ReadSiege( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, arena ) ||
			 !ReadSiegeProfiles( assets, arena ) ) {
			common->Warning( "jkxQ3Convert: missing Siege menu data for %s", map );
			return false;
		}
		defs += va( "entityDef jk3/hud/%s\n{\n", map );
		defs += "\"weaponLabel\" \"#str_91206813\"\n\"inventoryLabel\" \"#str_91206814\"\n\"forceLabel\" "
				"\"#str_91206815\"\n";
		SiegeImageJK3MP( assets, images, materials, defs, "map", arena.mapGraphic );
		for ( int i = 0; i < 2; ++i ) {
			const siegeSide_t &team = arena.sides[ i ];
			const idStr		   side = va( "team%d_", i + 1 );
			SiegeLabelJK3MP( labels, defs, side + "name", team.name );
			if ( team.hasBriefing ) {
				defs += va( "\"%sbriefing\" \"1\"\n", side.c_str( ) );
			}
			SiegeImageJK3MP( assets, images, materials, defs, side + "icon", team.teamIcon );
			for ( int j = 0; j < team.classCount; ++j ) {
				const siegeClass_t &entry = team.classes[ j ];
				const idStr			key	  = side + va( "class%d_", j + 1 );
				SiegeImageJK3MP( assets, images, materials, defs, key + "portrait", entry.portrait );
				SiegeImageJK3MP( assets, images, materials, defs, key + "icon", entry.classIcon );
				SiegeLabelJK3MP( labels, defs, key + "desc", entry.description );
				SiegeClassFeedsJK3MP( defs, menus, ingame, types, key, entry );
				defs += va( "\"%sspeed\" \"%.2f\"\n", key.c_str( ), entry.speed );
				defs += va( "\"%sname\" \"%s\"\n", key.c_str( ), entry.name.c_str( ) );
			}
			for ( int n = 0; n < 8; ++n ) {
				const siegeObjective_t &goal = team.objectives[ n ];
				if ( !goal.present ) {
					continue;
				}
				const idStr key = side + va( "obj%d_", n + 1 );
				SiegeLabelJK3MP( labels, defs, key + "desc", goal.description );
				if ( goal.final > 0 ) {
					defs += va( "\"%sprimary\" \"1\"\n", key.c_str( ) );
				}
				SiegeImageJK3MP( assets, images, materials, defs, key + "pic", goal.graphic );
				SiegeImageJK3MP( assets, images, materials, defs, key + "icon", goal.mapIcon );
				SiegeImageJK3MP( assets, images, materials, defs, key + "lit", goal.litMapIcon );
				SiegeImageJK3MP( assets, images, materials, defs, key + "done", goal.doneMapIcon );
				int x;
				int y;
				int w;
				int h;
				if ( sscanf( goal.mapPos.c_str( ), "%d %d %d %d", &x, &y, &w, &h ) == 4 && x >= 0 && x < 640 &&
					 y >= 0 && y < 480 && w > 0 && w <= 640 && h > 0 && h <= 480 ) {
					defs += va( "\"%srect\" \"%d %d %d %d\"\n", key.c_str( ), x, y, w, h );
				}
			}
		}
		defs += "}\n";
	}
	const char			*headers[]	 = { "MISSION_OBJECTIVES",
										 "JOIN_A_TEAM",
										 "CHOOSE_CLASS",
										 "SIEGE_ASSAULT",
										 "SIEGE_HEAVY_WEAPS",
										 "SIEGE_DEMOLITIONS",
										 "SIEGE_SCOUT",
										 "SIEGE_TECH",
										 "SIEGE_JEDI",
										 "CANCEL",
										 "OKAY",
										 "SPECTATOR",
										 "CAP_AUTO_JOIN",
										 "CLASS_WEAPONS",
										 "CLASS_INVENTORY",
										 "CLASS_FORCEPOWERS",
										 "PRIMARY_OBJECTIVES",
										 "OBJECTIVE_COMPLETED",
										 "SECONDARY_OBJECTIVES" };
	// Both Siege panels replace the initial obj_minidesc text on open
	// and when the cursor selects an objective on either team's map.
	const char			*objectiveTitles[] = { "OBJECTIVE_1", "OBJECTIVE_2", "OBJECTIVE_3", "OBJECTIVE_4",
											   "OBJECTIVE_5", "OBJECTIVE_6", "OBJECTIVE_7", "OBJECTIVE_8" };
	const char			*stats[]	 = { "HEALTH", "SHIELDS", "SPEED" };
	const char			*languages[] = { "english", "french", "german", "spanish" };
	idList<const char *> keys;
	for ( int i = 0; i < labels.Num( ); ++i ) {
		keys.Append( labels[ i ].c_str( ) );
	}
	idList<const char *> descriptions;
	for ( int i = 0; i < menus.Num( ); ++i ) {
		descriptions.Append( menus[ i ].c_str( ) );
	}
	for ( const char *language : languages ) {
		idStr  output = "{\n";
		idDict values;
		if ( !ReadArenaTextTable( assets, language, "sp_ingame", values ) ) {
			return false;
		}
		for ( int i = 0; i < ingame.Num( ); ++i ) {
			idStr value = values.GetString( ingame[ i ] );
			if ( value.IsEmpty( ) ) {
				common->Warning( "jkxQ3Convert: missing Siege description %s (%s)", ingame[ i ].c_str( ), language );
				return false;
			}
			value.Replace( "\\n", "\n" );
			AppendJK2ObjectiveString( output, 91206880 + i, value );
		}
		if ( !ReadAcademyMenuLabels( assets, language, headers, 19, 91206800, output ) ||
			 !ReadAcademyMenuLabels( assets, language, descriptions.Ptr( ), descriptions.Num( ), 91206820, output ) ||
			 !ReadSiegeLabels( assets, language, stats, 3, 91206900, output ) ||
			 !ReadAcademyMenuLabels( assets, language, objectiveTitles, 8, 91206910, output ) ||
			 !ReadSiegeLabels( assets, language, keys.Ptr( ), keys.Num( ), 91207000, output ) ) {
			common->Warning( "jkxQ3Convert: incomplete Siege labels for %s", language );
			return false;
		}
		output += "}\n";
		if ( !WriteAsset( idStr( "strings/" ) + language + "_jk3mp_siege.lang", output.c_str( ), output.Length( ) ) ) {
			return false;
		}
	}
	return true;
}

static bool ArenaTeamImagesMP( assetSet_t &assets, const idStr &title, idStr &materials, idStr &defs ) {
	idDict		images;
	const char *shared[] = { "2d/defer", "2d/colorbar", "hud/mpi_rflag_x", "hud/mpi_bflag_x" };
	for ( const char *source : shared ) {
		if ( !ArenaImageMP( assets, images, materials, title + "/classic/" + ( strchr( source, '/' ) + 1 ),
							idStr( "gfx/" ) + source ) ) {
			return false;
		}
	}
	if ( !outputNamespace.academy ) {
		for ( const char *icon : { "mpi_rflag_ys", "mpi_bflag_ys" } ) {
			if ( !ArenaImageMP( assets, images, materials, title + "/classic/" + icon, idStr( "gfx/hud/" ) + icon ) ) {
				return false;
			}
		}
		return true;
	}
	const char *radar[] = { "radar",
							"goalitem",
							"arrow_w",
							"rocket",
							"atst",
							"shuttle",
							"yt-1300",
							"swoop",
							"bracket",
							"tieb",
							"tief",
							"xw",
							"z95",
							"asteroid",
							"desert/wall",
							"desert/tower",
							"desert/gate",
							"hoth/walldoor",
							"hoth/comcenter",
							"hoth/infirmary",
							"hoth/droidhouse",
							"hoth/bridge",
							"hoth/generator",
							"korriban/gate1" };
	for ( const char *icon : radar ) {
		const idStr source = strchr( icon, '/' ) ? "gfx/mp/siegeicons/" : "gfx/menus/radar/";
		if ( !ArenaImageMP( assets, images, materials, idStr( "jk3/hud/radar/" ) + icon, source + icon ) ) {
			return false;
		}
	}
	return ArenaImageMP( assets, images, materials, "jk3/hud/count", "gfx/mp/count" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/siege/gfx/mp/c_icon_tech", "gfx/mp/c_icon_tech" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/cross", "gfx/menus/x" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/mp_spec_symbol", "gfx/2d/mp_spec_symbol" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/mp_autoteam_symbol", "gfx/2d/mp_autoteam_symbol" ) &&
		   SiegeScreenJK3MP( assets, images, materials, defs );
}
