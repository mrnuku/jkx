// Boss bursts use the same timed Raven envelopes as world runners.
// Each title owns its media. Arena and campaign controls never share loops.
static bool BossMaterial( assetSet_t &assets, const idStr &root, const idStr &shader, bool alpha, idDict &seen,
						  idStr &materials, idStr &material ) {
	if ( shader.Icmpn( "gfx/", 4 ) ) {
		return false;
	}
	idStr leaf = shader;
	leaf.StripPath( );
	leaf.ToLower( );
	if ( !idGameDirPolicy::IsPortableSegment( leaf ) ) {
		return false;
	}
	material = root + "/" + leaf;
	if ( seen.FindKey( material ) ) {
		if ( shader.Icmp( seen.GetString( material ) ) ) {
			common->Warning( "jkxQ3Convert: conflicting boss shaders %s and %s for %s", seen.GetString( material ),
							 shader.c_str( ), material.c_str( ) );
			return false;
		}
		return true;
	}
	seen.Set( material, shader );
	idStr image = shader;
	if ( leaf == "whiteflaremult" ) {
		image = "gfx/effects/whiteflare";
	}
	if ( leaf == "burnmark4" ) {
		image = "gfx/damage/burnmark3";
	}
	if ( leaf == "black_smoke" || leaf == "spikeb" ) {
		image = "gfx/effects/" + leaf;
	}
	if ( leaf == "yellow_glow" || leaf == "orange_glow" ) {
		image += "2";
	}
	const int rate = leaf == "explosion1"				 ? 7
					 : leaf == "explosion3"				 ? 6
					 : leaf == "explosion1_a"			 ? 3
					 : leaf == "slower_rocket_explosion" ? 9
														 : 0;
	materials += material + "\n{\ntranslucent\nnoShadows\ntwoSided\n";
	for ( int frame = 0; frame < ( rate ? 7 : 1 ); ++frame ) {
		if ( rate ) {
			if ( leaf == "explosion1_a" ) {
				image = va( "gfx/exp/exp1a_%d", Min( 6, frame + 3 ) );
			} else if ( leaf == "slower_rocket_explosion" ) {
				image = va( "gfx/exp/rocket_%d", frame + 1 );
			} else {
				image = va( "gfx/exp/exp%d_%d", rate == 7 ? 1 : 3, frame + 1 );
			}
		}
		assetReference_t source;
		idList<byte>	 bytes;
		const char		*extension = assets.Find( image + ".jpg", source ) ? ".jpg" : ".tga";
		idStr			 path	   = "textures/" + material + va( "_%d", frame ) + extension;
		if ( !assets.Find( image + extension, source ) || !assets.Read( source, bytes, 8u * 1024u * 1024u ) ||
			 !BindCampaignImage( source, bytes, path ) ) {
			common->Warning( "jkxQ3Convert: cannot bind boss image %s%s", image.c_str( ), extension );
			return false;
		}
		if ( leaf == "shock_ripple" ) {
			ShockRippleStages( materials, path );
			continue;
		}
		materials += "{\n";
		if ( rate ) {
			materials +=
				va( "if ( ( time * %d ) %% 7 >= %d ) && ( ( time * %d ) %% 7 < %d )\n", rate, frame, rate, frame + 1 );
		}
		materials += alpha ? "blend blend\n" : "blend add\n";
		materials += "map " + path + "\nclamp\nvertexColor\n}\n";
	}
	materials += "}\n";
	return true;
}

static void BossLine( idStr &fx, const runnerStage_t &stage, int i, const idStr &material, bool trace,
					  const idStr *alternates ) {
	RunnerBurst( fx, stage, "line", i );
	fx += "locked\n";
	if ( stage.electricity ) {
		fx += va( "electricity { ravenStep 16 intensity %g,%g jitterRate 60 jitterSize 3,7,7 ", stage.intensity[ 0 ],
				  stage.intensity[ 1 ] );
		if ( stage.taper ) {
			fx += "taper ";
		}
		if ( stage.grow ) {
			fx += "grow ";
		}
		if ( stage.branch ) {
			fx += "branch ";
		}
	} else {
		fx += "line { ";
	}
	fx += va( "duration %g,%g blend add material \"%s\"\n", stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f,
			  material.c_str( ) );
	for ( int j = 1; j < stage.refCount; ++j ) {
		fx += va( "ravenMaterial \"%s\"\n", alternates[ j - 1 ].c_str( ) );
	}
	RunnerSpriteMotion( fx, stage, false );
	fx += "start { ";
	RunnerVector( fx, "position", stage.origin );
	if ( trace ) {
		fx += "length { line 0,0,0,0,0,0 useEndOrigin } ";
	} else {
		RunnerVector( fx, "length", stage.origin2 );
	}
	fx += va( "size { box %g,%g } fade { box %g,%g } ", stage.size[ 0 ], stage.size[ 1 ], stage.fade[ 0 ],
			  stage.fade[ 1 ] );
	RunnerVector( fx, "tint", stage.tint );
	fx += "} motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\nend { ";
	fx += va( "size { box %g,%g } fade { box %g,%g } ", stage.sizeEnd[ 0 ], stage.sizeEnd[ 1 ], stage.fadeEnd[ 0 ],
			  stage.fadeEnd[ 1 ] );
	RunnerVector( fx, "tint", stage.tintEnd );
	fx += "} } }\n";
}

static void BossTail( idStr &fx, const runnerStage_t &stage, int i, const idStr &material ) {
	RunnerBurst( fx, stage, "tail", i );
	fx += va( "line { trailingLine ravenTail ravenImpact blend add material \"%s\" ", material.c_str( ) );
	fx += va( "duration %g,%g ravenGravity %g,%g\n", stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f,
			  stage.gravity[ 0 ], stage.gravity[ 1 ] );
	RunnerImpact( fx, stage );
	fx += "start { ";
	RunnerVector( fx, "velocity", stage.velocity );
	fx += va( "size { box %g,%g } length { box %g,0,0,%g,0,0 } }\n", stage.size[ 0 ], stage.size[ 1 ],
			  stage.length[ 0 ], stage.length[ 1 ] );
	fx += va( "motion { length { envelope linear } }\nend { length { box %g,0,0,%g,0,0 } } }\n}\n",
			  stage.lengthEnd[ 0 ], stage.lengthEnd[ 1 ] );
}

static bool BossEffect( assetSet_t &assets, const idStr &root, const char *name, idDict &seen, idStr &materials,
						idStr &sounds, idStr &definitions ) {
	const idStr		 path = va( "effects/%s.efx", name );
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 65536 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lex( LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path ) ) {
		return false;
	}
	const idStr dest = va( "effects/%.3s/%s", root.c_str( ), name );
	idStr		fx	 = "effect " + dest + "\n{\nsize 4096\n";
	idToken		type;
	int			i = 0;
	int			rings = 0;
	idStr		profile;
	idStr		ripple;
	while ( lex.ReadToken( &type ) ) {
		if ( !type.Icmp( "repeatDelay" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		if ( !type.Icmp( "Cylinder" ) ) {
			if ( ++i > 32 || !ReadShockRipple( lex, rings, profile ) ||
				 !BossMaterial( assets, root, "gfx/effects/shock_ripple", false, seen, materials, ripple ) ) {
				common->Warning( "jkxQ3Convert: unsupported %s cylinder line %d", name, lex.GetLineNum( ) );
				return false;
			}
			continue;
		}
		runnerStage_t stage;
		bossShape_t	  shape;
		stage.radius[ 0 ] = stage.radius[ 1 ] = stage.height[ 0 ] = stage.height[ 1 ] =
			outputNamespace.academy ? 10.0f : 1.0f;
		stage.tail			= !type.Icmp( "Tail" );
		stage.electricity	= !type.Icmp( "Electricity" );
		stage.sound			= !type.Icmp( "Sound" );
		stage.light			= !type.Icmp( "Light" );
		stage.shake			= !type.Icmp( "CameraShake" );
		const bool line		= !type.Icmp( "Line" ) || stage.electricity;
		const bool decal	= !type.Icmp( "Decal" );
		const bool oriented = !type.Icmp( "OrientedParticle" );
		const bool visual	= stage.tail || oriented || decal || line || !type.Icmp( "Particle" );
		if ( !( stage.sound || stage.light || stage.shake || visual ) || ++i > 32 ||
			 !ReadRunnerStage( lex, stage, true, true, visual, &shape ) ) {
			common->Warning( "jkxQ3Convert: unsupported %s stage %s line %d", name, type.c_str( ), lex.GetLineNum( ) );
			return false;
		}
		idStr material;
		if ( stage.sound ) {
			idStr cue = root + "_" + name + va( "_%d", i );
			cue.Replace( "/", "_" );
			sounds += cue + "\n{\n";
			for ( int j = 0; j < stage.refCount; ++j ) {
				idStr member = stage.refs[ j ];
				if ( !member.CheckExtension( ".wav" ) && !member.CheckExtension( ".mp3" ) ) {
					member += ".wav";
				}
				if ( !assets.Find( member, source ) ) {
					member.SetFileExtension( member.CheckExtension( ".mp3" ) ? "wav" : "mp3" );
				}
				idStr file;
				if ( !BindCampaignSound( assets, member, file ) ) {
					common->Warning( "jkxQ3Convert: boss cue %s", member.c_str( ) );
					return false;
				}
				sounds += file + "\n";
			}
			sounds += "}\n";
			fx += va( "sound \"sound%d\" { ", i );
			RunnerCull( fx, stage );
			fx += va( "soundShader \"%s\" }\n", cue.c_str( ) );
			continue;
		}
		if ( stage.shake ) {
			fx += va( "shake \"shock\" { duration %g,%g ravenShake ( %g %g %g %g ) }\n", stage.life[ 0 ] * 0.001f,
					  stage.life[ 1 ] * 0.001f, stage.bounce[ 0 ], stage.bounce[ 1 ], stage.radius[ 0 ],
					  stage.radius[ 1 ] );
			continue;
		}
		// CFxScheduler chooses media for each spawned primitive. In particular,
		// the scepter impact mixes yellow and orange within a single burst.
		idStr		alternates[ 3 ];
		const char *choices[ 3 ] = { };
		if ( visual ) {
			if ( stage.refCount > 4 || ( ( stage.electricity || stage.tail ) && stage.refCount > 1 ) ||
				 !BossMaterial( assets, root, stage.refs[ 0 ], stage.alpha || decal, seen, materials, material ) ) {
				return false;
			}
			for ( int j = 1; j < stage.refCount; ++j ) {
				if ( !BossMaterial( assets, root, stage.refs[ j ], stage.alpha || decal, seen, materials,
									alternates[ j - 1 ] ) ) {
					return false;
				}
				choices[ j - 1 ] = alternates[ j - 1 ].c_str( );
			}
		}
		if ( stage.tail ) {
			BossTail( fx, stage, i, material );
		} else if ( line ) {
			BossLine( fx, stage, i, material, !idStr::Icmp( name, "galak/trace_beam" ), alternates );
		} else if ( decal ) {
			if ( stage.delay[ 0 ] != stage.delay[ 1 ] ) {
				return false;
			}
			const float start = stage.delay[ 0 ] * 0.001f;
			fx += va( "decal \"mark%d\" { ravenBurst start %g,%g count %g,%g decal { material \"%s\" ", i, start, start,
					  stage.count[ 0 ], stage.count[ 1 ], material.c_str( ) );
			for ( int j = 1; j < stage.refCount; ++j ) {
				fx += va( "ravenMaterial \"%s\" ", choices[ j - 1 ] );
			}
			fx += va( "start { rotate { box %g,%g } ", stage.rotation[ 0 ] / 360.0f, stage.rotation[ 1 ] / 360.0f );
			RunnerEnvelope( fx, stage.size, stage.tint, stage.fade );
			fx += "} } }\n";
		} else {
			RunnerParticle( fx, stage, i, material, false, choices, oriented );
		}
	}
	if ( rings ) {
		definitions += "entityDef ripple/" + dest + " {\n\"spawnclass\" \"jkxThermalShockwave\"\n";
		definitions += va( "\"material\" \"%s\"\n\"rings\" \"%d\"\n\"constantAlpha\" \"1\"\n", ripple.c_str( ), rings );
		definitions += profile + "}\n";
	}
	fx += "}\n";
	return !lex.HadError( ) && i && WriteAsset( dest + ".fx", fx.c_str( ), fx.Length( ) );
}

bool ExportBossEffects( assetSet_t &assets, bool academy, idStr &definitions ) {
	const char *const scepter[] = { "scepter/beam_warmup",	 "scepter/slam_warmup",	  "scepter/impact",
									"scepter/slam",			 "scepter/recharge",	  "scepter/sword",
									"scepter/invincibility", "force/kothos_recharge", NULL };
	const char *const mech[]	= { "galak/beam_warmup",  "galak/trace_beam", "galak/spark", "galak/explode",
									"env/small_explode2", "env/med_explode2", NULL };
	const idStr		  root		= academy ? "jk3/boss" : "jk2/boss";
	idDict			  seen;
	idStr			  materials;
	idStr			  sounds;
	for ( const char *const *entry = academy ? scepter : mech; *entry; ++entry ) {
		if ( !BossEffect( assets, root, *entry, seen, materials, sounds, definitions ) ) {
			return false;
		}
	}
	return WriteAsset( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ) ) &&
		   WriteAsset( "sound/" + root + ".sndshd", sounds.c_str( ), sounds.Length( ) );
}
