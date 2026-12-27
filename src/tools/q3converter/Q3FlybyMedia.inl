// Tie fighters and bombers share fighter_explosion2. The Academy release
// moved it into explosions/ without changing the stages. Keep the EFX
// crash sound distinct from the explicit TIEexplode death sample.
struct flybyMedia_t {
	assetSet_t	  &assets;
	uint64_t	  &work;
	uint64_t	  &output;
	idList<idStr> &owned;
	idStr		   root;
	idStr		   sounds;
	idStr		   materials;
	idStr		   effects;

	bool Image( const char *suffix, const char *member, bool alpha = false ) {
		return PanelImage( assets, root, suffix, member, alpha ? "blend" : "add", "vertexColor", materials, work,
						   output, owned );
	}

	bool Audio( const char *suffix, const char *member, bool loop = false ) {
		return TurretSound( assets, root + suffix, member, loop, sounds, work, output, owned );
	}

	// These BSE templates depend on the layout of the three retail EFX
	// graphs. Verify their references before interpreting the stages.
	bool Effect( const char *member, const char *const *references, int count ) {
		assetReference_t source;
		idList<byte>	 bytes;
		if ( !assets.Find( member, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
			 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
		bytes.Append( 0 );
		idLexer lex( LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS );
		if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
			return false;
		}
		idToken token;
		int		index = 0;
		while ( lex.ReadToken( &token ) ) {
			if ( token != "[" ) {
				continue;
			}
			idStr paths[ 4 ];
			int	  entries;
			if ( !ReadRavenList( lex, paths, 4, entries ) || !entries ) {
				return false;
			}
			for ( int i = 0; i < entries; ++i ) {
				if ( index >= count || paths[ i ].Icmp( references[ index ] ) ) {
					return false;
				}
				++index;
			}
		}
		return !lex.HadError( ) && index == count;
	}

	bool Publish( bool arenaSounds = false ) const {
		idStr soundFile = root;
		if ( arenaSounds ) {
			// Only the top-level sound folder registers declarations.
			// Keep the shader keys and WAV paths unchanged for network play.
			soundFile.Replace( "/", "_" );
		}
		return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output,
								  owned ) &&
			   ( sounds.IsEmpty( ) || PublishSceneMedia( "sound/" + soundFile + ".sndshd", sounds.c_str( ),
														 sounds.Length( ), output, owned ) ) &&
			   PublishSceneMedia( "effects/" + root + ".fx", effects.c_str( ), effects.Length( ), output, owned );
	}
};

static bool FlybyExplosion( flybyMedia_t &media, const char *base, const char *scene, const placedMd3Export_t &placed,
							bool breakSound ) {
	static const char *const sources[] = { "gfx/misc/steam",
										   "gfx/misc/steam2",
										   "gfx/misc/steam",
										   "gfx/misc/dotfill_a",
										   "sound/chars/atst/atst_crash1.mp3",
										   "gfx/misc/spark",
										   "gfx/misc/spark",
										   "gfx/misc/probechunk01",
										   "gfx/misc/probechunk02",
										   "gfx/misc/probechunk03",
										   "models/players/droids/probe_droid_bigleg.md3",
										   "models/players/droids/probe_droid_smleg.md3",
										   "gfx/misc/spark_group",
										   "gfx/misc/exp01_1",
										   "gfx/misc/exp01_2",
										   "gfx/misc/exp02_2",
										   "gfx/misc/exp02_3",
										   "gfx/damage/burnmark1",
										   "gfx/damage/burnmark4" };
	const char				*member =
		outputNamespace.academy ? "effects/explosions/fighter_explosion2.efx" : "effects/fighter_explosion2.efx";
	if ( !media.Effect( member, sources, sizeof( sources ) / sizeof( sources[ 0 ] ) ) ||
		 !media.Audio( "_crash", sources[ 4 ] ) ||
		 ( breakSound && !media.Audio( "_explode", "sound/weapons/tie_fighter/tieexplode.wav" ) ) ||
		 !media.Image( "_smoke", "gfx/misc/steam.jpg" ) || !media.Image( "_steam", "gfx/misc/steam2.jpg" ) ||
		 !media.Image( "_dust", "gfx/misc/dotfill_a.tga", true ) || !media.Image( "_spark", "gfx/misc/spark.jpg" ) ||
		 !media.Image( "_group", "gfx/misc/spark_group.jpg" ) ) {
		return false;
	}
	const idStr &root = media.root;
	idStr		&fx	  = media.effects;
	fx = "effect effects/" + root + "_break\n{\nsize 1600\nsound \"crash\" { soundShader \"sound/" + root +
		 "_crash\" }\n";
	// BSE assigns one material to each spawner. Distribute the authored
	// counts among the EFX material alternatives.
	for ( int i = 0; i < 2; ++i ) {
		fx += va( "spawner \"glow%d\" { count 3,4 start 0,0.15\nsprite { duration 1,1 blend add material \"%s_%s\"\n"
				  "start { position { box -40,-40,-40,20,40,40 } velocity { box 5,-5,-5,10,5,5 } rotate { box 0,1 } "
				  "size { line 50,50,90,90 } tint { line 1,0.9843,0.9412,1,1,0.502 } }\n"
				  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
				  "end { size { line 180,180,250,250 } tint { line 0.502,0.251,0.251,1,0.9843,0.9412 } fade { point 0 "
				  "} }\n}\n}\n",
				  i, root.c_str( ), i ? "steam" : "smoke" );
		const char *suffix	= i ? "_fire2" : "_fire1";
		const char *delayed = i ? "_burst2" : "_burst1";
		if ( !media.Image( suffix, idStr( sources[ 13 + i ] ) + ".jpg" ) ||
			 !media.Image( delayed, idStr( sources[ 15 + i ] ) + ".jpg" ) ) {
			return false;
		}
		fx +=
			va( "spawner \"fire%d\" { count %s\nsprite { duration 0.5,0.7 blend add material \"%s%s\"\n"
				"start { position { box -20,-20,-20,20,20,20 } velocity { box 5,-5,-5,10,5,5 } rotate { box 0,1 } size "
				"{ line 40,40,60,60 } }\n"
				"motion { size { envelope linear } fade { envelope linear } } end { size { line 100,100,125,125 } fade "
				"{ point 0 } }\n}\n}\n"
				"spawner \"burst%d\" { start 0.35,0.4 count 1,2\nsprite { duration 1,1.5 blend add material \"%s%s\"\n"
				"start { position { box -20,-20,-20,20,20,20 } velocity { box 5,-5,-5,10,5,5 } rotate { box 0,1 } size "
				"{ line 100,100,150,150 } }\n"
				"motion { size { envelope linear } fade { envelope linear } } end { size { line 250,250,300,300 } fade "
				"{ point 0 } }\n}\n}\n",
				i, i ? "1,2" : "1,1", root.c_str( ), suffix, i, root.c_str( ), delayed );
		const idStr leg = idStr( scene ) + ( i ? "_flyby_smleg" : "_flyby_bigleg" );
		if ( !ExportStaticMd3( base, sources[ 10 + i ], leg, &media.owned, NULL, &placed ) ) {
			return false;
		}
		fx += va( "spawner \"leg%d\" { count %s\nmodel { duration 1,3 material \"textures/%s/%s_md3_0/material\" "
				  "model \"models/%s/%s.lwo\" gravity -0.005,0.006 impact { bounce 0.15 }\n"
				  "start { offset { box -10,0,0,10,0,0 } velocity { box -300,-190,-190,350,190,190 } "
				  "size { point 1,1,1 } rotate { box 0,0,0,1,1,1 } }\n"
				  "motion { rotate { envelope linear } } end { rotate { box 0,0,0,0.25,0.25,0.25 relative } }\n}\n}\n",
				  i, i ? "0,1" : "1,1", outputNamespace.assets, leg.c_str( ), outputNamespace.assets, leg.c_str( ) );
	}
	fx +=
		"spawner \"smoke\" { count 4,5 start 0,0.15\nsprite { duration 2,4 blend add gravity -0.023,0.023 material \"" +
		root +
		"_smoke\"\nstart { position { box 0,-25,-25,20,25,25 } velocity { box 0,-20,-20,10,20,20 } acceleration { box "
		"-4,-8,-8,4,8,8 } "
		"rotate { box 0,1 } tint { line 0.2667,0.2667,0.2667,0.5843,0.5843,0.5843 } size { line 15,15,20,20 } }\n"
		"motion { size { envelope linear } tint { envelope linear } fade { envelope linear } } "
		"end { size { line 80,80,160,160 } tint { point 0.502,0.502,0.502 } fade { point 0 } }\n}\n}\n"
		"spawner \"dust\" { count 1,3 start 0.15,0.25\nsprite { duration 1.5,2 gravity 0.019,0.028 material \"" +
		root +
		"_dust\"\nstart { position { box -20,-10,-10,5,10,10 } velocity { box 20,-20,-20,40,20,20 } acceleration { box "
		"-5,-5,-5,5,5,5 } "
		"rotate { box 0,1 } tint { line 1,1,0.4353,0.9922,0.5882,0.2902 } size { line 20,20,30,30 } }\n"
		"motion { size { envelope linear } fade { envelope linear } } end { size { line 90,90,150,150 } fade { point 0 "
		"} }\n}\n}\n";
	for ( int i = 0; i < 2; ++i ) {
		fx += va(
			"spawner \"sparks%d\" { start %s count %s\nline { duration %s blend add gravity %s material \"%s_spark\"\n"
			"start { position { sphere -45,-45,-45,45,45,45 surface } velocity { sphere %s surface } length { line %s "
			"} size { line %s } }\n"
			"motion { length { envelope linear } fade { envelope linear } } end { length { line %s } fade { point %s } "
			"}\n}\n}\n",
			i, i ? "0.35,0.4" : "0,0", i ? "15,17" : "8,12", i ? "0.8,1" : "0.6,0.8",
			i ? "-0.009,0.009" : "0.002,0.033", root.c_str( ),
			i ? "-175,-175,-175,175,175,175" : "-250,-250,-250,250,250,250", i ? "10,0,0,15,0,0" : "15,0,0,20,0,0",
			i ? "2,4" : "2,3", i ? "15,0,0,20,0,0" : "30,0,0,40,0,0", i ? "0" : "0.25" );
	}
	for ( int i = 0; i < 3; ++i ) {
		const idStr suffix = va( "_chunk%d", i );
		if ( !media.Image( suffix, idStr( sources[ 7 + i ] ) + ".tga", true ) ) {
			return false;
		}
		fx += va( "spawner \"chunk%d\" { count %s\nsprite { duration 2,2.3 gravity 0.281,0.469 material \"%s%s\"\n"
				  "start { position { sphere -40,-40,-40,40,40,40 surface } velocity { sphere "
				  "-325,-325,-325,325,325,325 surface } "
				  "rotate { box 0,1 } size { line 10,10,20,20 } }\n"
				  "motion { fade { envelope linear } rotate { envelope linear } } end { fade { point 0.3 } rotate { "
				  "box 0.16,0.38 relative } }\n}\n}\n",
				  i, i ? "3,4" : "2,4", root.c_str( ), suffix.c_str( ) );
	}
	fx += "spawner \"group\" { start 0.35,0.4 count 12,15\nsprite { duration 0.8,1 blend add gravity 0.005,0.033 "
		  "material \"" +
		  root +
		  "_group\"\nstart { position { sphere -45,-45,-45,45,45,45 surface } velocity { sphere "
		  "-150,-150,-150,150,150,150 surface } "
		  "rotate { box 0,1 } size { line 20,20,30,30 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } } end { size { line 15,15,18,18 } fade { point 0 "
		  "} }\n}\n}\n";
	// Both marks.shader files resolve burnmark4 to burnmark3.tga.
	for ( int i = 0; i < 2; ++i ) {
		const idStr mark = root + ( i ? "_burn4" : "_burn1" );
		idStr		path = "textures/" + mark + ".tga";
		if ( !BindSceneImage( media.assets, i ? "gfx/damage/burnmark3.tga" : "gfx/damage/burnmark1.tga", path,
							  media.work, media.output, media.owned ) ) {
			return false;
		}
		media.materials += mark + "\n{\ntranslucent\nnoShadows\ntwoSided\npolygonOffset\n{\nblend blend\nmap " + path +
						   "\nclamp\nvertexColor\n}\n}\n";
		fx += va( "decal \"burn%d\" { count %s decal { material \"%s\" start { size { point 60,60 } } } }\n", i,
				  i ? "0,1" : "1,1", mark.c_str( ) );
	}
	fx += "}\n";
	return true;
}

static bool BomberEffects( flybyMedia_t &media ) {
	static const char *const falling[]	 = { "sun2", "sun2" };
	static const char *const explosion[] = { "gfx/effects/whiteFlare", "gfx/effects/gcircle",
											 "gfx/effects/mring1",	   "gfx/effects/gcircle",
											 "gfx/effects/gcircle",	   "sound/weapons/concussion/explosion.wav" };
	// gfx.shader resolves the falling bomb's sun2 alias to gfx/misc/sun.
	if ( !media.Effect( "effects/ships/tiebomber_bomb_falling.efx", falling, 2 ) ||
		 !media.Effect( "effects/ships/tiebomber_explosion2.efx", explosion, 6 ) ||
		 !media.Image( "_sun", "gfx/misc/sun.jpg" ) || !media.Image( "_flare", "gfx/effects/whiteflare.jpg" ) ||
		 !media.Image( "_circle", "gfx/effects/gcircle.tga" ) || !media.Image( "_ring", "gfx/effects/mring1.jpg" ) ) {
		return false;
	}
	const idStr &root = media.root;
	idStr		&fx	  = media.effects;
	fx += "effect effects/" + root +
		  "_falling\n{\nsize 256\n"
		  "emitter \"fall\" { count 50,50 duration 0.5,0.5\nsprite { duration 0.5,0.5 blend add material \"" +
		  root +
		  "_sun\"\nstart { velocity { point 100,0,200 } acceleration { point 0,0,-100 } rotate { box 0,1 } "
		  "tint { line 0.02353,0,0.4667,0.03922,0,0.749 } size { point 16,16 } }\n"
		  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } } "
		  "end { tint { line 0.3098,0.549,1,0.2902,0.1686,1 } fade { point 0 } size { point 3,3 } }\n}\n}\n"
		  "spawner \"core\" { count 1,1\nsprite { duration 0.5,0.5 blend add material \"" +
		  root +
		  "_sun\"\nstart { rotate { box 0,1 } size { point 20,20 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } } end { size { point 30,30 } fade { point 0.3 } "
		  "}\n}\n}\n}\n";
	fx += "effect effects/" + root +
		  "_bomb\n{\nsize 720\n"
		  "spawner \"flare\" { count 3,4\nsprite { duration 1.3,1.5 blend add material \"" +
		  root +
		  "_flare\"\nstart { rotate { box 0,1 } tint { line 0,0,1,0.749,0.7922,1 } size { line 175,175,200,200 } }\n"
		  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } } "
		  "end { tint { point 0,0,0.6275 } size { line 4,4,6,6 } fade { point 0 } }\n}\n}\n"
		  "spawner \"ring\" { count 1,3 start 0,0.2\nsprite { duration 0.6,0.6 blend add material \"" +
		  root +
		  "_ring\"\nstart { size { point 1,1 } tint { point 0.4588,0.1686,1 } fade { line 0.6,1 } }\n"
		  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } } "
		  "end { tint { point 0,0,0.6275 } size { line 260,260,280,280 } fade { point 0 } }\n}\n}\n";
	for ( int i = 0; i < 3; ++i ) {
		fx += va( "spawner \"shell%d\" { count 1,1 start %s\nsprite { duration %s blend add material \"%s_circle\"\n"
				  "start { size { %s } tint { point %s } fade { point %s } }\n"
				  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
				  "end { tint { point %s } size { %s } fade { point 0 } }\n}\n}\n",
				  i, i == 1 ? "0.075,0.075" : "0.05,0.05",
				  i == 0   ? "0.35,0.35"
				  : i == 1 ? "0.9,1"
						   : "0.5,0.5",
				  root.c_str( ), i == 2 ? "line 110,110,120,120" : "point 1,1", i == 1 ? "0.4745,0.6588,1" : "0,0,1",
				  i == 1 ? "1" : "0.9", i == 1 ? "0.4745,0.6588,1" : "0.749,0.7922,1",
				  i == 0   ? "line 110,110,130,130"
				  : i == 1 ? "line 300,300,330,330"
						   : "point 1,1" );
	}
	fx += "shake \"shock\" { duration 0.15,0.2 ravenShake ( 4 9 10 10 ) }\n";
	// Both bomber graphs distribute two sounds over the half-open 0..300 ms interval.
	const idStr sample = explosion[ 5 ];
	for ( int i = 0; i < 2; ++i ) {
		const idStr shader = root + ( i ? "_concussion_echo" : "_concussion" );
		if ( !RunnerAudio( media.assets, shader, &sample, 1, false, false, media.sounds, media.work, media.output,
						   media.owned ) ) {
			return false;
		}
		const double start = RunnerVoiceDelay( 0, 300, i, 2 ) * 0.001;
		fx += va( "sound \"%s\" { ravenBurst count 1,1 start %g,%g soundShader \"sound/%s\"\n}\n",
				  i ? "echo" : "impact", start, start, shader.c_str( ) );
	}
	fx += "}\n";
	return true;
}

static bool FlybyAttackMedia( flybyMedia_t &media, const idStr &name, idStr &def ) {
	// Outcast's automatic fire is WP_BLASTER. Only Academy's use callback
	// fires a pair of green WP_TIE_FIGHTER bolts. It has no impact EFX.
	if ( outputNamespace.academy ) {
		const idStr profile = name + "_pair";
		if ( !PanelBoltJK3( media.assets, media.root + "_pair", profile, media.materials, media.work, media.output,
							media.owned ) ) {
			return false;
		}
		def += "\"def_projectile_pair\" \"" + name + "_shot\"\n}\nentityDef " + name +
			   "_shot\n{\n\"inherit\" \"flyby_shot\"\n\"def_bolt\" \"" + profile +
			   "_bolt\"\n\"fx_impact\" \"\"\n\"velocity\" \"3000 0 0\"\n";
		return true;
	}
	for ( int i = 1; i <= 8; ++i ) {
		const idStr key	   = i <= 5 ? va( "pass%d", i ) : va( "fire%d", i - 5 );
		const idStr suffix = "_" + key;
		const idStr sample = i <= 5 ? va( "tiepass%d", i ) : i == 6 ? "tie_fire" : va( "tie_fire%d", i - 5 );
		if ( !media.Audio( suffix, "sound/weapons/tie_fighter/" + sample + ".wav" ) ) {
			return false;
		}
		def += "\"snd_" + key + "\" \"sound/" + media.root + suffix + "\"\n";
	}
	def += "\"def_projectile\" \"" + name + "_shot\"\n}\nentityDef " + name +
		   "_shot\n{\n\"inherit\" \"flyby_shot\"\n\"def_bolt\" \"bolt_e11\"\n\"fx_impact\" "
		   "\"effects/blaster_wall_sparks\"\n";
	return true;
}

static bool ExportMeleeImpacts( flybyMedia_t &media, bool punch ) {
	idList<idStr> samples;
	if ( !media.Image( "/steam", "gfx/misc/steam.jpg" ) ||
		 !BuildObjectImpactEffects( media.assets, media.root, media.effects, media.materials, samples, media.work,
									punch ) ) {
		return false;
	}
	const idStr shader = "sound/" + media.root + ( punch ? "/punch" : "/kick" );
	media.sounds += shader + "\n{\n";
	for ( int i = 0; i < samples.Num( ); ++i ) {
		assetReference_t source;
		const idStr		 path = punch ? outputNamespace.Assets( "sound" ) + va( "weapons/melee/punch%d.wav", i + 1 )
									  : shader + va( "%d.wav", i + 1 );
		if ( !ResolveIcarusSound( media.assets, samples[ i ], source ) ||
			 !ExportResolvedSound( media.assets, source, path, 1024u * 1024u, &media.output, &media.work ) ) {
			return false;
		}
		media.owned.Append( path );
		media.sounds += path + "\n";
	}
	media.sounds += "}\n";
	return media.Publish( punch );
}

static bool ExportPunchImpacts( assetSet_t &assets ) {
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 8u * 1024u * 1024u;
	idList<idStr> owned;
	flybyMedia_t  media = { assets, work, output, owned, idStr( outputNamespace.assets ) + "/melee", "", "", "" };
	if ( !ExportMeleeImpacts( media, true ) ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		return false;
	}
	return true;
}

static bool ExportObjectImpacts( const char *scene, assetSet_t &assets, uint64_t &work, uint64_t &output,
								 idList<idStr> &owned, idStr &root, bool &hurt ) {
	root			   = idStr( outputNamespace.assets ) + "/" + scene + "_objects";
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( !media.Audio( "/hit", "sound/movers/objects/objecthit.wav" ) ||
		 !media.Audio( "/break", "sound/movers/objects/objectbreak.wav" ) ) {
		return false;
	}
	if ( !outputNamespace.academy ) {
		// Outcast asks for objectHurt on damageable hits, but ships no sample.
		assetReference_t optional;
		hurt = assets.Find( "sound/movers/objects/objecthurt.wav", optional );
		if ( hurt && !media.Audio( "/hurt", "sound/movers/objects/objecthurt.wav" ) ) {
			return false;
		}
		return PublishSceneMedia( "sound/" + root + ".sndshd", media.sounds.c_str( ), media.sounds.Length( ), output,
								  owned );
	}
	return media.Audio( "/heavy", "sound/movers/objects/objecthitheavy.wav" ) && ExportMeleeImpacts( media, false );
}

static bool ExportFlybyMedia( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							  uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned,
							  campaignRunners_t &campaign ) {
	bool escort	 = false;
	bool fighter = false;
	bool bomber	 = false;
	bool train	 = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const flybyKind_t kind = FlybyKind( entities, i, outputNamespace.academy );
		escort |= kind == FLYBY_ESCORT;
		fighter |= kind == FLYBY_FIGHTER;
		bomber |= kind == FLYBY_BOMBER;
	}
	bool impacts = bomber;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		impacts |= runner.throwGravity || runner.throwTarget[ 0 ];
		train |= runner.brushTrain && FighterTrain( entities, runner.sourceEntity );
	}
	if ( impacts &&
		 !ExportObjectImpacts( scene, assets, work, output, owned, campaign.objectImpactRoot, campaign.objectHurt ) ) {
		common->Warning( "jkxQ3Convert: could not bind object impacts in '%s'", scene );
		return false;
	}
	if ( !fighter && !bomber && !train && !escort ) {
		return true;
	}
	mapScriptRunner_t pose = { };
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.placedScale[ axis ] = 1;
	}
	if ( escort ) {
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		const idStr				stem   = idStr( scene ) + "_escort";
		if ( !ExportStaticMd3( base, "models/map_objects/ships/x_wing.md3", stem, &owned, NULL, &placed ) ) {
			return false;
		}
		if ( !fighter && !bomber && !train ) {
			return true;
		}
	}
	const idStr				root   = idStr( outputNamespace.assets ) + "/" + scene + "_flyby";
	flybyMedia_t			media  = { assets, work, output, owned, root, "", "", "" };
	const placedMd3Export_t debris = { pose, assets, held + PathMemory( owned ), work, output };
	const bool				flyby  = fighter || bomber;
	// Academy's destructive fighter and bomber set EF_LESS_ATTEN on
	// their engine loop. The attack and destruction cues stay separate.
	const idStr loop = "sound/vehicles/tie-bomber/loop.wav";
	if ( !FlybyExplosion( media, base, scene, debris, flyby ) ||
		 ( outputNamespace.academy && flyby &&
		   !RunnerAudio( assets, root + "_loop", &loop, 1, false, true, media.sounds, work, output, owned, true ) ) ||
		 ( bomber && !BomberEffects( media ) ) ) {
		common->Warning( "jkxQ3Convert: could not bind flyby effects in '%s'", scene );
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( i ? !bomber : !( fighter || train ) ) {
			continue;
		}
		const char *member = i ? "models/map_objects/ships/tie_bomber.md3" : "models/map_objects/ships/tie_fighter.md3";
		const idStr stem   = idStr( scene ) + ( i ? "_bomber" : "_fighter" );
		const idStr name   = idStr( outputNamespace.assets ) + "_" + stem;
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		if ( !ExportStaticMd3( base, member, stem, &owned, NULL, &placed ) ) {
			return false;
		}
		idStr def =
			"entityDef " + name + "_binding\n{\n\"model\" \"" + outputNamespace.Assets( "models" ) + stem + ".lwo\"\n";
		// func_train_die plays the shared explosion graph, without the
		// breakable ship's separate sound, looping engine or attack assets.
		if ( i || fighter ) {
			def += "\"snd_break\" \"sound/" + root + "_explode\"\n";
		}
		def += "\"fx_break\" \"effects/" + root + "_break\"\n";
		if ( outputNamespace.academy && ( i || fighter ) ) {
			def += "\"snd_loop\" \"sound/" + root + "_loop\"\n";
		}
		if ( i ) {
			def += "\"fx_bomb_falling\" \"effects/" + root + "_falling\"\n\"fx_bomb_explode\" \"effects/" + root +
				   "_bomb\"\n";
		} else if ( fighter && !FlybyAttackMedia( media, name, def ) ) {
			return false;
		}
		def += "}\n";
		if ( !PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) ) {
			return false;
		}
	}
	// Native sound declarations are only discovered directly under sound/.
	return media.Publish( true );
}
