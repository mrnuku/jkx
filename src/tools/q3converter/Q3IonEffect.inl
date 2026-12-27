// RegisterDeclFolderWrapper skips subdirectories for sound shaders.
// Keep the shader identities and retail sample paths unchanged.
static idStr RunnerSoundBank( idStr root ) {
	root.Replace( "/", "_" );
	return "sound/" + root + ".sndshd";
}

static bool RunnerAudio( assetSet_t &assets, const idStr &name, const idStr *members, int count, bool multiplayer,
						 bool less, idStr &sounds, uint64_t &work, uint64_t &output, idList<idStr> &owned,
						 bool loop = false ) {
	const int full = RunnerFullVolume( outputNamespace.academy, multiplayer, less );
	// SOUND_ATTENUATE is 0.0008 per unit after the full-volume distance.
	sounds += "sound/" + name + "\n{\n";
	if ( loop ) {
		sounds += RavenLoopSound( outputNamespace.academy, multiplayer, less ) + "noRandomStart\n";
	} else {
		sounds += va( "minDistance %d\nmaxDistance %d\n", full, RavenSilentDistance( full ) );
	}
	for ( int i = 0; i < count; ++i ) {
		assetReference_t source;
		idStr			 sample;
		if ( !ResolveIcarusSound( assets, members[ i ], source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		sounds += sample + "\n";
	}
	sounds += "}\n";
	return true;
}

// Both campaigns ship the same ion_cannon and ion_cannon_explosion
// templates. Bind their authored dependencies to the corresponding BSE
// stages, keeping the two simultaneous death sounds separate.
static bool IonExplosionMedia( assetSet_t &assets, idList<idStr> &sounds, uint64_t &work ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( "effects/env/ion_cannon_explosion.efx", source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	idLexer lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	static const char *const shaders[] = {
		"gfx/exp/rocket_explosion", "gfx/exp/explosion1",		"gfx/misc/steam",	 "gfx/misc/dotfill_a",
		"gfx/damage/burnmark4",		"gfx/exp/rocket_explosion", "gfx/exp/explosion1" };
	int		index = 0;
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( !token.Icmp( "sounds" ) ) {
			if ( sounds.Num( ) >= 2 || !lex.ExpectTokenString( "[" ) || !lex.ReadToken( &token ) ||
				 !lex.ExpectTokenString( "]" ) ) {
				return false;
			}
			sounds.Append( token );
		} else if ( !token.Icmp( "shaders" ) || !token.Icmp( "shader" ) ) {
			if ( !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			while ( lex.ReadToken( &token ) && token != "]" ) {
				if ( index >= int( sizeof( shaders ) / sizeof( shaders[ 0 ] ) ) || token.Icmp( shaders[ index ] ) ) {
					return false;
				}
				++index;
			}
			if ( token != "]" ) {
				return false;
			}
		}
	}
	return !lex.HadError( ) && sounds.Num( ) == 2 && index == int( sizeof( shaders ) / sizeof( shaders[ 0 ] ) );
}

static bool IonFireEffect( assetSet_t &assets, const idStr &root, idStr &sounds, idStr &materials, uint64_t &work,
						   uint64_t &output, idList<idStr> &owned, const char *suffix = "_fire",
						   bool multiplayer = false ) {
	idList<idStr> shaders;
	idList<idStr> samples;
	if ( !PanelEffectMedia( assets, "effects/env/ion_cannon.efx", shaders, samples, work ) || shaders.Num( ) != 3 ||
		 samples.Num( ) != 3 ||
		 !RunnerAudio( assets, root + "_fire", samples.Ptr( ), 3, multiplayer, true, sounds, work, output, owned ) ||
		 !PanelImage( assets, root, "_tail", shaders[ 0 ] + ".tga", "blend", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_front", shaders[ 1 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_side", shaders[ 2 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ) {
		return false;
	}
	idStr fx = "effect effects/" + root + suffix + "\n{\nsize 1200\n";
	fx += "spawner \"tail\" { count 1,1\nline { duration 1,1 material \"" + root +
		  "_tail\"\n"
		  "start { velocity { point 2000,0,0 } acceleration { point -2000,0,0 } "
		  "length { point -100,0,0 } size { point 16 } }\n"
		  "motion { size { envelope linear } length { envelope linear } }\n"
		  "end { length { point -2.5,0,0 } size { point 0.5 } }\n}\n}\n";
	fx += "spawner \"front\" { count 3,5\nsprite { duration 0.075,0.15 blend add material \"" + root +
		  "_front\"\n"
		  "start { position { box -8,-8,-8,8,8,8 } velocity { box -8,-8,-8,8,8,8 } "
		  "rotate { box 0,1 } size { line 20,20,30,30 } fade { point 1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 40,40,70,70 } fade { point 0 } }\n}\n}\n";
	fx += "spawner \"side\" { count 2,3\nline { duration 0.075,0.15 blend add material \"" + root +
		  "_side\"\n"
		  "start { position { box -50,-3,-3,-40,3,3 } length { line 140,0,0,210,0,0 } "
		  "size { line 15,25 } fade { point 1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 40,60 } fade { point 0 } }\n}\n}\n"
		  "light \"flash\" { light { duration 0.04,0.04 material \"lights/defaultPointLight\"\n"
		  "start { size { point 300,300,300 } tint { point 0.8,0.3,0.3 } } } }\n"
		  "shake \"kick\" { duration 0.5,0.8 ravenShake ( 1.5 1.5 1400 1400 ) }\n"
		  "sound \"shot\" { ravenBurst soundShader \"sound/" +
		  root + "_fire\" }\n}\n";
	return PublishSceneMedia( "effects/" + root + suffix + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool IonExplosionEffect( assetSet_t &assets, const idStr &root, idStr &sounds, idStr &materials, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	idList<idStr> samples;
	if ( !IonExplosionMedia( assets, samples, work ) ||
		 !RunnerAudio( assets, root + "_boom2", &samples[ 1 ], 1, false, false, sounds, work, output, owned ) ) {
		return false;
	}
	samples.SetNum( 1 );
	if ( !RunnerAudio( assets, root + "_boom", samples.Ptr( ), 1, false, true, sounds, work, output, owned ) ||
		 !PanelImage( assets, root, "_steam", "gfx/misc/steam.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_dust", "gfx/misc/dotfill_a.tga", "blend", "vertexColor", materials, work, output,
					  owned ) ) {
		return false;
	}
	// marks.shader maps burnmark4 to the burnmark3 image in both releases.
	idStr burn = "textures/" + root + "_burn.tga";
	if ( !BindSceneImage( assets, "gfx/damage/burnmark3.tga", burn, work, output, owned ) ) {
		return false;
	}
	materials += root +
				 "_burn\n{\ntranslucent\nnoShadows\ntwoSided\npolygonOffset\n"
				 "{\nblend blend\nmap " +
				 burn + "\nclamp\nvertexColor\n}\n}\n";
	idStr fx = "effect effects/" + root + "_explode\n{\nsize 800\n";
	// BSE chooses a material per spawner. Split the two EFX alternatives
	// across the 35 outer bursts and the two large central sprites.
	for ( int i = 0; i < 2; ++i ) {
		const idStr material = root + ( i ? "_exp1" : "_rocket" );
		const int	fps		 = i ? 7 : 6;
		materials += material + "\n{\nnoShadows\ntranslucent\ntwoSided\n";
		for ( int frame = 0; frame < 7; ++frame ) {
			const idStr source = va( "gfx/exp/%s_%d.jpg", i ? "exp1" : "rocket", frame + 1 );
			idStr		path   = "textures/" + material + va( "_%d.jpg", frame );
			if ( !BindSceneImage( assets, source, path, work, output, owned ) ) {
				return false;
			}
			materials +=
				va( "{\nif ( ( time * %d ) %% 7 >= %d ) && ( ( time * %d ) %% 7 < %d )\n", fps, frame, fps, frame + 1 );
			materials += "blend add\nmap " + path + "\nclamp\nvertexColor\n}\n";
		}
		materials += "}\n";
		fx +=
			va( "spawner \"glow%d\" { start 0,1.5 count %d,%d\nsprite { duration 1.15,1.15 blend add material \"%s\"\n"
				"start { position { sphere -70,-120,-120,180,120,120 surface } velocity { box 5,-20,-20,10,20,20 } "
				"rotate { box 0,1 } size { line 32,32,64,64 } fade { point 1 } }\n"
				"motion { size { envelope linear } fade { envelope linear } }\n"
				"end { size { line 180,180,240,240 } fade { point 0 } }\n}\n}\n",
				i, 18 - i, 18 - i, material.c_str( ) );
		fx += va( "spawner \"core%d\" { start 0,0.35 count 1,1\nsprite { duration 1.15,1.15 blend add material \"%s\"\n"
				  "start { position { box 60,-10,-10,80,10,10 } velocity { box 5,-20,-20,10,20,20 } "
				  "rotate { box 0,1 } size { line 575,575,600,600 } fade { point 1 } }\n"
				  "motion { size { envelope linear } fade { envelope linear } }\n"
				  "end { size { point 150,150 } fade { point 0 } }\n}\n}\n",
				  i, material.c_str( ) );
	}
	fx += "spawner \"steam\" { start 1.3,1.5 count 8,8\nsprite { duration 1.8,2.5 blend add material \"" + root +
		  "_steam\"\n"
		  "start { position { box 0,-100,-100,120,100,100 } velocity { box 0,-20,-20,10,20,20 } "
		  "acceleration { box -4,-8,7,4,8,68 } tint { line 0.8784,0.8275,0.7373,0.8706,0.8784,0.6941 } "
		  "rotate { box 0,1 } size { line 20,20,40,40 } fade { point 1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 145,145,160,160 } fade { point 0 } }\n}\n}\n";
	fx += "spawner \"dust\" { start 0.35,0.5 count 9,10\nsprite { duration 0.9,1.4 material \"" + root +
		  "_dust\"\n"
		  "start { position { box 20,-120,-120,200,120,120 } velocity { box 20,-40,-40,40,40,40 } "
		  "acceleration { box -5,-5,-55,5,5,-25 } tint { line 0.9451,0.6549,0.4392,0.9882,0.7255,0.1804 } "
		  "rotate { box -0.5,0.5 } size { line 10,10,40,40 } fade { point 1 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 120,120,200,200 } fade { point 0 } }\n}\n}\n"
		  "light \"flash\" { light { duration 0.95,0.95 material \"lights/defaultPointLight\"\n"
		  "start { size { point 350,350,350 } } motion { size { envelope linear } } "
		  "end { size { point 100,100,100 } } } }\n"
		  "shake \"shock\" { duration 0.5,0.8 ravenShake ( 1 2 300 400 ) }\n"
		  "sound \"boom\" { ravenBurst soundShader \"sound/" +
		  root +
		  "_boom\" }\n"
		  "sound \"boom2\" { ravenBurst soundShader \"sound/" +
		  root +
		  "_boom2\" }\n"
		  "decal \"burn\" { decal { material \"" +
		  root + "_burn\" start { size { line 120,120,200,200 } } } }\n}\n";
	return PublishSceneMedia( "effects/" + root + "_explode.fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportIonEffect( assetSet_t &assets, const idStr &root, idStr &def, uint64_t &work, uint64_t &output,
							 idList<idStr> &owned ) {
	idStr sounds;
	idStr materials;
	if ( !IonFireEffect( assets, root, sounds, materials, work, output, owned ) ||
		 !IonExplosionEffect( assets, root, sounds, materials, work, output, owned ) ||
		 !PublishSceneMedia( "materials/" + root + "_effects.mtr", materials.c_str( ), materials.Length( ), output,
							 owned ) ||
		 !PublishSceneMedia( RunnerSoundBank( root + "_effects" ), sounds.c_str( ), sounds.Length( ), output,
							 owned ) ) {
		common->Warning( "jkxQ3Convert: could not bind ion cannon effects for '%s'", root.c_str( ) );
		return false;
	}
	def += "\"fx_ion_fire\" \"effects/" + root + "_fire.fx\"\n\"fx_ion_explode\" \"effects/" + root + "_explode.fx\"\n";
	return true;
}
