// Copyright (C) 2026 JKX
// Academy SP ui/ingamemissionselect{1,2,3}, ingameforceselect and ingamewpnselect.
// Keep typed destinations and conditions, never executable menu text. Campaign.cpp owns commands and progression.
struct selectionMedia_t {
	idDict images;
	idDict fields;
	idDict selectionSounds;
	idStr  materials;

	bool Destination( const idStr &key, const idStr &command ) {
		if ( command.Icmpn( "maptransition ", 14 ) || fields.FindKey( key ) ) {
			return false;
		}
		const idStr map = command.Mid( 14, command.Length( ) - 14 );
		if ( map.IsEmpty( ) || map.Find( " " ) >= 0 || !idGameDirPolicy::IsPortableSegment( map ) ) {
			return false;
		}
		fields.Set( key, map );
		return true;
	}

	bool Image( assetSet_t &assets, idStr name ) {
		name.ToLower( );
		if ( images.FindKey( name ) ) {
			return true;
		}
		assetReference_t ref;
		if ( !assets.Image( name, ref ) || name.Find( ".." ) >= 0 ) {
			common->Warning( "jkxQ3Convert: missing menu image %s", name.c_str( ) );
			return false;
		}
		const idStr material = "jk3/selection/" + name;
		idStr		path	 = idStr( "textures/jk3/selection/" ) + ref.name;
		if ( !CampaignImage( assets, ref.name, path ) ) {
			return false;
		}
		images.Set( name, material );
		materials += material + "\n{\nnoShadows\n{\nblend blend\ncolored\n";
		if ( name == "gfx/menus/mission_bottomleft_galax1" ) {
			materials += "scroll time * -0.02, 0\n";
		} else if ( name == "gfx/menus/mission_bottomleft_galax2" ) {
			materials += "scroll time * -0.01, 0\n";
		} else {
			materials += "clamp\n";
		}
		materials += "map " + path + "\n}\n}\n";
		return true;
	}

	bool WeaponAction( assetSet_t &assets, idLexer &lex, bool throwable ) {
		// UI_RunMenuScript reads weapon, ammo pool, count, three item names and the cue.
		// The menu orders DEMP before repeater and detpack before tripmine. Bind by ID.
		idToken args[ 7 ];
		for ( int i = 0; i < 7; ++i ) {
			if ( !lex.ReadToken( &args[ i ] ) || args[ i ] == "}" || ( i < 3 && !args[ i ].IsNumeric( ) ) ) {
				return false;
			}
		}
		const int weapon = atoi( args[ 0 ] );
		if ( weapon < 3 || weapon > 13 ) {
			return false;
		}
		const int slot	  = weapon == 13 ? 6 : weapon >= 9 ? weapon - 2 : weapon - 3;
		const int pools[] = { 2, 3, 3, 4, 3, 4, 4, 5, 7, 8, 9 };
		const int amount  = atoi( args[ 2 ] );
		if ( throwable != ( slot >= 8 ) || atoi( args[ 1 ] ) != pools[ slot ] || amount <= 0 || amount > 999 ||
			 args[ 6 ].Icmpn( "sound/weapons/", 14 ) ) {
			return false;
		}
		const idStr key = va( "snd_select%d", slot );
		if ( fields.FindKey( key ) ) {
			return false;
		}
		// The trip mine button also plays the detpack cue.
		idStr target = selectionSounds.GetString( args[ 6 ] );
		if ( target.IsEmpty( ) ) {
			if ( !BindCampaignSound( assets, args[ 6 ], target ) ) {
				common->Warning( "jkxQ3Convert: cannot export weapon selection sound %s", args[ 6 ].c_str( ) );
				return false;
			}
			selectionSounds.Set( args[ 6 ], target );
		}
		fields.Set( key, target );
		fields.SetInt( va( "ammo_select%d", slot ), amount );
		return true;
	}

	struct bounds_t {
		idVec4 rect	  = vec4_zero;
		bool   border = false;
		float  size	  = 1;

		bool Read( idLexer &lex, const idToken &key ) {
			const bool rectangle = !key.Icmp( "rect" );
			for ( int i = 0; i < ( rectangle ? 4 : 1 ); ++i ) {
				idToken part;
				if ( !lex.ReadToken( &part ) || !part.IsNumeric( ) ) {
					return false;
				}
				if ( rectangle ) {
					rect[ i ] = atof( part );
				} else if ( !key.Icmp( "border" ) ) {
					border = atoi( part ) != 0;
				} else {
					size = atof( part );
				}
			}
			return true;
		}
	};

	bool Menu( assetSet_t &assets, const char *path, const char *prefix, const char *root = "background" ) {
		idList<byte> bytes;
		if ( !Source( assets, path, bytes ) ) {
			return false;
		}
		idLexer	   lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags | LEXFL_ONLYSTRINGS );
		bounds_t   parent;
		bool	   fullscreen = false;
		const bool tier		  = !idStr::Icmpn( prefix, "tier", 4 );
		bool	   header	  = true;
		idToken	   token;
		while ( lex.ReadToken( &token ) ) {
			if ( token.Icmp( "itemDef" ) ) {
				if ( header && ( !token.Icmp( "rect" ) || !token.Icmp( "border" ) || !token.Icmp( "bordersize" ) ) &&
					 !parent.Read( lex, token ) ) {
					return false;
				}
				if ( header && !token.Icmp( "fullscreen" ) ) {
					if ( !lex.ReadToken( &token ) || !token.IsNumeric( ) ) {
						return false;
					}
					fullscreen = atoi( token ) != 0;
				}
				if ( header && !token.Icmp( "onOpen" ) ) {
					if ( !lex.ExpectTokenString( "{" ) ) {
						return false;
					}
					int depth = 1;
					while ( depth && lex.ReadToken( &token ) ) {
						if ( token == "{" ) {
							++depth;
						} else if ( token == "}" ) {
							--depth;
						} else if ( tier && depth == 1 && !token.Icmp( "show" ) ) {
							if ( !lex.ReadToken( &token ) || !idGameDirPolicy::IsPortableSegment( token ) ) {
								return false;
							}
							fields.Set( idStr( "open_" ) + prefix, token );
						}
					}
					if ( depth ) {
						return false;
					}
				}
				continue;
			}
			if ( header && fullscreen ) {
				parent.rect = idVec4( 0, 0, 640, 480 );
			}
			if ( header && ( parent.rect.x || parent.rect.y || parent.border ) ) {
				fields.SetBool( idStr( "screen_" ) + prefix + root, true );
			}
			header = false;
			if ( !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			idToken	 name;
			idToken	 image;
			idStr	 block;
			idToken	 group;
			idStr	 condition;
			idDict	 targets;
			int		 launch = -1;
			idToken	 test;
			idStr	 values;
			bool	 substring	= false;
			bool	 weaponTest = false;
			int		 choices	= 0;
			bool	 hide		= false;
			bounds_t item;
			while ( lex.ReadToken( &token ) && token != "}" ) {
				if ( token == "{" ) {
					int depth = 1;
					while ( depth && lex.ReadToken( &token ) ) {
						if ( token == "{" ) {
							++depth;
						} else if ( token == "}" ) {
							--depth;
						} else if ( depth == 1 && !condition.IsEmpty( ) && block == condition ) {
							// Only preserve tokens used by the typed campaign predicates.
							if ( token != ";" ) {
								if ( !values.IsEmpty( ) ) {
									values += " ";
								}
								values += token;
								if ( weaponTest ) {
									if ( token.Length( ) != 1 || token[ 0 ] < '1' || token[ 0 ] > '3' ) {
										return false;
									}
									choices |= 1 << ( token[ 0 ] - '0' );
								}
							}
						} else if ( tier && depth == 1 && block == "action" &&
									( !token.Icmp( "show" ) || !token.Icmp( "hide" ) ) ) {
							const bool show = !token.Icmp( "show" );
							if ( !lex.ReadToken( &token ) || !idGameDirPolicy::IsPortableSegment( token ) ) {
								return false;
							}
							targets.SetBool( token, show );
						} else if ( depth == 1 && block == "action" && !token.Icmp( "play" ) &&
									( !idStr::Icmp( prefix, "forcehelp_" ) || !idStr::Icmp( prefix, "weaponhelp_" ) ) &&
									lex.CheckTokenString( "sound/misc/nomenu.wav" ) &&
									!fields.FindKey( "snd_nomenu" ) ) {
							assetReference_t entry;
							if ( assets.Find( "sound/misc/nomenu.wav", entry ) ||
								 assets.Find( "sound/misc/nomenu.mp3", entry ) ) {
								idStr target;
								if ( !BindCampaignSound( assets, entry.name, target ) ) {
									return false;
								}
								fields.Set( "snd_nomenu", target );
							} else {
								common->Warning( "%s: optional action sound/misc/nomenu.wav unavailable", path );
							}
						} else if ( depth == 1 && block == "action" && !token.Icmp( "uiScript" ) ) {
							if ( !lex.ReadToken( &token ) ) {
								return false;
							}
							if ( !idStr::Icmp( prefix, "weapon_" ) &&
								 ( !token.Icmp( "addweaponselection" ) || !token.Icmp( "addthrowweaponselection" ) ) ) {
								if ( !WeaponAction( assets, lex, !token.Icmp( "addthrowweaponselection" ) ) ) {
									return false;
								}
							} else if ( !idStr::Icmp( prefix, "summary_" ) && !name.Icmp( "story3" ) &&
										!token.Icmp( "startmap" ) ) {
								if ( !lex.ReadToken( &token ) || !idGameDirPolicy::IsPortableSegment( token ) ||
									 fields.FindKey( "story_map_3" ) ) {
									return false;
								}
								fields.Set( "story_map_3", token );
							}
						} else if ( depth == 1 && block == "action" && !name.Icmpn( "accbut", 6 ) &&
									!token.Icmp( "setcvar" ) && lex.CheckTokenString( "tier_mapname" ) ) {
							if ( !lex.ReadToken( &token ) || !Destination( idStr( "map_" ) + prefix + name, token ) ) {
								return false;
							}
						} else if ( depth == 1 && block == "action" && weaponTest && !token.Icmp( "exec" ) ) {
							if ( !lex.ReadToken( &token ) ) {
								return false;
							}
							if ( hide ) {
								if ( choices != 14 || token.Icmp( "vstr tier_mapname" ) ) {
									return false;
								}
								launch = 0;
								fields.Set( "launch_0", "tier_mapname" );
							} else {
								const int slot = choices == 2 ? 1 : choices == 4 ? 2 : choices == 8 ? 3 : 0;
								launch		   = slot;
								if ( !slot || !Destination( va( "launch_%d", slot ), token ) ) {
									return false;
								}
							}
						} else if ( !token.Icmp( "playVoice" ) && !name.Icmpn( "accbut", 6 ) ) {
							if ( !lex.ReadToken( &token ) || token.Icmpn( "sound/chars/", 12 ) ) {
								return false;
							}
							fields.Set( "voice_" + idStr( prefix ) + name, token );
						} else if ( depth == 1 && ( !token.Icmp( "setitemrect" ) || !token.Icmp( "transition2" ) ) ) {
							const bool transition = !token.Icmp( "transition2" );
							idToken	   target;
							if ( !lex.ReadToken( &target ) ) {
								return false;
							}
							// Keep the row which moved a shared item. Its own initial
							// rect can have zero area, notably deallocate_fbutton.
							const char *field = NULL;
							if ( !target.Icmp( "planet_name" ) && !name.Icmpn( "miss", 4 ) ) {
								field = transition ? "planet_to_" : "planet_from_";
							} else if ( !transition && !target.Icmp( "button_glow" ) &&
										( !idStr::Icmpn( prefix, "tier", 4 ) || !name.Icmp( "inst_done_button" ) ) ) {
								field = "glow_";
							} else if ( !transition && !target.Icmp( "deallocate_fbutton" ) &&
										!idStr::Icmp( prefix, "power_" ) ) {
								field = "undo_";
							}
							const bool zoom = tier && transition && !field && !name.Icmpn( "miss", 4 );
							if ( !field && !zoom ) {
								continue;
							}
							if ( zoom && !idGameDirPolicy::IsPortableSegment( target ) ) {
								return false;
							}
							idVec4 label;
							for ( int i = 0; i < 4; ++i ) {
								if ( !lex.ReadToken( &token ) || !token.IsNumeric( ) ) {
									return false;
								}
								label[ i ] = atof( token );
							}
							if ( zoom ) {
								// Every mission has its own transition2 targets. Tier three
								// reuses big_planet while earlier tiers move individual planets.
								const idStr row = idStr( prefix ) + name;
								if ( !target.Icmpn( "loc_but", 7 ) ) {
									fields.Set( "collapse_" + row + "_" + target, label.ToString( 0 ) );
								} else {
									fields.Set( "zoom_item_" + row, idStr( prefix ) + target );
									fields.Set( "zoom_to_" + row, label.ToString( 0 ) );
								}
							} else {
								fields.Set( idStr( field ) + prefix + name, label.ToString( 0 ) );
							}
						}
					}
					if ( depth ) {
						return false;
					}
					block.Clear( );
				} else if ( !token.Icmp( "action" ) || !token.Icmp( "hidecvar" ) || !token.Icmp( "showcvar" ) ||
							!token.Icmp( "disablecvar" ) || !token.Icmp( "enablecvar" ) ) {
					block = token;
					block.ToLower( );
					if ( block != "action" ) {
						condition = block;
						values.Clear( );
						hide = block == "hidecvar";
					}
				} else if ( !token.Icmp( "cvartest" ) ) {
					if ( !lex.ReadToken( &test ) ) {
						return false;
					}
					weaponTest = !name.Icmp( "beginmission" ) && !test.Icmp( "weapon_menu" );
				} else if ( !token.Icmp( "cvarsubstring" ) ) {
					substring = true;
				} else if ( !token.Icmp( "name" ) ) {
					if ( !lex.ReadToken( &name ) ) {
						return false;
					}
				} else if ( !token.Icmp( "background" ) ) {
					if ( !lex.ReadToken( &image ) ) {
						return false;
					}
				} else if ( !token.Icmp( "group" ) ) {
					if ( !lex.ReadToken( &group ) ) {
						return false;
					}
				} else if ( !token.Icmp( "rect" ) || !token.Icmp( "border" ) || !token.Icmp( "bordersize" ) ) {
					if ( !item.Read( lex, token ) ) {
						return false;
					}
				}
			}
			if ( name.IsEmpty( ) || !name.Icmp( "precache" ) ) {
				continue;
			}
			idStr key = idStr( prefix ) + name;
			// Each tier reuses map_title for the galaxy and the mission list.
			if ( tier && !name.Icmp( "map_title" ) && fields.FindKey( key ) ) {
				key = idStr( prefix ) + "missions_title";
			}
			// Both result menus reuse "border" for the two rules and
			// "grip" for Drain and Grip. Preserve both authored rectangles.
			const bool summary = !idStr::Icmp( prefix, "summary_" ) || !idStr::Icmp( prefix, "goto_" );
			const bool divider = summary && !name.Icmp( "border" );
			if ( ( divider || ( summary && !name.Icmp( "grip" ) ) ) && fields.FindKey( key ) ) {
				key += "_second";
			}
			if ( launch >= 0 ) {
				// Four beginmission items share one name but have distinct actions and tests.
				key += va( "_%d", launch );
			}
			if ( !values.IsEmpty( ) ) {
				if ( !test.Icmp( "tiers_complete" ) ) {
					fields.Set( "complete_" + key, values );
				} else if ( !test.Icmp( "tier_storyinfo" ) ) {
					fields.Set( "storytest_" + key, values );
				} else if ( !test.Icmp( "storyhead" ) ) {
					fields.Set( "headtest_" + key, values );
				} else if ( weaponTest ) {
					fields.Set( "weapontest_" + key, values );
				}
				if ( tier || !idStr::Icmp( prefix, "weapon_" ) ) {
					fields.Set( "condition_" + key, condition );
					if ( substring ) {
						fields.SetBool( "substring_" + key, true );
					}
				}
			}
			if ( tier ) {
				if ( !group.IsEmpty( ) && group.Icmp( "none" ) ) {
					fields.Set( "group_" + key, group );
				}
				for ( int i = 0; i < targets.GetNumKeyVals( ); ++i ) {
					const idKeyValue *target = targets.GetKeyVal( i );
					fields.Set( "visible_" + key + "_" + target->GetKey( ), target->GetValue( ) );
				}
			}
			// A zero-area planet is the initial zoom anchor, not a missing item.
			if ( ( ( item.rect.z > 0 && item.rect.w > 0 ) || ( tier && ( item.rect.x || item.rect.y ) ) ) &&
				 !fields.FindKey( key ) ) {
				const idVec4 rect = MenuScreenRect( parent.rect, item.rect, parent.border ? parent.size : 0,
													!divider && item.border ? item.size : 0 );
				fields.Set( key, rect.ToString( 0 ) );
			}
			image.ToLower( );
			if ( image.IsEmpty( ) || image.Find( "gfx/menus/planets/" ) == 0 ) {
				continue;
			}
			if ( image == "gfx/menus/scanlines" || image == "gfx/menus/menu_buttonback" ) {
				continue;
			}
			if ( !Image( assets, image ) ) {
				return false;
			}
			fields.Set( "pic_" + key, images.GetString( image ) );
		}
		return fields.FindKey( idStr( prefix ) + root ) != NULL;
	}

	bool Planets( assetSet_t &assets ) {
		idList<byte> bytes;
		if ( !Source( assets, "shaders/ui.shader", bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, "ui.shader", lexerFlags );
		idToken shader;
		int		count = 0;
		while ( lex.ReadToken( &shader ) ) {
			if ( shader.Icmpn( "gfx/menus/planets/", 18 ) || !lex.CheckTokenString( "{" ) ) {
				continue;
			}
			idStr planet;
			shader.ExtractFileName( planet );
			idToken token;
			int		depth = 1;
			while ( depth && lex.ReadToken( &token ) ) {
				if ( token == "{" ) {
					++depth;
				} else if ( token == "}" ) {
					--depth;
				} else if ( !token.Icmp( "animMap" ) ) {
					if ( lex.ParseInt( ) != 8 ) {
						return false;
					}
					for ( int i = 0; i < 32; ++i ) {
						if ( !lex.ReadToken( &token ) || !Image( assets, token ) ) {
							return false;
						}
						fields.Set( va( "planet_%s_%d", planet.c_str( ), i ), images.GetString( token ) );
					}
					++count;
				}
			}
		}
		if ( count != 14 ) {
			common->Warning( "jkxQ3Convert: expected 14 planet animations, got %d", count );
			return false;
		}
		return true;
	}

	bool Font( assetSet_t &assets ) {
		// Academy qfiles.h dfontdat_t, 256 little-endian glyphInfo_t records.
		idList<byte> bytes;
		if ( !Source( assets, "fonts/ergoec.fontdat", bytes ) || bytes.Num( ) != 7181 ||
			 !Image( assets, "fonts/ergoec" ) ) {
			return false;
		}
		idFile_Memory font( "ergoec", ( const char * )bytes.Ptr( ), bytes.Num( ) - 1 );
		for ( int i = 0; i < 256; ++i ) {
			short  width;
			short  height;
			short  advance;
			short  offset;
			int	   baseline;
			idVec4 uv;
			font.ReadShort( width );
			font.ReadShort( height );
			font.ReadShort( advance );
			font.ReadShort( offset );
			font.ReadInt( baseline );
			for ( int j = 0; j < 4; ++j ) {
				font.ReadFloat( uv[ j ] );
			}
			fields.Set( va( "glyph_%d", i ),
						va( "%d %d %d %d %d %s", width, height, advance, offset, baseline, uv.ToString( 8 ) ) );
		}
		return true;
	}
};

bool Summary( assetSet_t &assets, selectionMedia_t &media ) {
	if ( !media.Menu( assets, "ui/ingamegototier.menu", "goto_" ) ||
		 !media.Menu( assets, "ui/ingamemissionselect.menu", "summary_" ) ||
		 !media.Menu( assets, "ui/ingameforcestatus.menu", "status_" ) ) {
		return false;
	}
	return true;
}

bool Selection( assetSet_t &assets ) {
	selectionMedia_t media;
	if ( !Summary( assets, media ) ) {
		return false;
	}
	const char		*menus[]  = { "missionselect1", "missionselect2", "missionselect3", "forceselect", "wpnselect" };
	const char		*prefix[] = { "tier1_", "tier2_", "tier3_", "power_", "weapon_" };
	for ( int i = 0; i < 5; ++i ) {
		const idStr path = va( "ui/ingame%s.menu", menus[ i ] );
		if ( !media.Menu( assets, path, prefix[ i ] ) ) {
			common->Warning( "jkxQ3Convert: invalid menu %s", path.c_str( ) );
			return false;
		}
	}
	for ( int i = 1; i <= 3; ++i ) {
		if ( !media.Image( assets, va( "gfx/menus/hex_pattern_%d", i ) ) ||
			 !media.Image( assets, va( "gfx/menus/hex_pattern_%d_gold", i ) ) ) {
			return false;
		}
	}
	if ( !media.Image( assets, "gfx/menus/mission_bottomleft_galax1" ) ||
		 !media.Image( assets, "gfx/menus/mission_bottomleft_galax2" ) || !media.Planets( assets ) ||
		 !media.Font( assets ) ) {
		return false;
	}
	for ( int tier = 1; tier <= 3; ++tier ) {
		for ( int row = 1; row <= 5; ++row ) {
			if ( !media.fields.FindKey( va( "map_tier%d_accbut%d", tier, row ) ) ) {
				common->Warning( "Missing mission selection action at tier %d row %d", tier, row );
				return false;
			}
		}
	}
	for ( int slot = 0; slot <= 3; ++slot ) {
		if ( !media.fields.FindKey( va( "launch_%d", slot ) ) ) {
			common->Warning( "Missing weapon_menu launch action %d", slot );
			return false;
		}
	}
	for ( int slot = 0; slot < 11; ++slot ) {
		if ( !media.fields.FindKey( va( "snd_select%d", slot ) ) ) {
			common->Warning( "Missing weapon selection action %d", slot );
			return false;
		}
	}
	if ( !media.fields.FindKey( "story_map_3" ) ||
		 !media.Menu( assets, "ui/ingameforcehelp.menu", "forcehelp_", "window" ) ||
		 !media.Menu( assets, "ui/ingamewpnselecthelp.menu", "weaponhelp_", "window" ) ) {
		return false;
	}
	// WINDOW_STYLE_FILLED uses vertex color and shares the menu's 2D blend order.
	media.materials += "jk3/selection/panel\n{\nnoShadows\n{\nblend blend\ncolored\nmap _white\n}\n}\n";
	const char *labels[]	= { "TATOOINE",
								"BAKURA",
								"BLENJEEL",
								"CORELLIA",
								"NAR_KREETA",
								"ZONJU_V",
								"KRIL_DOR",
								"CORUSCANT",
								"DOSUUN",
								"CHANDRILA",
								"TANAAB",
								"YALARA",
								"BYSS",
								"ORD_MANTELL",
								"ACCEPT",
								"GALACTIC_MAP",
								"ALLOCATE_FP",
								"CHOOSEWEAPONS",
								"WEAPONSCHOSEN",
								"ALLOCATED_FP",
								"HELP",
								"OKAY",
								"FORCE_UPGRADE_HELP",
								"WEAPON_SELECTION_HELP" };
	const char *abilities[] = { "HEAL", "MIND_TRICK", "PROTECT", "ABSORB", "DRAIN", "GRIP", "LIGHTNING", "RAGE" };
	const int	labelCount	= sizeof( labels ) / sizeof( labels[ 0 ] );
	idStrList	keys;
	const char *requested[ 32 ];
	for ( const char *ability : abilities ) {
		keys.Append( va( "FORCE_%s_DESC", ability ) );
		for ( int i = 1; i <= 3; ++i ) {
			keys.Append( va( "FORCE_%s_LVL%d_DESC", ability, i ) );
		}
	}
	for ( int i = 0; i < keys.Num( ); ++i ) {
		requested[ i ] = keys[ i ];
	}
	const char *missions[] = { "t1_sour",	"t1_surprise", "t1_fatal", "t1_danger", "t1_rail",
							   "t2_rancor", "t2_trip",	   "t2_wedge", "t2_rogue",	"t2_dpred",
							   "t3_rift",	"t3_stamp",	   "t3_hevil", "t3_byss",	"t3_bounty" };
	idStrList	cues;
	for ( int i = 0; i < 15; ++i ) {
		const idStr key	   = va( "voice_tier%d_accbut%d", i / 5 + 1, i % 5 + 1 );
		const idStr source = media.fields.GetString( key );
		idStr		cue;
		source.ExtractFileBase( cue );
		cues.Append( cue );
		idStr target;
		if ( source.IsEmpty( ) || !BindCampaignSound( assets, source, target ) ) {
			common->Warning( "jkxQ3Convert: invalid mission acknowledgment %s (%s)", key.c_str( ), source.c_str( ) );
			return false;
		}
		const int end = source.Find( '/', 12 );
		if ( source.Find( "sound/chars/" ) != 0 || end <= 12 ) {
			return false;
		}
		media.fields.Set( idStr( "speaker_" ) + missions[ i ], source.Mid( 12, end - 12 ) );
		media.fields.Set( key, target );
	}
	// target_level_change supplies either a numbered introduction or the previous mission.
	const char *comments[]	 = { "MLUK_03", "MLUK_04", "MLUK_05", "MLUK_01", "MLUK_02",
								 "MKYK_05", "MKYK_04", "MKYK_03", "MKYK_01", "MKYK_02" };
	const char *menuLabels[] = { "MISSION_COMPLETE", "CUR_FORCE_ALLOC", "NEXT_MISSION", "CONTINUE", "FORCE_JUMP",
								 "FORCE_SENSE",		 "DEFENSE",			"OFFENSE",		"THROW",	"FORCE_DRAIN",
								 "FORCE_GRIP",		 "FORCE_LIGHTNING", "RAGE" };
	const char *stats[] = { "ENEMIESKILLED", "SECRETAREAS", "LIGHTSABERUSE", "THROWN", "BLOCKS",		"LEGATTACKS",
							"ARMATTACKS",	 "BODYATTACKS", "FORCEUSE",		 "ABSORB", "HEAL",			"MINDTRICK",
							"PROTECTION",	 "PULL",		"PUSH",			 "SPEED",  "SECRETAREAS_OF" };
	idStrList	tables;
	idStrList	references;
	idStrList	names;
	for ( int i = 0; i < 43; ++i ) {
		idStr cue;
		idStr field;
		if ( i < 18 ) {
			const idStr number = va( "%d", i + 1 );
			cue				   = "storyinfo/" + number;
			field			   = "story_" + number;
			tables.Append( va( "tier%d", i / 6 + 1 ) );
			references.Append( number );
		} else if ( i < 33 ) {
			const idStr map = missions[ i - 18 ];
			cue				= "tiervictory/" + map;
			field			= "victory_" + map;
			tables.Append( "tiervictory" );
			references.Append( map == "t1_rail" ? "T1_RAIL_01" : map.c_str( ) );
		} else {
			const idStr line = comments[ i - 33 ];
			cue				 = ( i < 38 ? "luke/misc/" : "kyle/misc/" ) + line;
			field			 = va( "alignment_%d", i - 33 );
			tables.Append( "misc" );
			references.Append( line );
		}
		names.Append( field );
		idStr path;
		cue.ToLower( );
		if ( !BindCampaignSound( assets, "sound/chars/" + cue + ".mp3", path ) ) {
			common->Warning( "jkxQ3Convert: missing summary audio %s", cue.c_str( ) );
			return false;
		}
		media.fields.Set( "voice_" + field, path );
	}
	for ( const char *label : menuLabels ) {
		tables.Append( "menus" );
		references.Append( label );
		names.Append( va( "summary_label_%s", label ) );
	}
	for ( const char *label : stats ) {
		tables.Append( "sp_ingame" );
		references.Append( label );
		names.Append( va( "summary_label_%s", label ) );
	}
	for ( const char *language : languages ) {
		idDict strings;
		idDict descriptions;
		if ( !StringTable( assets, language, "menus", strings, labels, labelCount ) ||
			 !StringTable( assets, language, "sp_ingame", descriptions, requested, keys.Num( ) ) ) {
			return false;
		}
		idStr text = "{\n";
		for ( int i = 0; i < labelCount + keys.Num( ); ++i ) {
			const char *name = i < labelCount ? labels[ i ] : requested[ i - labelCount ];
			if ( !AddString( text, 91140000 + i, ( i < labelCount ? strings : descriptions ).GetString( name ) ) ) {
				common->Warning( "jkxQ3Convert: missing %s selection label %s", language, name );
				return false;
			}
			media.fields.Set( name, va( "#str_%d", 91140000 + i ) );
		}
		for ( int i = 0; i < cues.Num( ); ++i ) {
			const char *key = cues[ i ];
			if ( !StringTable( assets, language, missions[ i ], strings, &key, 1 ) ||
				 !AddString( text, 91140100 + i, strings.GetString( key ) ) ) {
				common->Warning( "jkxQ3Convert: missing %s mission acknowledgment %s", language, key );
				return false;
			}
			media.fields.Set( va( "accept_%s", missions[ i ] ), va( "#str_%d", 91140100 + i ) );
		}
		for ( int i = 0; i < names.Num( ); ++i ) {
			const char *key = references[ i ];
			if ( !StringTable( assets, language, tables[ i ], strings, &key, 1 ) ||
				 !AddString( text, 91140200 + i, strings.GetString( key ) ) ) {
				common->Warning( "jkxQ3Convert: missing summary label %s %s %s", language, tables[ i ].c_str( ), key );
				return false;
			}
			media.fields.Set( names[ i ], va( "#str_%d", 91140200 + i ) );
		}
		// Raven string tables encode line breaks as a literal escape.
		text.Replace( "\\\\n", "\\n" );
		if ( !WriteText( va( "strings/%s_jk3_selection.lang", language ), text + "}\n" ) ) {
			return false;
		}
	}
	idStr declaration = "entityDef academy_selection\n{\n";
	for ( int i = 0; i < media.fields.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = media.fields.GetKeyVal( i );
		declaration += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
	}
	return WriteText( "def/jk3_selection.def", declaration + "}\n" ) &&
		   WriteText( "materials/jk3/selection.mtr", media.materials );
}
