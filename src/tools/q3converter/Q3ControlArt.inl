// Copyright (C) 2026 JKX
// ui/ingamecontrols.menu and the arena popup share the frames but
// select different art in each title. Bind the actual shader image.
static bool ControlArt( assetSet_t &assets, const idStr &title, idStr &materials ) {
	static const char *const sliders[]		= { "slider.tga", "sliderthumb.tga", NULL };
	static const char *const commonImages[] = { "menu_box_dark.tga",
												"menu_blendbox.jpg",
												"menu_buttonback2.jpg",
												"cursor1.tga",
												"menu_buttonback.jpg",
												"menu_top_mp.jpg",
												"menu_boxred.jpg",
												"eax.jpg",
												"greyscale.jpg",
												"scrollbar.jpg",
												"scrollbar_arrow_up_a.tga",
												"scrollbar_arrow_dwn_a.tga",
												NULL };
	static const char *const outcast[]		= { "menu_box_mp.jpg", "menu1.jpg",			  "menu2b.jpg", "menu2r.tga",
												"menu3r.jpg",	   "menu3.jpg",			  "menu4.tga",	"menu_box1.jpg",
												"menu_line.tga",   "scrollbar_thumb.tga", NULL };
	static const char *const academy[] = { "jediacademy.tga",		 "main_background.tga", "main_ring.tga",
										   "menu_rotate_ring_b.tga", "main_leftwindow.tga", "main_rightwindow.tga",
										   "main_centerwindow.tga",	 "main_centerblue.jpg", "menu_boxes_left.tga",
										   "menu_boxes_right.tga",	 "menu_side_text.tga",	"menu_side_text_right.tga",
										   "menu_side_text_b.jpg",	 "scrollbar_thumb.jpg", NULL };
	const char *const		*sets[]			= { commonImages, title == "jk3" ? academy : outcast, sliders };
	idStrList				 owned;
	for ( const char *const *set : sets ) {
		for ( int i = 0; set[ i ]; ++i ) {
			idStr		path;
			const idStr source = idStr( set == sliders ? "menu/new/" : "gfx/menus/" ) + set[ i ];
			if ( !BindRetailArt( assets, owned, source, path, 8u * 1024u * 1024u ) ) {
				return false;
			}
			idStr key = set[ i ];
			key.StripFileExtension( );
			if ( key == "main_ring" ) {
				// ui.shader rotates five degrees per second, with the opposite texture-axis convention.
				materials += title + "/controls/main_ring\n{\nnoShadows\ntranslucent\n{\nblend blend\nclamp\nmap " +
							 path + "\ncolored\nrotate time * -0.013888889\n}\n}\n";
				continue;
			}
			if ( key == "menu_box_dark" ) {
				key = "menu_box_ingame";
			}
			if ( key == "menu4" || key == "jediacademy" ) {
				// ui.shader uses the Outcast lettering's destination alpha for
				// the sweep. Academy redraws its foreground over the reflection.
				const bool academyLogo = key == "jediacademy";
				idStr	   detail;
				if ( !BindRetailArt( assets, owned, academyLogo ? "gfx/menus/env_logo.jpg" : "gfx/menus/menu5.jpg",
									 detail, 8u * 1024u * 1024u ) ) {
					return false;
				}
				materials += title + "/controls/" + key + "\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap " + path +
							 "\nclamp\nvertexColor\n}\n";
				if ( academyLogo ) {
					materials += "{\nblend blend\nmap " + detail +
								 "\nalpha 0.25\nscroll time * 0.03, time * 0.05\n}\n{\nblend blend\nmap " + path +
								 "\nclamp\n}\n";
				} else {
					materials += "{\nblend GL_ONE_MINUS_DST_ALPHA, GL_ONE\nmap " + detail +
								 "\nscale 0.5, 1\nscroll time * -0.15, 0\n}\n";
				}
				materials += "}\n";
				continue;
			}
			if ( key == "menu_buttonback2" || key == "menu_top_mp" ) {
				idStr noise;
				if ( !BindRetailArt( assets, owned, "gfx/hud/static_menu.jpg", noise, 4u * 1024u * 1024u ) ) {
					return false;
				}
				const bool top	= key == "menu_top_mp";
				const int  last = !top && title == "jk2" ? 3 : 2;
				for ( int iBox = 2; iBox <= last; ++iBox ) {
					// ui.shader mirrors only the additive backing on Outcast's skill row.
					const idStr panel = top ? key.c_str( ) : va( "menu_blendbox%d", iBox );
					materials += title + "/controls/" + panel + "\n{\nnoShadows\ntranslucent\n{\nblend ";
					materials += top ? "GL_ONE, GL_ONE_MINUS_SRC_COLOR" : "add";
					materials += "\nmap " + path;
					materials += iBox == 3 ? "\nscale -1, 1\n" : "\nclamp\n";
					materials += "vertexColor\n}\n";
					const char *rates[] = { "1", "-1", "1.7", "-1.7" };
					for ( const char *rate : rates ) {
						materials += va( "{\nblend gl_dst_color, gl_one\nmap %s\nvertexColor\nscroll time * %s, 0\n}\n",
										 noise.c_str( ), rate );
					}
					materials += "}\n";
				}
				if ( top ) {
					continue;
				}
			}
			if ( key == "menu2b" || key == "menu2r" ) {
				const char *suffix = key == "menu2r" ? "r" : "";
				// Q3 applies tcMods in list order. Q4 postmultiplies the matrix,
				// so put the mirror first. Keep its origin at the flare centre
				// and clamp the dark edges to avoid a second rotating hot spot.
				materials += title + "/controls/menu2" + suffix + "\n{\nnoShadows\n{\nblend add\ncolored\nclamp\nmap " +
							 path + "\nrotate time * 0.027777778\n}\n{\nblend add\ncolored\nclamp\nmap " + path +
							 "\ncenterScale -1, 1\nrotate time * -0.013888889\n}\n}\n";
				materials += title + "/controls/menu2b" + suffix +
							 "\n{\nnoShadows\n{\nblend add\ncolored\nclamp\nmap " + path +
							 "\ncenterScale -1, 1\nrotate time * -0.016666667\n}\n}\n";
				continue;
			}
			const char *blend = "blend";
			if ( key == "menu_box_mp" ) {
				blend = "GL_ONE, GL_ONE_MINUS_SRC_COLOR";
			} else if ( key == "scrollbar" || key == "scrollbar_thumb" || key == "menu3r" ) {
				blend = "add";
			} else if ( key == "menu_line" || !key.Cmpn( "scrollbar_arrow_", 16 ) ) {
				blend = "GL_ONE, GL_ONE_MINUS_SRC_ALPHA";
			}
			materials += title + "/controls/" + key + "\n{\nnoShadows\n{\nblend " + blend + "\nclamp\nmap " + path +
						 "\ncolored\n}\n}\n";
		}
	}
	if ( title == "jk2" ) {
		// Outcast's error.menu builds the frame from repeated corner and edge strips.
		const char *pieces[] = { "ingameleftcorner", "ingameleftcornerb", "ingamerightcorner", "ingamerightcornerb",
								 "ingametop",		 "ingamebottom",	  "ingameleft",		   "ingameright",
								 "leftbutton",		 "rightbutton",		  "framebutton",	   "button_back",
								 "warning" };
		for ( const char *piece : pieces ) {
			idStr path;
			if ( !BindRetailArt( assets, owned, idStr( "ui/assets/" ) + piece + ".tga", path, 4u * 1024u * 1024u ) ) {
				return false;
			}
			materials += title + "/controls/" + piece + "\n{\nnoShadows\n{\nblend blend\n";
			// ui.shader repeats the warning tile eight times on both axes.
			materials += !idStr::Cmp( piece, "warning" ) ? "scale 8, 8\n" : "clamp\n";
			materials += "map " + path + "\ncolored\n}\n}\n";
		}
	}
	// UI_ALLMAPS_SELECTION falls back to the menu backdrop when a save
	// lacks both a usable thumbnail and a levelshot for its map.
	idStr fallback;
	if ( !BindRetailArt( assets, owned, "menu/art/unknownmap.jpg", fallback, 4u * 1024u * 1024u ) ||
		 !MenuLevelshots( assets, title, &materials ) ) {
		return false;
	}
	materials +=
		title + "/controls/unknownmap\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + fallback + "\ncolored\n}\n}\n";
	if ( title == "jk3" ) {
		idStr backdrop;
		if ( !BindRetailArt( assets, owned, "menu/art/unknownmap_mp.jpg", backdrop, 4u * 1024u * 1024u ) ) {
			return false;
		}
		materials += title + "/controls/unknownmap_mp\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + backdrop +
					 "\ncolored\n}\n}\n";
	}
	return PublishGeneratedFile( "materials/" + title + "/controls.mtr", materials.c_str( ), materials.Length( ) );
}

// main.menu executes a looping music command independently of installed
// maps. PublishRetailSound reuses the setup media bank when available.
static bool ExportMenuMusic( assetSet_t &assets, const idStr &scope, const char *member, bool credits = false ) {
	assetReference_t sample;
	idStr			 wave;
	idStrList		 owned;
	if ( !assets.Find( member, sample ) ||
		 !PublishRetailSound( true, assets, sample, wave, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
		common->Warning( "jkxQ3Convert: %s main.menu requires '%s'", scope.c_str( ), member );
		return false;
	}
	const idStr shader = "jkx/" + scope + "/music/" + ( credits ? "credits" : "main" ) +
						 "\n{\nglobal\nno_occlusion\nsoundClass 3\nlooping\n" + wave + "\n}\n";
	return WriteAsset( "sound/" + scope + ( credits ? "_credit_music.sndshd" : "_menu_music.sndshd" ), shader.c_str( ),
					   shader.Length( ) );
}

static bool ReadMenuMusic( idLexer &lex, const char *path, idStr &music ) {
	idToken token;
	while ( lex.ReadToken( &token ) && token.Icmp( "onOpen" ) ) {
	}
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			return !lex.HadError( );
		}
		if ( token.Icmp( "exec" ) || !lex.ReadToken( &token ) || token.Icmpn( "music ", 6 ) ) {
			continue;
		}
		idLexer command( token.c_str( ), token.Length( ), path, hudLexerFlags );
		idToken verb, track, extra;
		if ( !command.ReadToken( &verb ) || !command.ReadToken( &track ) || track.Icmpn( "music/", 6 ) ||
			 command.ReadToken( &extra ) || command.HadError( ) || !music.IsEmpty( ) ) {
			return false;
		}
		music = track;
		music.ToLower( );
		music.DefaultFileExtension( ".mp3" );
	}
	return false;
}

// Read just the startup resources. Never execute arbitrary menu commands.
static bool ReadHomeMedia( assetSet_t &assets, const char *path, idStrList &fonts, idStr &music ) {
	idList<byte> bytes;
	if ( !ReadHudSource( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path, hudLexerFlags );
	idToken token;
	if ( !lex.SkipUntilString( "assetGlobalDef" ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	int depth = 1;
	while ( depth && lex.ReadToken( &token ) ) {
		token.ToLower( );
		if ( token == "{" ) {
			++depth;
		} else if ( token == "}" ) {
			--depth;
		} else if ( depth == 1 && ( token == "font" || token == "smallfont" || token == "mediumfont" ||
									token == "bigfont" || token == "small2font" ) ) {
			if ( !lex.ReadToken( &token ) || token.IsEmpty( ) || token.Length( ) > 64 || fonts.Num( ) >= 32 ) {
				return false;
			}
			token.ToLower( );
			if ( strspn( token.c_str( ), "abcdefghijklmnopqrstuvwxyz0123456789_-" ) != size_t( token.Length( ) ) ) {
				return false;
			}
			fonts.AddUnique( token );
		}
	}
	return ReadMenuMusic( lex, path, music );
}


static bool ExportHomeMedia( assetSet_t &assets, const idStr &title, idStrList &fonts ) {
	const char *lists[] = { "ui/menus.txt", title == "jk2" ? "ui/jk2mpmenus.txt" : "ui/jampmenus.txt" };
	for ( int i = 0; i < 2; ++i ) {
		idList<byte> bytes;
		idStrList	 menus;
		if ( !ReadHudSource( assets, lists[ i ], bytes ) ||
			 !HudMenuFiles( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, menus ) ) {
			common->Warning( "jkxQ3Convert: unreadable home list %s", lists[ i ] );
			return false;
		}
		idStr path;
		for ( int j = 0; j < menus.Num( ); ++j ) {
			idStr leaf;
			menus[ j ].ExtractFileName( leaf );
			if ( !i && title == "jk2" && !leaf.Icmp( "credits.menu" ) ) {
				idList<byte> source;
				if ( !ReadHudSource( assets, menus[ j ], source ) )
					return false;
				idLexer credits( reinterpret_cast<const char *>( source.Ptr( ) ), source.Num( ) - 1, menus[ j ],
								 hudLexerFlags );
				idStr	track;
				if ( !ReadMenuMusic( credits, menus[ j ], track ) || track.IsEmpty( ) ||
					 !ExportMenuMusic( assets, title, track, true ) )
					return false;
			}
			if ( !leaf.Icmp( "main.menu" ) ) {
				if ( !path.IsEmpty( ) ) {
					common->Warning( "jkxQ3Convert: ambiguous home in %s: %s, %s", lists[ i ], path.c_str( ),
									 menus[ j ].c_str( ) );
					return false;
				}
				path = menus[ j ];
			}
		}
		idStr music;
		if ( path.IsEmpty( ) || !ReadHomeMedia( assets, path, fonts, music ) ||
			 ( !music.IsEmpty( ) && !ExportMenuMusic( assets, i ? title + "mp" : title, music ) ) ) {
			common->Warning( "jkxQ3Convert: failed to resolve %s startup media for %s", path.c_str( ), lists[ i ] );
			return false;
		}
	}
	return true;
}

static bool ExportControlPage( assetSet_t &assets, const idStr &title ) {
	idStr materials;
	if ( !ExportControls( assets, title, materials ) || !ControlArt( assets, title, materials ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s Classic controls", title.c_str( ) );
		return false;
	}
	common->Printf( "jkxQ3Convert: exported %s Classic controls\n", title.c_str( ) );
	return true;
}
