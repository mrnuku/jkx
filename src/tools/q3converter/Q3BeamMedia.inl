// Copyright (C) 2026 JKX
// Both retail archives contain the same env/targ_beam_impact.
static const char targetFlares[] = R"fx(
spawner "dot" { count 1,1
sprite { duration 0.065,0.080 blend add material "@game/beam/white"
start { size { box 0.9,0.9,1.5,1.5 } tint { point 1,0,0 } }
}
}
spawner "halo" { count 1,1
sprite { duration 0.065,0.080 blend add material "@game/beam/white"
start { size { box 4,4,6,6 } tint { point 1,0,0 } fade { box 0.2,0.3 } }
}
}
)fx";

static const char targetImpactGraph[] = R"fx(
spawner "spark" { count 0,0.7
line { duration 0.7,0.9 blend add material "@game/beam/spark" gravity 0.4375,0.5625 trailingLine ravenTail ravenImpact
impact { bounce 0.25,0.4 }
start { size { box 0.3,0.4 } velocity { box 80,-60,-60,140,60,60 } length { box 4,0,0,10,0,0 } }
motion { length { envelope linear } }
end { length { box 0.1,0,0,1,0,0 } }
}
}
spawner "steam" { count 1,1
sprite { duration 0.9,1 blend add material "@game/beam/steam" gravity -0.015,-0.0075
start { velocity { box 8,-6,-6,10,6,6 } size { box 2,2,6,6 } fade { box 0.2,0.4 } }
motion { size { envelope linear } fade { envelope linear } }
end { size { box 6,6,12,12 } fade { point 0 } }
}
}
spawner "burn" { count 1,1 locked
oriented { duration 0.5,1 material "@game/beam/burn" ravenQuad ravenAlphaCurve 2 90 90
start { direction { point 1,0,0 } size { box 3,3,4,4 } fade { point 1 } }
motion { fade { envelope linear } }
end { fade { point 0 } }
}
}
sound "spark_sound" { ravenBurst soundShader "@game_beam_spark" }
)fx";

// EV_KOTHOS_BEAM draws two lines. force/kothos_beam is a distinct
// hand burst and does not inherit the line's target or lifetime.
static const char kothosLineGraph[] = R"fx(
spawner "outer" { count 1,1 locked
line { duration 0.175,0.175 blend add material "jk3/beam/dr1"
start { size { point 0.1 } tint { point 1,1,1 } fade { point 1 } length { line 0,0,0,0,0,0 useEndOrigin } }
motion { size { envelope linear } fade { envelope linear } }
end { size { point 10 } fade { point 0 } }
}
}
spawner "inner" { count 1,1 locked
line { duration 0.150,0.150 blend add material "jk3/beam/line"
start { size { point 0.1 } tint { point 0.8,0.7,0 } fade { point 1 } length { line 0,0,0,0,0,0 useEndOrigin } }
motion { size { envelope linear } fade { envelope linear } }
end { size { point 7 } fade { point 0 } }
}
}
)fx";

// CTail measures back from the particle. Kothos uses negative
// lengths, so these streaks point forward, unlike the impact sparks.
static const char kothosBurstGraph[] = R"fx(
spawner "tail" { count 2,3
line { duration 1,1 blend add material "jk3/beam/tail" generatedLine
start { position { box -5,-5,-5,5,5,5 } velocity { box 50,0,0,150,0,0 } acceleration { box 100,0,0,200,0,0 }
tint { box 1,0,0,1,0.1686,0.1686 } size { box 3,4 } length { box -9,0,0,-7,0,0 } fade { point 1 } }
motion { length { envelope linear } fade { envelope jk3_beam_tail_fade } }
end { length { box -35,0,0,-13,0,0 } fade { point 0 } }
}
}
)fx";

static bool BeamMediaFile( bool academy, const idStr &name, const void *bytes, int size, uint64_t &output,
						   idList<idStr> &owned ) {
	return academy ? WriteAsset( name, bytes, size ) : PublishSceneMedia( name, bytes, size, output, owned );
}

// CG_DrawTargetBeam edits a private copy of the named beam and optional
// glow. BSE supplies the endpoint per instance, leaving other lines alone.
static bool ReadTargetBeamGraph( const char *path, const char *text, int length, runnerStage_t ( &stages )[ 32 ],
								 bool ( &lines )[ 32 ], bool ( &endpoint )[ 32 ], int &count ) {
	idLexer lex( LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS | LEXFL_NOERRORS |
				 LEXFL_NOWARNINGS );
	if ( !lex.LoadMemory( text, length, path ) ) {
		return false;
	}
	bool	beam = false;
	bool	glow = false;
	idToken type;
	while ( lex.ReadToken( &type ) ) {
		if ( !type.Icmp( "repeatDelay" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		if ( count == 32 ) {
			return false;
		}
		runnerStage_t &stage = stages[ count ];
		lines[ count ]		 = !type.Icmp( "line" );
		bossShape_t shape;
		idStr		name;
		if ( ( !lines[ count ] && type.Icmp( "particle" ) ) ||
			 !ReadRunnerStage( lex, stage, true, false, true, &shape, &name ) || stage.refCount != 1 || shape.sphere ||
			 stage.physics || ( lines[ count ] && stage.alpha ) ) {
			return false;
		}
		const bool primary = !name.Icmp( "beam" );
		const bool halo	   = !name.Icmp( "glow" );
		if ( ( primary && beam ) || ( halo && glow ) || ( ( primary || halo ) && !lines[ count ] ) ) {
			return false;
		}
		beam |= primary;
		glow |= halo;
		endpoint[ count++ ] = primary || halo;
	}
	return beam && !lex.HadError( );
}

static bool WriteTargetBeamGraphs( assetSet_t &assets, const idStr &title, bool academy, uint64_t &output,
								   idList<idStr> &owned, idStr &materials ) {
	idList<assetReference_t> sources;
	if ( !assets.List( "effects", ".efx", sources, bspSettings_t( ), true ) ) {
		return false;
	}
	idDict	 seen;
	uint64_t budget	   = 16u * 1024u * 1024u;
	bool	 haveStock = false;
	for ( int index = 0; index < sources.Num( ); ++index ) {
		const assetReference_t &source = sources[ index ];
		idList<byte>			bytes;
		if ( !assets.Read( source, bytes, 64u * 1024u ) || uint64_t( bytes.Num( ) ) > budget ) {
			return false;
		}
		budget -= bytes.Num( );
		bytes.Append( 0 );
		const char *text  = reinterpret_cast<const char *>( bytes.Ptr( ) );
		const bool	stock = !idStr::Icmp( source.name, "effects/env/targ_beam.efx" );
		if ( !stock && idStr::FindText( text, "beam", false ) < 0 ) {
			continue;
		}
		runnerStage_t stages[ 32 ];
		bool		  lines[ 32 ], endpoint[ 32 ];
		int			  count = 0;
		if ( !ReadTargetBeamGraph( source.name, text, bytes.Num( ) - 1, stages, lines, endpoint, count ) ) {
			if ( stock ) {
				common->Warning( "jkxQ3Convert: unsupported or missing beam in %s", source.name );
				return false;
			}
			continue;
		}
		idStr relative = source.name + idStr::Length( "effects/" );
		relative.StripFileExtension( );
		for ( int j = 0; j < relative.Length( ); ++j ) {
			const char c = relative[ j ];
			if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) || c == '/' || c == '-' || c == '_' ) ) {
				common->Warning( "jkxQ3Convert: unsafe beam effect identifier %s", source.name );
				return false;
			}
		}
		const idStr name   = "effects/" + title + ( stock ? idStr( "/targ_beam" ) : "/target_beam/" + relative );
		idStr		effect = "effect " + name + "\n{\nsize 8192\n";
		for ( int i = 0; i < count; ++i ) {
			const runnerStage_t &stage	= stages[ i ];
			const idStr			&shader = stage.refs[ 0 ];
			idStr				 material;
			if ( !stage.alpha && !shader.Icmp( "gfx/effects/redLine" ) ) {
				material = title + "/beam/red";
			} else if ( !stage.alpha && !shader.Icmp( "gfx/effects/whiteGlow" ) ) {
				material = title + "/beam/white";
			} else if ( !BossMaterial( assets, title + "/beam/custom", shader, stage.alpha, seen, materials,
									   material ) ) {
				return false;
			}
			if ( lines[ i ] ) {
				RunnerLine( effect, stage, i, material, endpoint[ i ], nullptr, false );
			} else {
				RunnerParticle( effect, stage, i, material, false );
			}
		}
		effect += "}\n";
		if ( !BeamMediaFile( academy, name + ".fx", effect.c_str( ), effect.Length( ), output, owned ) ) {
			return false;
		}
		haveStock |= stock;
	}
	return haveStock;
}

static bool WriteBeamBundle( assetSet_t &assets, bool academy, idList<idStr> &owned ) {
	const idStr		  title			= academy ? "jk3" : "jk2";
	uint64_t		  output		= 8 * 1024 * 1024;
	const char *const images[][ 2 ] = {
		{ "red", "gfx/effects/redline.jpg" },	  { "white", "gfx/effects/whiteglow.jpg" },
		{ "steam", "gfx/misc/steam.jpg" },		  { "spark", "gfx/misc/spark.jpg" },
		{ "burn", "gfx/damage/burnmark3.tga" },	  { "dr1", "gfx/misc/dr1.tga" },
		{ "line", "gfx/misc/whiteline2.jpg" },	  { "tail", "gfx/misc/flaretail.jpg" },
		{ "flare", "gfx/effects/whiteflare.jpg" } };
	idStr				  materials;
	idList<unsigned char> data;
	assetReference_t	  source;
	for ( const char *const( &image )[ 2 ] : images ) {
		const idStr name = image[ 0 ];
		idStr		texture =
			"textures/" + title + "/beam/" + name + ( idStr( image[ 1 ] ).CheckExtension( ".tga" ) ? ".tga" : ".jpg" );
		if ( !assets.Find( image[ 1 ], source ) || !assets.Read( source, data ) ) {
			common->Warning( "jkxQ3Convert: missing beam image %s", image[ 1 ] );
			return false;
		}
		// Borrowed images never enter the loose bundle's rollback list.
		bool installed = false;
#ifdef JKX_SETUP
		installed = InstalledImage( source.name, data, texture );
#endif
		if ( !installed && !BeamMediaFile( academy, texture, data.Ptr( ), data.Num( ), output, owned ) ) {
			common->Warning( "jkxQ3Convert: cannot bind beam image %s", image[ 1 ] );
			return false;
		}
		materials += title + "/beam/" + name + "\n{\ntranslucent\nnoShadows\ntwoSided\n";
		// burnmark4 references the burnmark3 image in both marks.shader
		// definitions. Only Academy clamps its texture coordinates.
		if ( name == "burn" ) {
			materials += "polygonOffset 1\n";
		}
		materials += "{\nblend ";
		materials += name == "burn" ? "blend" : name == "flare" ? "gl_dst_color, gl_one" : "add";
		if ( academy && name == "burn" ) {
			materials += "\nclamp";
		}
		materials += "\nvertexColor\nmap " + texture + "\n";
		if ( name == "dr1" ) {
			materials += "scale 1, 0.5\nscroll 0, time * 3\n";
		}
		materials += "}\n}\n";
		if ( !academy && name == "burn" ) {
			break;
		}
	}
	// For the tail use the midpoint of the authored 60..80% hold range.
	if ( academy ) {
		materials += "table jk3_beam_tail_fade { clamp { 0,0,0,0,0,0,0,0,0.333333,0.666667,1 } }\n";
	}
	idStr sounds = title + "_beam_spark\n{\n";
	sounds += RavenSoundRange( academy, false );
	for ( int i = 1; i <= 6; ++i ) {
		idStr name;
		if ( !assets.Find( va( "sound/ambience/spark%d.wav", i ), source ) ||
			 !PublishRetailSound( academy, assets, source, name, owned, 8u * 1024u * 1024u, &output, NULL ) ) {
			return false;
		}
		sounds += name + "\n";
	}
	sounds += "}\n";
	if ( !WriteTargetBeamGraphs( assets, title, academy, output, owned, materials ) ||
		 !BeamMediaFile( academy, "materials/" + title + "/beam.mtr", materials.c_str( ), materials.Length( ), output,
						 owned ) ||
		 !BeamMediaFile( academy, "sound/" + title + "_beam.sndshd", sounds.c_str( ), sounds.Length( ), output,
						 owned ) ) {
		return false;
	}
	const char *const graphs[][ 2 ] = { { "targ_beam_impact", targetImpactGraph },
										{ "kothos_line", kothosLineGraph },
										{ "kothos_beam", kothosBurstGraph } };
	for ( const char *const( &graph )[ 2 ] : graphs ) {
		const idStr name   = "effects/" + title + "/" + graph[ 0 ];
		idStr		effect = "effect " + name + "\n{\nsize 8192\n" + graph[ 1 ];
		if ( !idStr::Cmpn( graph[ 0 ], "targ_", 5 ) ) {
			effect += targetFlares;
		} else if ( !idStr::Cmp( graph[ 0 ], "kothos_beam" ) ) {
			// Even distribution divides 75 ms by two and truncates each start.
			for ( int i = 0; i < 2; ++i ) {
				effect += va( "spawner \"flare%d\" { count 1,1 start %g,%g\n"
							  "sprite { duration 0.2,0.2 material \"jk3/beam/flare\"\n"
							  "start { size { box 18,18,20,20 } tint { box 1,0.1765,0.1765,1,1,1 } }\n"
							  "motion { size { envelope linear } }\nend { size { box 8,8,10,10 } }\n}\n}\n",
							  i, i * 0.037, i * 0.037 );
			}
		}
		effect += "}\n";
		effect.Replace( "@game", title );
		if ( !BeamMediaFile( academy, name + ".fx", effect.c_str( ), effect.Length( ), output, owned ) ) {
			return false;
		}
		if ( !academy && !idStr::Cmp( graph[ 0 ], "targ_beam_impact" ) ) {
			break;
		}
	}
	return true;
}

bool ExportTargetBeamMedia( assetSet_t &assets, bool academy ) {
	idList<idStr> owned;
	if ( WriteBeamBundle( assets, academy, owned ) ) {
		return true;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	return false;
}
