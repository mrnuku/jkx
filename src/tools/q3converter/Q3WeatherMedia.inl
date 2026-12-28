// Copyright (C) 2026 JKX
// Outcast CRainSystem derives alpha from the red channel, retaining the
// original RGB. A makeAlpha stage would lose the color gradient.
static bool ExportRainOutcast( assetSet_t &assets, const idStr &name, idStr &materials, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( "gfx/world/rain.jpg", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	imageDecodeSettings_t limits;
	limits.memoryLimit		= 1024u * 1024u;
	limits.maximumDimension = 256;
	limits.maximumPixels	= 256u * 256u;
	limits.maximumWork		= work;
	imageDecodeDiagnostic_t diagnostic;
	idList<byte>			pixels;
	int						width;
	int						height;
	if ( !R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) ||
		 diagnostic.work + uint64_t( width ) * height > work || pixels.Num( ) != width * height * 4 ) {
		return false;
	}
	work -= diagnostic.work + uint64_t( width ) * height;
	bytes.SetNum( pixels.Num( ) + 18 );
	memset( bytes.Ptr( ), 0, 18 );
	bytes[ 2 ]	= 2;
	bytes[ 12 ] = byte( width );
	bytes[ 13 ] = byte( width >> 8 );
	bytes[ 14 ] = byte( height );
	bytes[ 15 ] = byte( height >> 8 );
	bytes[ 16 ] = 32;
	bytes[ 17 ] = 40;
	for ( int i = 0; i < pixels.Num( ); i += 4 ) {
		bytes[ i + 18 ] = pixels[ i + 2 ];
		bytes[ i + 19 ] = pixels[ i + 1 ];
		bytes[ i + 20 ] = pixels[ i ];
		bytes[ i + 21 ] = pixels[ i ];
	}
	const idStr texture = "textures/" + name + ".tga";
	if ( !PublishSceneMedia( texture, bytes.Ptr( ), bytes.Num( ), output, owned ) ) {
		return false;
	}
	materials += name + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend blend\nnearest\nclamp\nmap " + texture +
				 "\nvertexColor\n}\n}\n";
	return true;
}

static bool ExportCloudLayer( assetSet_t &assets, const idStr &root, idStr *names, idStr &materials, uint64_t &work,
							  uint64_t &output, idList<idStr> &owned ) {
	// Both gfx2.shader files reference bhaze. Stock Academy ships the
	// shader pair without the image. Never borrow another game's cloud.
	assetReference_t source;
	if ( !assets.Find( "gfx/world/bhaze.jpg", source ) && !assets.Find( "gfx/world/bhaze.tga", source ) ) {
		common->Warning( "jkxQ3Convert: fx_cloudlayer cannot bind gfx/world/haze or haze2: gfx/world/bhaze missing" );
		return true;
	}
	idStr texture = "textures/" + root + "_haze" + ( idStr::CheckExtension( source.name, ".jpg" ) ? ".jpg" : ".tga" );
	if ( !BindSceneImage( assets, source.name, texture, work, output, owned ) ) {
		return false;
	}
	for ( int i = WEATHER_HAZE; i <= WEATHER_HAZE2; ++i ) {
		const bool alt = i == WEATHER_HAZE2;
		names[ i ]	   = root + ( alt ? "_haze2" : "_haze" );
		materials +=
			names[ i ] + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend add\nmap " + texture + "\nvertexColor\n";
		// gfx2.shader scales, then scrolls. Native stages postmultiply
		// texture matrices, so emit the scroll first to keep its full rate.
		materials +=
			alt ? "scroll time * 0.08,time * 0.09\nscale 0.008,0.007\n" : "scroll time * 0.1,0\nscale 0.006,0.004\n";
		materials += "}\n}\n";
	}
	return true;
}

static bool StormTemplate( assetSet_t &assets, const char *member, const char *const *expected, int count,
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
	int		index = 0;
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token.Icmp( "shaders" ) && token.Icmp( "impactfx" ) ) {
			continue;
		}
		if ( index >= count || !lex.ExpectTokenString( "[" ) || !lex.ReadToken( &token ) ||
			 token.Icmp( expected[ index ] ) || !lex.ExpectTokenString( "]" ) ) {
			return false;
		}
		++index;
	}
	return !lex.HadError( ) && index == count;
}

static bool StormTemplates( assetSet_t &assets, uint64_t &work ) {
	const char *const strike[] = { "gfx/misc/blueLine", "env/small_explode" };
	if ( !StormTemplate( assets, "effects/env/huge_lightning.efx", strike, 2, work ) ) {
		common->Warning( "jkxQ3Convert: missing or unsupported effects/env/huge_lightning.efx template" );
		return false;
	}
	return true;
}

static bool ExportBurstFrames( assetSet_t &assets, const idStr &burst, int set, idStr &materials, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	const int rate = set == 1 ? 7 : 6;
	materials += burst + "\n{\nnoShadows\ntranslucent\ntwoSided\n";
	for ( int i = 0; i < 7; ++i ) {
		idStr path = "textures/" + burst + va( "_%d.jpg", i );
		if ( !BindSceneImage( assets, va( "gfx/exp/exp%d_%d.jpg", set, i + 1 ), path, work, output, owned ) ) {
			return false;
		}
		// Explosion 1 and 3 blend adjacent one-shot frames at 7 and 6 Hz.
		// ClientEffect supplies the start time in seconds through parm4.
		if ( i ) {
			materials += va( "{\nif ( ( time - parm4 ) * %d >= %d ) && ( ( time - parm4 ) * %d < %d )\n"
							 "rgb ( time - parm4 ) * %d - %d\n",
							 rate, i - 1, rate, i, rate, i - 1 );
			materials += "blend add\nmap " + path + "\nclamp\n}\n";
		}
		materials += va( "{\nif ( ( time - parm4 ) * %d >= %d ) && ( ( time - parm4 ) * %d < %d )\n"
						 "rgb %d - ( time - parm4 ) * %d\n",
						 rate, i, rate, i + 1, i + 1, rate );
		materials += "blend add\nmap " + path + "\nclamp\n}\n";
	}
	materials += "}\n";
	return true;
}

static bool ExportLightningGraph( assetSet_t &assets, const idStr &root, idStr *names, idStr &materials, uint64_t &work,
								  uint64_t &output, idList<idStr> &owned, bool multiplayer ) {
	const char *const impact[] = { "gfx/exp/explosion1", "gfx/misc/steam", "gfx/misc/spark", "gfx/misc/spark" };
	runnerStage_t stages[ 6 ];
	int count = 0;
	if ( !ReadRunnerGraph( assets, "effects/env/small_explode.efx", stages, count, work, true ) || count != 4 ) {
		common->Warning( "jkxQ3Convert: missing or unsupported effects/env/small_explode.efx template" );
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( stages[ i ].refCount != 1 || stages[ i ].refs[ 0 ].Icmp( impact[ i ] ) ) {
			common->Warning( "jkxQ3Convert: unexpected effects/env/small_explode.efx stage %d", i );
			return false;
		}
	}
	if ( !PanelImage( assets, root, "_line", "gfx/misc/blueline.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_steam", "gfx/misc/steam.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_spark", "gfx/misc/spark.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ) {
		return false;
	}
	names[ WEATHER_LIGHTNING ] = "effects/" + root + "_lightning";
	names[ WEATHER_IMPACT ]	   = "effects/" + root + "_impact";
	// The caller supplies the start, FxScheduler traces the other end
	// and plays small_explode at that point. Each bolt uses its own lifetime.
	const idStr lightning =
		"effect " + names[ WEATHER_LIGHTNING ] +
		"\n{\nsize 65536\nspawner \"bolt\" { count 1,1 locked\nelectricity { duration 0.3,0.65 blend add "
		"jitterRate 0.025 jitterSize 0,8,8 material \"" +
		root +
		"_line\"\n"
		"start { size { line 25,30 } length { line 0,0,0,0,0,0 useEndOrigin } tint { point 1,1,1 } }\n"
		"motion { size { envelope linear } }\nend { size { point 4 } }\n}\n}\n}\n";
	const idStr burst = root + "_burst";
	if ( !ExportBurstFrames( assets, burst, 1, materials, work, output, owned ) ) {
		return false;
	}
	idStr fx = "effect " + names[ WEATHER_IMPACT ] + "\n{\nsize 240\n";
	fx += "spawner \"burst\" { count 6,6\nsprite { duration 1.1,1.2 blend add material \"" + burst + "\"\n";
	RunnerSpriteMotion( fx, stages[ 0 ], multiplayer );
	fx += "start { position { box -5,-5,-5,5,5,5 } velocity { box -3,-3,-3,3,3,3 } "
		  "acceleration { box 0,0,0,0,0,5 } size { line 1,1,3,3 } rotate { box 0,1 } }\n"
		  "motion { size { envelope linear } }\nend { size { line 8,8,16,16 } }\n}\n}\n";
	fx += "spawner \"steam\" { count 5,5\nsprite { duration 1.8,2.4 blend add material \"" + root + "_steam\"\n";
	RunnerSpriteMotion( fx, stages[ 1 ], multiplayer );
	fx += "start { position { box -2,-2,-2,2,2,2 } velocity { box -6,-10,-10,6,10,10 } "
		  "acceleration { box 0,0,6,0,0,20 } rotate { box 0,1 } size { line 3,3,4,4 } fade { line 0.6,0.8 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 12,12,16,16 } fade { point 0 } }\n}\n}\n";
	for ( int i = 0; i < 2; ++i ) {
		const runnerStage_t &spark = stages[ i + 2 ];
		RunnerBurst( fx, spark, "sparks", i );
		fx += va( "\nsprite { duration 0.7,0.9 blend add material \"%s_spark\"\n", root.c_str( ) );
		RunnerSpriteMotion( fx, spark, multiplayer );
		RunnerImpactRule( fx, spark, multiplayer );
		RunnerImpact( fx, spark );
		fx += "start { position { box -2,-2,-2,2,2,2 } velocity { box -100,-80,-80,100,80,80 } "
			  "acceleration { box 0,0,-240,0,0,-120 } rotate { box 0,1 } size { line 0.3,0.3,0.8,0.8 } "
			  "tint { line 1,1,1,0.9608,0.6627,0 } fade { point 1 } }\n"
			  "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n";
	}
	fx += "}\n";
	return PublishSceneMedia( names[ WEATHER_LIGHTNING ] + ".fx", lightning.c_str( ), lightning.Length( ), output,
							  owned ) &&
		   PublishSceneMedia( names[ WEATHER_IMPACT ] + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportStorm( assetSet_t &assets, const idStr &root, idStr *names, idStr &materials, uint64_t &work,
						 uint64_t &output, idList<idStr> &owned ) {
	if ( !StormTemplates( assets, work ) ) {
		return false;
	}
	idStr sounds;
	for ( int i = WEATHER_THUNDER1; i <= WEATHER_THUNDER_CLOSE2; ++i ) {
		const idStr sound  = i < WEATHER_THUNDER_CLOSE1 ? va( "thunder%d", i - WEATHER_THUNDER1 + 1 )
														: va( "thunder_close%d", i - WEATHER_THUNDER_CLOSE1 + 1 );
		const idStr shader = root + "_" + sound;
		if ( !TurretSound( assets, shader, "sound/ambience/" + sound, false, sounds, work, output, owned ) ) {
			return false;
		}
		names[ i ] = "sound/" + shader;
	}
	idStr soundPath = root + ".sndshd";
	soundPath.Replace( "/", "_" );
	soundPath = "sound/" + soundPath;
	return PublishSceneMedia( soundPath, sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   ExportLightningGraph( assets, root, names, materials, work, output, owned, false );
}

// The saber and acid effects carry the same three sound choices and
// steam image. Resolve Raven's WAV names against the shipped MP3s once.
static bool ExportWeatherFizz( assetSet_t &assets, const idStr &root, idStr *names, bool saber, bool acid,
							   idStr &materials, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	if ( names[ WEATHER_LIGHTNING ].IsEmpty( ) && !PanelImage( assets, root, "_steam", "gfx/misc/steam.jpg", "add",
															   "vertexColor", materials, work, output, owned ) ) {
		return false;
	}
	if ( saber && ( !PanelImage( assets, root, "_white", "gfx/effects/whiteflare.jpg", "add", "vertexColor", materials,
								 work, output, owned ) ||
					!PanelImage( assets, root, "_flare", "gfx/effects/flare1.jpg", "add",
								 "vertexColor\nrotate time * -0.011111111", materials, work, output, owned ) ) ) {
		return false;
	}
	bool haveSounds = false;
	for ( int i = WEATHER_SABER_FIZZ; i <= WEATHER_ACID_FIZZ; ++i ) {
		const bool blade = i == WEATHER_SABER_FIZZ;
		if ( !( blade ? saber : acid ) ) {
			continue;
		}
		const char	 *member = blade ? "effects/saber/fizz.efx" : "effects/world/acid_fizz.efx";
		idList<idStr> shaders;
		idList<idStr> samples;
		if ( !PanelEffectMedia( assets, member, shaders, samples, work ) || samples.Num( ) != 3 ||
			 shaders.Num( ) != ( blade ? 3 : 1 ) || shaders[ 0 ].Icmp( "gfx/misc/steam" ) ||
			 ( blade &&
			   ( shaders[ 1 ].Icmp( "gfx/effects/whiteFlare" ) || shaders[ 2 ].Icmp( "gfx/effects/flare1" ) ) ) ) {
			common->Warning( "jkxQ3Convert: unsupported weather effect '%s'", member );
			return false;
		}
		for ( int j = 0; j < samples.Num( ); ++j ) {
			idStr sample = samples[ j ];
			sample.StripFileExtension( );
			if ( sample.Icmp( va( "sound/weapons/saber/rainfizz%d", j + 1 ) ) ) {
				common->Warning( "jkxQ3Convert: unexpected weather sample '%s'", samples[ j ].c_str( ) );
				return false;
			}
		}
		if ( !haveSounds ) {
			idStr sounds;
			idStr path = root + "_fizz.sndshd";
			path.Replace( "/", "_" );
			if ( !RunnerAudio( assets, root + "_fizz", samples.Ptr( ), samples.Num( ), false, false, sounds, work,
							   output, owned ) ||
				 !PublishSceneMedia( "sound/" + path, sounds.c_str( ), sounds.Length( ), output, owned ) ) {
				return false;
			}
			haveSounds = true;
		}
		names[ i ] = "effects/" + root + ( blade ? "_saber_fizz" : "_acid_fizz" );
		// evenDistribution spreads 4..8 puffs over half a second. BSE
		// measures the emitter count in particles per second.
		idStr fx = "effect " + names[ i ] +
				   "\n{\nsize 144\n"
				   "emitter \"steam\" { duration 0.5,0.5 count 8,16\n"
				   "sprite { duration 0.9,1 blend add material \"" +
				   root +
				   "_steam\" gravity -12,-6\n"
				   "start { velocity { box 7,-3,-3,11,3,3 } rotate { box 0,0.5 } "
				   "size { point 1,1 } fade { line 0.5,0.8 } ";
		if ( !blade ) {
			fx += "tint { line 0.04314,0.8667,0.6,0.5255,0.8902,0.7529 } ";
		}
		fx += "}\nmotion { size { envelope linear } fade { envelope linear } }\n"
			  "end { size { line 3,3,5,5 } fade { point 0 } }\n}\n}\n"
			  "sound \"fizz\" { ravenBurst soundShader \"sound/" +
			  root + "_fizz\" }\n";
		if ( blade && !outputNamespace.academy ) {
			// Only Outcast's saber/fizz template contains a light.
			fx += "light \"flash\" { light { duration 0.07,0.07 material \"lights/defaultPointLight\"\n"
				  "start { position { point 30,0,0 } tint { line 1,1,0,0.6,0.6,0.502 } size { point 100,100,100 } }\n"
				  "motion { size { envelope linear } }\nend { size { point 20,20,20 } }\n}\n}\n";
		}
		if ( blade ) {
			fx += "spawner \"white\" { count 1,1\nsprite { duration 0.09,0.1 blend add material \"" + root +
				  "_white\"\n"
				  "start { rotate { box 0,1 } size { line 4,4,7,7 } fade { line 0.3,0.4 } }\n"
				  "motion { size { envelope linear } fade { envelope linear } }\n"
				  "end { size { line 1,1,2,2 } fade { point 0.2 } }\n}\n}\n"
				  "spawner \"flare\" { count 3,4 start 0,0.045\nsprite { duration 0.05,0.065 blend add material \"" +
				  root +
				  "_flare\"\nstart { rotate { box 0,1 } size { line 2,2,5,5 } fade { line 0.5,0.75 } }\n"
				  "motion { size { envelope linear } fade { envelope linear } }\n"
				  "end { size { point 1,1 } fade { point 0.6 } }\n}\n}\n";
		}
		fx += "}\n";
		if ( !PublishSceneMedia( names[ i ] + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
	}
	return true;
}

#include "Q3Breath.inl"

static bool ExportWeatherMedia( const bspView_t &bsp, const char *stem, bool multiplayer, assetSet_t &assets,
								idStr names[ WEATHER_BINDINGS ], uint64_t held, uint64_t &work, uint64_t &output,
								idList<idStr> &owned ) {
	const bool academy = outputNamespace.academy;
	if ( multiplayer && !academy ) {
		return true;
	}
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	const uint64_t used				= held + assets.MemoryBytes( ) + PathMemory( owned );
	if ( used >= limits.limits.memoryLimit ) {
		return false;
	}
	limits.limits.memoryLimit -= size_t( used );
	entityView_t entities;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	bool needed[ 4 ] = { };
	bool clouds		 = false;
	bool lightning	 = false;
	bool acid		 = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool rain = entities.Equal( *type, "fx_rain" );
		const bool snow = entities.Equal( *type, "fx_snow" );
		const bool wind = academy && entities.Equal( *type, "fx_wind" );
		if ( !rain && !snow && !wind ) {
			clouds |= !multiplayer && entities.Equal( *type, "fx_cloudlayer" );
			if ( multiplayer && entities.Equal( *type, "fx_spacedust" ) ) {
				needed[ 2 ] = true;
			}
			continue;
		}
		float raw = 0;
		bool  found;
		if ( !entities.Scalar( i, "spawnflags", raw, found ) || raw < 0 || raw >= 2147483648.0f ) {
			return false;
		}
		const int flags = int( raw );
		// Academy campaign maps without intensity flags use OpenJK's drizzle.
		// Wind can also carry fog independently of rain or snow.
		if ( rain ) {
			acid |= academy && ( flags & 15 ) == 8;
			lightning |= academy && !multiplayer && ( ( flags & 64 ) || ( flags & 7 ) == 4 );
			needed[ 0 ] |= !multiplayer || !flags || ( flags & 15 );
			needed[ 3 ] |= academy && ( ( flags & 32 ) || ( flags & 7 ) == 4 );
		} else if ( snow ) {
			needed[ 1 ] |= !academy || multiplayer || !( flags & 7 ) || ( flags & 3 ) == 2;
			needed[ 3 ] |= academy && ( multiplayer || !( flags & 7 ) || ( flags & 8 ) );
		} else {
			needed[ 3 ] |= ( flags & 96 ) != 0;
		}
	}
	const idStr		  root	   = idStr( outputNamespace.assets ) + "/" + stem + "_weather";
	const char *const suffix[] = { "_rain", "_snow", "_dust", "_fog" };
	const char *const images[] = { "gfx/world/rain.jpg", "gfx/effects/snowflake1.tga", "gfx/effects/snowpuff1.tga",
								   "gfx/effects/alpha_smoke2b.tga" };
	idStr			  materials;
	for ( int i = 0; i < 4; ++i ) {
		if ( !needed[ i ] ) {
			continue;
		}
		if ( entities.MemoryBytes( ) + 3u * 1024u * 1024u > limits.limits.memoryLimit ) {
			return false;
		}
		names[ i ] = root + suffix[ i ];
		if ( academy ) {
			if ( !PanelImage( assets, root, suffix[ i ], images[ i ], "add", "vertexColor", materials, work, output,
							  owned ) ) {
				return false;
			}
		} else if ( i == 0 ) {
			if ( !ExportRainOutcast( assets, names[ i ], materials, work, output, owned ) ) {
				return false;
			}
		} else {
			// Outcast snow falls as untextured GL points.
			materials +=
				names[ i ] + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend blend\nmap _white\nvertexColor\n}\n}\n";
		}
	}
	// G_Damage requests the same effect for any MOD_SLIME hit in Academy
	// SP, including authored slime volumes on maps without weather.
	// CG_RegisterEffects precaches bubbles only when the map contains water.
	bool	   water  = false;
	const bool breath = academy && !multiplayer;
	if ( breath ) {
		for ( int i = 0; i < bsp.RecordCount( LUMP_BRUSHES ); ++i ) {
			bspBrush_t	brush;
			bspShader_t shader;
			if ( work < 2 || !bsp.ReadBrush( i, brush ) || !bsp.ReadShader( brush.shader, shader ) ) {
				return false;
			}
			work -= 2;
			acid |= ( shader.contents & raven::CONTENTS_SLIME ) != 0;
			water |= ( shader.contents & raven::CONTENTS_WATER ) != 0;
			if ( acid && water ) {
				break;
			}
		}
	}
	// Outcast checks WF_RAINING. Academy averages every water cloud's
	// gravity, which includes snow. No arena calls the saber consumer.
	const bool saber = !multiplayer && ( needed[ WEATHER_RAIN ] || ( academy && needed[ WEATHER_SNOW ] ) );
	if ( ( clouds || lightning || saber || acid || breath ) &&
		 entities.MemoryBytes( ) + 3u * 1024u * 1024u > limits.limits.memoryLimit ) {
		return false;
	}
	if ( breath ) {
		if ( InstalledCampaignEffects( assets ) ) {
			const idStr prefix		= idStr( "effects/" ) + campaignBreathRoot;
			names[ WEATHER_BREATH ] = prefix + BreathSuffix( false, true );
			if ( water ) {
				names[ WEATHER_WATERBREATH ] = prefix + BreathSuffix( true, true );
			}
		} else if ( !ExportBreath( assets, root, names, water, materials, work, output, owned, false ) ) {
			return false;
		}
	}
	if ( ( clouds && !ExportCloudLayer( assets, root, names, materials, work, output, owned ) ) ||
		 ( lightning && !ExportStorm( assets, root, names, materials, work, output, owned ) ) ||
		 ( ( acid || saber ) &&
		   !ExportWeatherFizz( assets, root, names, saber, acid, materials, work, output, owned ) ) ) {
		return false;
	}
	return materials.IsEmpty( ) ||
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned );
}
