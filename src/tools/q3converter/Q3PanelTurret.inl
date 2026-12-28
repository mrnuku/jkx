// Copyright (C) 2026 JKX
static bool RunnerAudio( assetSet_t &assets, const idStr &name, const idStr *members, int count, bool multiplayer,
						 bool less, idStr &sounds, uint64_t &work, uint64_t &output, idList<idStr> &owned,
						 bool loop = false );

// The panel gun has two separate sound sources. panel_turret_shoot
// plays ladygun_fire on the turret, then the muzzle effect plays its
// own weapon sound at the flash. Retain the alternative samples as a
// single shader so the sound engine chooses one per flash.
static bool PanelAudio( assetSet_t &assets, const idStr &root, const char *suffix, const idList<idStr> &members,
						idStr &sounds, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr shader = "sound/" + root + suffix;
	sounds += shader + "\n{\nminDistance 345.6\nmaxDistance 595.6\n";
	for ( int i = 0; i < members.Num( ); ++i ) {
		assetReference_t source;
		idStr			 sample;
		if ( !ResolveIcarusSound( assets, members[ i ], source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		sounds += sample + "\n";
	}
	sounds += "}\n";
	return members.Num( ) != 0;
}

// A material owns its stage settings. The underlying frame can belong
// to the retail pack even when several effects play it at different rates.
static bool BindSceneImage( assetSet_t &assets, const idStr &member, idStr &path, uint64_t &work, uint64_t &output,
							idList<idStr> &owned ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( member, source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work || bytes.Num( ) <= 0 ) {
		common->Warning( "jkxQ3Convert: cannot read scene image '%s'", member.c_str( ) );
		return false;
	}
	work -= assets.Diagnostic( ).references;
	return PublishSceneImage( source, bytes, path, output, owned );
}

static bool PanelImage( assetSet_t &assets, const idStr &root, const char *suffix, const char *member,
						const char *blend, const char *color, idStr &materials, uint64_t &work, uint64_t &output,
						idList<idStr> &owned ) {
	const idStr material  = root + suffix;
	const char *extension = idStr::CheckExtension( member, ".tga" )	  ? ".tga"
							: idStr::CheckExtension( member, ".png" ) ? ".png"
																	  : ".jpg";
	idStr		path	  = "textures/" + material + extension;
	if ( !BindSceneImage( assets, member, path, work, output, owned ) ) {
		return false;
	}
	materials += material + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend " + blend + "\nmap " + path + "\nclamp\n" +
				 color + "\n}\n}\n";
	return true;
}

// Import the shader and sound lists of the two stock effect families.
// As with the E-11 and turret bolt declarations the BSE envelopes below
// describe only these retail effects, not arbitrary authored EFX graphs.
static bool PanelEffectMedia( assetSet_t &assets, const char *member, idList<idStr> &shaders, idList<idStr> &sounds,
							  uint64_t &work ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( member, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	idLexer lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		const bool audio = !token.Icmp( "sounds" );
		if ( !audio && token.Icmp( "shader" ) && token.Icmp( "shaders" ) ) {
			continue;
		}
		if ( !lex.ExpectTokenString( "[" ) ) {
			return false;
		}
		idList<idStr> &list = audio ? sounds : shaders;
		while ( lex.ReadToken( &token ) && token != "]" ) {
			if ( list.Num( ) >= 3 ) {
				return false;
			}
			list.Append( token );
		}
		if ( token != "]" ) {
			return false;
		}
	}
	return !lex.HadError( );
}

static bool PanelMuzzle( assetSet_t &assets, const idStr &root, idStr &sounds, idStr &materials, uint64_t &work,
						 uint64_t &output, idList<idStr> &owned, const char *gun = NULL, bool portable = false ) {
	const bool	  academy = !gun && outputNamespace.academy;
	const char	 *member  = gun		  ? gun
							: academy ? "effects/ships/imp_blastermuzzleflash.efx"
									  : "effects/emplaced/muzzle_flash.efx";
	idList<idStr> shaders;
	idList<idStr> samples;
	if ( !PanelEffectMedia( assets, member, shaders, samples, work ) || shaders.Num( ) != 2 || samples.Num( ) == 0 ||
		 !( gun ? PanelAudio( assets, root, "_fire", samples, sounds, work, output, owned )
				: RunnerAudio( assets, root + "_muzzle", samples.Ptr( ), samples.Num( ), false, false, sounds, work,
							   output, owned ) ) ||
		 !PanelImage( assets, root, "_side", shaders[ 0 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_front", shaders[ 1 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ) {
		return false;
	}
	const char *tint = academy ? "0.1098,0.3333,0.1451" : "1,1,1";
	const bool	compactFlash = academy || portable;
	const char *duration	 = portable ? "0.05,0.05" : "0.03,0.03";
	const idStr effect		 = gun ? root + "_flash" : root;
	idStr		fx			 = "effect effects/" + effect + "\n{\nsize 128\n";
	fx += va( "spawner \"side\" { count %s\nline { duration %s blend add material \"%s_side\"\n"
			  "start { length { line %s } size { line %s } tint { point %s } fade { line %s } }\n"
			  "motion { size { envelope linear } fade { envelope linear } }\n"
			  "end { size { point %d } fade { point 0.35 } }\n}\n}\n",
			  compactFlash ? "1,1" : "1,2", duration, root.c_str( ), compactFlash ? "24,0,0,30,0,0" : "34,0,0,50,0,0",
			  compactFlash ? "6.25,8.5" : "15,25", tint, compactFlash ? "0.5,0.6" : "0.6,0.8", compactFlash ? 6 : 8 );
	fx += va(
		"spawner \"front\" { count %s\nsprite { duration %s blend add material \"%s_front\"\n"
		"start { position { point %d,0,0 } rotate { box 0,1 } size { line %s } tint { point %s } fade { line %s } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { %s } fade { point %s } }\n}\n}\n",
		compactFlash ? "1,1" : "2,3", duration, root.c_str( ), compactFlash ? 5 : 0,
		compactFlash ? "8,8,10.5,10.5" : "15,15,35,35", tint, compactFlash ? "0.8,1" : "0.4,0.5",
		compactFlash ? "point 7,7" : "line 8,8,12,12", compactFlash ? "0.5" : "0.2" );
	// FxTemplate supplies 50 ms for a light without an explicit life.
	fx += va( "light \"flash\" { light { duration 0.05,0.05 material \"lights/defaultPointLight\"\n"
			  "start { size { point %s } tint { point %s } } } }\n",
			  compactFlash ? "75,75,75" : "125,125,125",
			  portable	? "1,0.8,0.1"
			  : academy ? tint
						: "1,0.7,0.2" );
	if ( !compactFlash ) {
		fx += "shake \"kick\" { duration 0.08,0.08 ravenShake ( 0.9 1.1 160 160 ) }\n";
	}
	// Mounted weapons play the firing cue on the weapon's sound channel.
	if ( !gun ) {
		fx += "sound \"shot\" { ravenBurst soundShader \"sound/" + root + "_muzzle\" }\n";
	}
	fx += "}\n";
	return PublishSceneMedia( "effects/" + effect + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool PanelBoltJK3( assetSet_t &assets, const idStr &root, const idStr &name, idStr &materials, uint64_t &work,
						  uint64_t &output, idList<idStr> &owned ) {
	idList<idStr> shaders;
	idList<idStr> samples;
	if ( !PanelEffectMedia( assets, "effects/ships/imp_blastershot.efx", shaders, samples, work ) ||
		 shaders.Num( ) != 3 || shaders[ 1 ].Icmp( shaders[ 2 ] ) ||
		 !PanelImage( assets, root, "_core", shaders[ 0 ] + ".tga", "blend", "colored", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_glow", shaders[ 1 ] + ".jpg", "add", "colored", materials, work, output,
					  owned ) ) {
		return false;
	}
	// The Imperial bolt uses two rear-facing lines and a sprite 45 units
	// behind the origin. Native layer profiles use the midpoint of each range.
	const idStr def = "entityDef " + name +
					  "_bolt\n{\n\"layers\" \"3\"\n"
					  "\"layer0_extent\" \"0 -400 15\"\n\"layer0_color\" \"0.09412 0.949 0.07451 0.65\"\n"
					  "\"layer0_material\" \"" +
					  root +
					  "_core\"\n"
					  "\"layer1_extent\" \"0 -400 40.5\"\n\"layer1_color\" \"0 0.8 0 0.9\"\n"
					  "\"layer1_material\" \"" +
					  root +
					  "_glow\"\n"
					  "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"-45 0 27\"\n"
					  "\"layer2_color\" \"0.2608 0.5686 0.31175 1\"\n\"layer2_material\" \"" +
					  root + "_glow\"\n}\n";
	return PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned );
}

static bool FindPanelTurret( const bspView_t &bsp, uint64_t held, uint64_t &work, bool &needed ) {
	entityView_t	 entities;
	entitySettings_t limits;
	// Both the scene table and entityView_t include the same resident BSP.
	if ( held >= limits.limits.memoryLimit || held < uint64_t( bsp.FileBytes( ) ) ) {
		return false;
	}
	limits.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	needed = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type && entities.Equal( *type, "misc_panel_turret" ) ) {
			needed = true;
			break;
		}
	}
	return true;
}

static bool ExportPanelTurrets( const bspView_t &bsp, const char *base, const char *scene, assetSet_t &assets,
								uint64_t memory, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	bool needed;
	if ( !FindPanelTurret( bsp, memory + assets.MemoryBytes( ) + PathMemory( owned ), work, needed ) ) {
		return false;
	}
	if ( !needed ) {
		return true;
	}
	const idStr		  stem = idStr( scene ) + "_panel";
	const idStr		  root = idStr( outputNamespace.assets ) + "/" + stem;
	const idStr		  name = idStr( outputNamespace.assets ) + "_" + stem;
	mapScriptRunner_t pose = { };
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.placedScale[ axis ] = 1.0f;
	}
	const placedMd3Export_t placed = { pose, assets, memory + PathMemory( owned ), work, output };
	if ( !ExportStaticMd3( base, "models/map_objects/imp_mine/ladyluck_gun.md3", stem, &owned, NULL, &placed ) ) {
		return false;
	}
	// Images and sounds are streamed one at a time (1 MiB per source).
	// Reserve another MiB for inflate, audio decode, paths and declarations.
	if ( memory + assets.MemoryBytes( ) + PathMemory( owned ) + 2u * 1024u * 1024u > bspSettings_t( ).memoryLimit ) {
		return false;
	}
	idStr			  sounds;
	idStr			  materials;
	const char *const cues[] = { "_on", "_fire" };
	for ( const char *suffix : cues ) {
		idList<idStr> members;
		members.Append( idStr( "sound/movers/objects/ladygun" ) + suffix );
		if ( !PanelAudio( assets, root, suffix, members, sounds, work, output, owned ) ) {
			return false;
		}
	}
	if ( !PanelImage( assets, root, "_crosshair", "gfx/2d/panel_crosshair.tga", "blend", "colored", materials, work,
					  output, owned ) ||
		 !PanelImage( assets, root, "_overlay", "gfx/hud/generic_target.tga", "blend", "colored", materials, work,
					  output, owned ) ||
		 !PanelMuzzle( assets, root, sounds, materials, work, output, owned ) ) {
		return false;
	}
	if ( outputNamespace.academy ) {
		if ( !PanelBoltJK3( assets, root, name, materials, work, output, owned ) ) {
			return false;
		}
	} else if ( !PanelImage( assets, root, "_health", "gfx/hud/ladyluck_health_frame.tga", "blend", "colored",
							 materials, work, output, owned ) ) {
		return false;
	}
	return PublishSceneMedia( "sound/" + name + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned );
}
