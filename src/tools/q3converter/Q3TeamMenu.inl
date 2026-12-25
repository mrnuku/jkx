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
		const idStr path = "textures/" + name + extension;
		if ( !assets.Read( ref, bytes, 4194304 ) || !WriteAsset( path, bytes.Ptr( ), bytes.Num( ) ) ) {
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

static bool SiegeScreenJK3MP( assetSet_t &assets, idDict &images, idStr &materials, idStr &defs ) {
	idStrList	labels;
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
		SiegeImageJK3MP( assets, images, materials, defs, "map", arena.mapGraphic );
		for ( int i = 0; i < 2; ++i ) {
			const siegeSide_t &team = arena.sides[ i ];
			const idStr		   side = va( "team%d_", i + 1 );
			SiegeLabelJK3MP( labels, defs, side + "name", team.name );
			SiegeImageJK3MP( assets, images, materials, defs, side + "icon", team.teamIcon );
			for ( int j = 0; j < team.classCount; ++j ) {
				const siegeClass_t &entry = team.classes[ j ];
				const idStr			key	  = side + va( "class%d_", j + 1 );
				SiegeImageJK3MP( assets, images, materials, defs, key + "portrait", entry.portrait );
				SiegeImageJK3MP( assets, images, materials, defs, key + "icon", entry.classIcon );
				SiegeLabelJK3MP( labels, defs, key + "desc", entry.description );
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
										 "CAP_AUTO_JOIN" };
	const char			*stats[]	 = { "HEALTH", "SHIELDS", "SPEED" };
	const char			*languages[] = { "english", "french", "german", "spanish" };
	idList<const char *> keys;
	for ( int i = 0; i < labels.Num( ); ++i ) {
		keys.Append( labels[ i ].c_str( ) );
	}
	for ( const char *language : languages ) {
		idStr output = "{\n";
		if ( !ReadAcademyMenuLabels( assets, language, headers, 13, 91206800, output ) ||
			 !ReadSiegeLabels( assets, language, stats, 3, 91206900, output ) ||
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
		   ArenaImageMP( assets, images, materials, "jk3/hud/cross", "gfx/menus/x" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/mp_spec_symbol", "gfx/2d/mp_spec_symbol" ) &&
		   ArenaImageMP( assets, images, materials, "jk3/hud/mp_autoteam_symbol", "gfx/2d/mp_autoteam_symbol" ) &&
		   SiegeScreenJK3MP( assets, images, materials, defs );
}
