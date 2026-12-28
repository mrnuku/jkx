// Copyright (C) 2026 JKX
// RegisterDeclFolderWrapper skips subdirectories for sound shaders.
// Keep the shader identities and retail sample paths unchanged.
static idStr RunnerSoundBank( idStr root ) {
	root.Replace( "/", "_" );
	return "sound/" + root + ".sndshd";
}

static bool RunnerAudio( assetSet_t &assets, const idStr &name, const idStr *members, int count, bool multiplayer,
						 bool less, idStr &sounds, uint64_t &work, uint64_t &output, idList<idStr> &owned, bool loop ) {
	// SOUND_ATTENUATE is 0.0008 per unit after the full-volume distance.
	sounds += "sound/" + name + "\n{\n";
	sounds += RavenSoundRange( outputNamespace.academy, multiplayer, less, loop );
	if ( loop ) {
		sounds += "noRandomStart\n";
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
								uint64_t &output, idList<idStr> &owned, bool multiplayer = false );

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
