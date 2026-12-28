// Copyright (C) 2026 JKX
// Both MP clients use the same directed spark graph. Academy moved
// the parent and its smoke references into separate effect directories.
static bool ExportSeekerSmoke( flybyMedia_t &media ) {
	const idStr directory = outputNamespace.academy ? "effects/volumetric/" : "effects/";
	const idStr root	  = "effects/" + media.root + "/";
	for ( int i = 0; i < 2; ++i ) {
		const char	 *leaf	 = i ? "black_smoke" : "smoke";
		const idStr	  member = directory + leaf + ".efx";
		runnerStage_t stages[ 6 ];
		int			  count = 0;
		idStr		  image;
		if ( !ReadRunnerGraph( media.assets, member, stages, count, media.work ) || count != 1 ||
			 !RunnerSmokeImage( media.assets, stages[ 0 ], image, media.work ) ) {
			return false;
		}
		const idStr suffix = i ? "/black_smoke" : "/steam";
		if ( i ? !media.Image( suffix, image, true ) : image.Icmp( "gfx/misc/steam.jpg" ) != 0 ) {
			return false;
		}
		idStr fx = "effect " + root + leaf + "\n{\nsize 128\n";
		RunnerParticle( fx, stages[ 0 ], i, media.root + suffix, true );
		fx += "}\n";
		if ( !PublishSceneMedia( root + leaf + ".fx", fx.c_str( ), fx.Length( ), media.output, media.owned ) ) {
			return false;
		}
	}
	return true;
}

static bool DeployableTexture( flybyMedia_t &media, const char *name, const char *directory = "gfx/effects/" ) {
	const idStr		 file = idStr( name ) + ".jpg";
	const idStr		 path = "textures/" + media.root + "/" + file;
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !media.assets.Find( directory + file, source ) || !media.assets.Read( source, bytes, 1024u * 1024u ) ||
		 media.assets.Diagnostic( ).references > media.work ) {
		return false;
	}
	media.work -= media.assets.Diagnostic( ).references;
	return PublishSceneMedia( path, bytes.Ptr( ), bytes.Num( ), media.output, media.owned );
}

#include "Q3ArenaGear.inl"

// CG_PlayerFlag uses a different scale from the standing pickup. Keep
// Q4's joint and entity transforms orthonormal by scaling the MD3 frames.
static bool ExportCarriedFlags( flybyMedia_t &media ) {
	static const char *const skins[] = { "flag_post", "flag", "flag2", "ysalimari" };
	const bool				 outcast = !outputNamespace.academy;
	for ( int i = 0; i < ( outcast ? 4 : 3 ); ++i ) {
		const char *skin = skins[ i ];
		if ( !DeployableTexture( media, skin, "models/map_objects/mp/" ) ) {
			return false;
		}
		const idStr shader = media.root + "/" + skin;
		media.materials += shader + "\n{\nnoShadows\ntwoSided\ndiffusemap textures/" + shader + ".jpg\n}\n";
	}
	const idStr pole = media.root + "/flag_post";
	const idStr lizard = media.root + "/ysalimari";
	for ( int i = 0; i < ( outcast ? 4 : 2 ); ++i ) {
		const bool		 capture = i >= 2;
		const idStr		 stem	 = idStr( i & 1 ? "/b_flag" : "/r_flag" ) + ( capture ? "_ysal" : "" );
		const idStr		 file	 = stem + ".md3";
		assetReference_t source;
		idList<byte>	 bytes;
		if ( !media.assets.Find( idStr( "models/flags" ) + file, source ) ||
			 !media.assets.Read( source, bytes, 1024u * 1024u ) ||
			 media.assets.Diagnostic( ).references > media.work ) {
			return false;
		}
		media.work -= media.assets.Diagnostic( ).references;
		const idStr			 cloth = media.root + "/" + skins[ ( i & 1 ) + 1 ];
		idList<const char *> shaders;
		shaders.Append( pole.c_str( ) );
		shaders.Append( cloth.c_str( ) );
		if ( capture ) {
			// CG_RegisterItemVisuals uses world_model[1] for both the stand
			// and dropped item. Preserve the same 0.7 scale as the CTF map export.
			shaders.Append( lizard.c_str( ) );
			idList<byte> pickup = bytes;
			if ( !BindMd3Frames( pickup, shaders, 0.7f ) ||
				 !PublishSceneMedia( "models/" + media.root + stem + "_pickup.md3", pickup.Ptr( ), pickup.Num( ),
									 media.output, media.owned ) ) {
				return false;
			}
		}
		if ( !BindMd3Frames( bytes, shaders, 0.5f ) || !PublishSceneMedia( "models/" + media.root + file, bytes.Ptr( ),
																		   bytes.Num( ), media.output, media.owned ) ) {
			return false;
		}
	}
	return true;
}

// CG_Player registers held holocrons by power, independently of the map's
// pickups. The pull MD3 uses the push material even in the Outcast archive.
static bool ExportOrbitModels( flybyMedia_t &media ) {
	idStrList surfaces;
	for ( int power = 0; power < 18; ++power ) {
		arenaRelic_t	 relic;
		assetReference_t source;
		idList<byte>	 bytes;
		if ( !ArenaRelic( outputNamespace.academy, false, power, 0, 0, NULL, relic ) ||
			 !media.assets.Find( relic.model, source ) || !media.assets.Read( source, bytes, 1024u * 1024u ) ||
			 media.assets.Diagnostic( ).references > media.work ) {
			return false;
		}
		media.work -= media.assets.Diagnostic( ).references;
		idList<surfaceMesh_t> meshes;
		bspSettings_t		  limits;
		limits.maximumReferences = media.work;
		int frames				 = 0;
		if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes, &frames ) || meshes.Num( ) != 1 ) {
			return false;
		}
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( meshes[ 0 ].shader.name, normalized ) ) {
			return false;
		}
		idStr skin;
		idStr( normalized ).ExtractFileBase( skin );
		const idStr shader = media.root + "/" + skin;
		if ( surfaces.FindIndex( skin ) < 0 ) {
			if ( !DeployableTexture( media, skin, "models/map_objects/mp/" ) ||
				 !DeployableTexture( media, skin + "_glow", "models/map_objects/mp/" ) ) {
				return false;
			}
			surfaces.Append( skin );
			media.materials += shader + "\n{\nnoShadows\ndiffusemap textures/" + shader +
							   ".jpg\n{\nblend add\nmap textures/" + shader + "_glow.jpg\n}\n}\n";
		}
		idList<const char *> shaders;
		shaders.Append( shader.c_str( ) );
		// Native runtime spawns need the full-size pickup even on maps
		// that did not have this power in their authored entity list.
		const idStr pickup = va( "models/%s/pickup%d.md3", media.root.c_str( ), power );
		if ( !BindMd3Frames( bytes, shaders ) ||
			 !PublishSceneMedia( pickup, bytes.Ptr( ), bytes.Num( ), media.output, media.owned ) ) {
			return false;
		}
		const idStr model = va( "models/%s/orbit%d.md3", media.root.c_str( ), power );
		if ( !BindMd3Frames( bytes, shaders, 0.5f ) ||
			 !PublishSceneMedia( model, bytes.Ptr( ), bytes.Num( ), media.output, media.owned ) ) {
			return false;
		}
	}
	static const char *const colors[] = { "red_glow2", "green_glow2", "blue_glow2" };
	media.materials += media.root + "/orbit\n{\nnoShadows\ntwoSided\ntranslucent\n";
	for ( int channel = 0; channel < 3; ++channel ) {
		if ( !DeployableTexture( media, colors[ channel ], "gfx/effects/sabers/" ) ) {
			return false;
		}
		media.materials += va( "{\nif ( parm%d != 0 )\nblend add\nmap textures/%s/%s.jpg\n}\n", channel,
							   media.root.c_str( ), colors[ channel ] );
	}
	media.materials += "}\n";
	return true;
}

// CG_DrawPlayerShield reuses testboom, with the halfShieldShell material
// replacing every surface. The two retail archives supply different models.
static bool ExportHalfShield( flybyMedia_t &media ) {
	assetReference_t	  source;
	idList<byte>		  bytes;
	idList<surfaceMesh_t> meshes;
	bspSettings_t		  limits;
	limits.maximumReferences = media.work;
	if ( !media.assets.Find( "models/weaphits/testboom.md3", source ) ||
		 !media.assets.Read( source, bytes, 1024u * 1024u ) || media.assets.Diagnostic( ).references > media.work ) {
		return false;
	}
	media.work -= media.assets.Diagnostic( ).references;
	limits.maximumReferences = media.work;
	if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes ) ) {
		return false;
	}
	const idStr			 shader = media.root + "/halfShieldShell";
	idList<const char *> shaders;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		shaders.Append( shader.c_str( ) );
	}
	if ( !BindMd3Frames( bytes, shaders ) ||
		 !PublishSceneMedia( "models/" + media.root + "/testboom.md3", bytes.Ptr( ), bytes.Num( ), media.output,
							 media.owned ) ||
		 !DeployableTexture( media, "shieldshell1" ) || !DeployableTexture( media, "shieldshellring" ) ) {
		return false;
	}
	const idStr texture = "textures/" + media.root;
	media.materials += shader +
					   "\n{\nnoShadows\ntranslucent\ntwoSided\npolygonOffset\n"
					   "{\nblend add\nmap " +
					   texture +
					   "/shieldshell1.jpg\nrgb parm0\nrotate time * -0.152777778\n"
					   "centerScale 1 / ( 1 + sinTable[ time * 2 ] * 0.1 ), 1 / ( 1 + sinTable[ time * 2 ] * 0.1 )\n}\n"
					   "{\nblend add\nmap " +
					   texture +
					   "/shieldshellring.jpg\nrgb 1 - parm5\n"
					   "centerScale 1 / ( 0.6 + parm5 * 4 ), 1 / ( 0.6 + parm5 * 4 )\n}\n}\n";
	return true;
}

// tr_noise R_NoiseInit uses the Windows release's seeded rand() stream.
// Build just GetNoiseTime(t) <= 1 for the red field's random 0.5 0.5 0 1
// wave, without touching the runtime or converter random streams.
static void ShieldNoiseTable( idStr &materials, const idStr &name ) {
	unsigned int seed = 1001;
	bool		 bright[ 256 ];
	int			 permutation[ 256 ];
	for ( int i = 0; i < 256; ++i ) {
		seed			 = seed * 214013u + 2531011u;
		bright[ i ]		 = ( ( seed >> 16 ) & 32767 ) <= 16383;
		seed			 = seed * 214013u + 2531011u;
		permutation[ i ] = int( ( ( seed >> 16 ) & 32767 ) * ( 255.0f / 32767.0f ) );
	}
	materials += "table " + name + " { snap { ";
	for ( int i = 0; i < 256; ++i ) {
		if ( i ) {
			materials += ", ";
		}
		materials += bright[ permutation[ i ] ] ? "1" : "0.5";
	}
	materials += " } }\n";
}

// shaders/mp.shader gfx/misc/{red,blue}_{porta,dmg}shield. Only the
// damaged blue overlay uses a non-additive destination blend factor.
static bool ExportShieldMaterials( flybyMedia_t &media ) {
	if ( !ExportHalfShield( media ) || !ExportArenaGear( media ) ||
		 !DeployableTexture( media, "redstatic", "gfx/misc/" ) ) {
		return false;
	}
	const idStr noise = idStr( outputNamespace.assets ) + "ShieldNoise";
	ShieldNoiseTable( media.materials, noise );
	for ( int i = 0; i < 2; ++i ) {
		const idStr image = i ? "mp_r_forcefield" : "mp_b_forcefield";
		if ( !DeployableTexture( media, image ) || !DeployableTexture( media, image + "_d" ) ||
			 !DeployableTexture( media, image + "_d1" ) ) {
			return false;
		}
		const idStr path = "textures/" + media.root + "/" + image;
		media.materials += media.root + ( i ? "/red" : "/blue" ) + "\n{\nnoShadows\ntranslucent\ntwoSided\n";
		for ( int damaged = 0; damaged < 2; ++damaged ) {
			const idStr condition = damaged ? "if ( parm7 != 0 )\n" : "if ( parm7 == 0 )\n";
			media.materials += "{\n" + condition + "blend add\nmap " + path + ( damaged ? "_d" : "" ) +
							   ".jpg\nrgb 0.65 + 0.35 * sinTable[ time * 0.2 ]\nscroll -1 * time, 2 * time\n}\n";
			media.materials += "{\n" + condition +
							   ( damaged && !i ? "blend gl_one, gl_one_minus_src_color\n" : "blend add\n" ) + "map " +
							   path + ( damaged ? "_d1" : "" ) + ".jpg\nscroll 2 * time, time\n}\n";
		}
		if ( i ) {
			media.materials += "{\nif ( parm7 != 0 )\nblend add\nmap textures/" + media.root +
							   "/redstatic.jpg\n"
							   "rgb " +
							   noise + "[ time * 3.90625 ]\nscroll time * 1729.3, time * 737.7\nscale 2.5, 2.5\n}\n";
		}
		media.materials += "}\n";
	}
	return true;
}

// A tcGen environment layer samples the source image through Q4's
// reflection cube. Keep the animated modifiers in the material.
static bool ExportArenaCube( flybyMedia_t &media, const idStr &root, const char *image ) {
	idStr		paths[ 6 ];
	for ( int i = 0; i < 6; ++i ) {
		paths[ i ] = root + "_" + reflectionFaceNames[ i ] + ".tga";
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			return false;
		}
	}
	materialPlan_t plan;
	idStr::Copynz( plan.nativeReflectionImage, image, sizeof( plan.nativeReflectionImage ) );
	plan.nativeReflectionGain  = 1.0f;
	plan.nativeReflectionStage = 0;
	materialSettings_t settings;
	int				   created	 = 0;
	uint64_t		   imageWork = 16u * 1024u * 1024u;
	bool success = ExportReflectionCube( media.assets, plan, root, settings.limits.memoryLimit, created, media.work,
										 media.output, imageWork, settings );
	for ( int i = 0; i < created; ++i ) {
		const idStr pending = paths[ i ] + ".pending";
		if ( success && fileSystem->PromoteFile( pending, paths[ i ] ) ) {
			media.owned.Append( paths[ i ] );
		} else {
			success = false;
			fileSystem->RemoveFileChecked( pending );
		}
	}
	return success;
}

static bool ExportCloakCube( flybyMedia_t &media ) {
	return ExportArenaCube( media, "textures/" + media.root + "/chrome2", "gfx/effects/chrome2" );
}

static bool ExportMasterMedia( flybyMedia_t &media ) {
	// CG_RegisterSounds registers these as global one-shots. The score
	// ducks while they play, so they cannot share its sound class.
	static const char *const stingers[] = { "goodsmall", "badsmall" };
	for ( const char *cue : stingers ) {
		const idStr		 member = idStr( "music/" ) + cue + ".mp3";
		const idStr		 wave	= "sound/" + media.root + "/" + cue + ".wav";
		assetReference_t source;
		if ( !media.assets.Find( member, source ) ||
			 !ExportResolvedSound( media.assets, source, wave, 2u * 1024u * 1024u, &media.output, &media.work ) ) {
			common->Warning( "jkxQ3Convert: missing arena stinger %s", member.c_str( ) );
			return false;
		}
		media.owned.Append( wave );
		media.sounds += outputNamespace.Assets( "music" ) + cue + "\n{\nglobal\nsoundClass 0\n" + wave + "\n}\n";
	}
	// Both mp.shader files use the rotating chrome environment stage.
	if ( !DeployableTexture( media, "chrome" ) ) {
		return false;
	}
	media.materials += media.root +
					   "/sightbubble\n{\nnoShadows\ntranslucent\n{\nblend gl_dst_color, gl_one\n"
					   "colored\ntexgen environmentTurb time * 200, 0.3, time * 0.6\nmap textures/" +
					   media.root + "/chrome.jpg\n}\n}\n";
	return true;
}

static bool SaberRunnerMP( flybyMedia_t &media, const runnerStage_t &stage, const char *path ) {
	const bool block = !idStr::Cmp( path, "saber/saber_block" );
	const bool cut	 = !idStr::Cmp( path, "saber/saber_cut" );
	if ( !SaberRunnerCount( stage.count[ 0 ], stage.count[ 1 ], stage.refCount, block, cut ) ) {
		return false;
	}
	media.effects += RunnerSparkBinding( stage, outputNamespace.academy );
	for ( int i = 0; i < stage.refCount; ++i ) {
		// Academy moved the common smoke graphs into volumetric/. Reuse
		// the same native child as spark_explosion, including its delay.
		const char *leaf = cut && !i ? "black_smoke" : "smoke";
		if ( block || cut ) {
			const idStr source = idStr( outputNamespace.academy ? "volumetric/" : "" ) + leaf;
			if ( stage.refs[ i ].Icmp( source ) ) {
				return false;
			}
			media.effects += "effect \"effects/" + media.root + "/" + leaf + "\" ";
		} else if ( !outputNamespace.academy && !stage.refs[ i ].Icmp( "blaster/flesh_impact" ) ) {
			media.effects += "effect \"effects/jk2/blaster/flesh_impact\" ";
		} else {
			return false;
		}
	}
	media.effects += "}\n";
	return true;
}

static bool ExportSaberGraphMP( flybyMedia_t &media, const char *path, int expected, idDict &images ) {
	runnerStage_t stages[ 5 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, idStr( "effects/" ) + path + ".efx", stages, count, media.work, true, false,
						   true ) ||
		 count != expected ) {
		return false;
	}
	const idStr name = outputNamespace.Assets( "effects" ) + path;
	media.effects	 = "effect " + name + "\n{\nsize 512\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.play ) {
			if ( !SaberRunnerMP( media, stage, path ) ) {
				return false;
			}
		} else if ( stage.sound ) {
			const idStr shader = idStr( outputNamespace.assets ) + "/" + path;
			if ( !RunnerAudio( media.assets, shader, stage.refs, stage.refCount, true, stage.lessAttenuation,
							   media.sounds, media.work, media.output, media.owned ) ) {
				return false;
			}
			RunnerSound( media.effects, stage, shader );
		} else {
			for ( int j = 0; j < stage.refCount; ++j ) {
				if ( !images.FindKey( stage.refs[ j ] ) ) {
					return false;
				}
			}
			if ( stage.model || stage.light || stage.shake ||
				 !RunnerExplosionParticle( media, stage, i, images, true, "" ) ) {
				return false;
			}
		}
	}
	media.effects += "}\n";
	return PublishSceneMedia( name + ".fx", media.effects.c_str( ), media.effects.Length( ), media.output,
							  media.owned );
}

static bool ExportSaberContactsMP( flybyMedia_t &media, idDict &images ) {
	images.Set( "gfx/misc/black_smoke", media.root + "/black_smoke" );
	if ( !ExportSaberGraphMP( media, "saber/saber_block", 4, images ) ) {
		return false;
	}
	if ( !outputNamespace.academy ) {
		if ( !media.Image( "/whiteglow", "gfx/effects/whiteglow.jpg" ) ) {
			return false;
		}
		images.Set( "gfx/effects/whiteGlow", media.root + "/whiteglow" );
		return ExportSaberGraphMP( media, "blaster/flesh_impact", 2, images ) &&
			   ExportSaberGraphMP( media, "saber/blood_sparks", 3, images ) &&
			   ExportSaberGraphMP( media, "saber/spark", 4, images );
	}
	// sabers.shader maps both glow stages to the second set of images.
	const char *const glows[] = { "orange_glow", "yellow_glow" };
	for ( const char *glow : glows ) {
		const idStr shader = idStr( "gfx/effects/sabers/" ) + glow;
		const idStr suffix = idStr( "/" ) + glow;
		if ( !media.Image( suffix, shader + "2.jpg" ) ) {
			return false;
		}
		images.Set( shader, media.root + suffix );
	}
	for ( int i = 1; i <= 2; ++i ) {
		const idStr suffix = va( "/exp01_%d", i );
		const idStr shader = "gfx/misc" + suffix;
		if ( !media.Image( suffix, shader + ".jpg" ) ) {
			return false;
		}
		images.Set( shader, media.root + suffix );
	}
	return ExportSaberGraphMP( media, "saber/saber_cut", 5, images ) &&
		   ExportSaberGraphMP( media, "saber/blood_sparks_mp", 2, images ) &&
		   ExportSaberGraphMP( media, "saber/blood_sparks_25_mp", 2, images ) &&
		   ExportSaberGraphMP( media, "saber/blood_sparks_50_mp", 2, images );
}

static bool ExportDeployables( flybyMedia_t &media ) {
	const bool				 academy = outputNamespace.academy;
	const char				*member	 = academy ? "effects/sparks/spark_explosion.efx" : "effects/spark_explosion.efx";
	runnerStage_t			 stages[ 5 ];
	int						 count;
	if ( !ReadRunnerGraph( media.assets, member, stages, count, media.work, true, false, true ) || count != 5 ||
		 !stages[ 0 ].line || !stages[ 1 ].tail || !stages[ 3 ].play || !stages[ 4 ].sound ||
		 stages[ 0 ].refCount != 2 || stages[ 0 ].refs[ 0 ].Icmp( "gfx/misc/spark" ) ||
		 stages[ 0 ].refs[ 1 ].Icmp( "gfx/misc/spark2" ) || stages[ 1 ].refCount != 1 ||
		 stages[ 1 ].refs[ 0 ].Icmp( "gfx/misc/spark" ) || stages[ 2 ].refCount != 1 ||
		 stages[ 2 ].refs[ 0 ].Icmp( "gfx/misc/steam" ) ) {
		return false;
	}
	const runnerStage_t &call  = stages[ 3 ];
	const runnerStage_t &sound = stages[ 4 ];
	if ( call.refCount != 2 || call.refs[ 0 ].Icmp( "black_smoke" ) || call.refs[ 1 ].Icmp( "smoke" ) ||
		 !RunnerSparkCount( call.count[ 0 ], call.count[ 1 ], call.refCount ) || sound.refCount != 1 ||
		 sound.refs[ 0 ].Icmp( "sound/effects/explode10.wav" ) ||
		 !RunnerAudio( media.assets, media.root + "/expire", sound.refs, sound.refCount, true, sound.lessAttenuation,
					   media.sounds, media.work, media.output, media.owned ) ||
		 !media.Audio( "/attach", "sound/weapons/detpack/stick.mp3" ) ||
		 !media.Audio( "/seeker", "sound/chars/seeker/misc/hiss.wav" ) ||
		 !media.Audio( "/medpac", "sound/items/use_bacta.wav" ) ||
		 !media.Audio( "/loop", "sound/movers/doors/forcefield_lp.wav", true ) ||
		 !media.Audio( "/on", "sound/movers/doors/forcefield_on.mp3" ) ||
		 !media.Audio( "/off", "sound/movers/doors/forcefield_off.mp3" ) ||
		 !media.Audio( "/damage", "sound/effects/bumpfield.mp3" ) || !media.Image( "/spark", "gfx/misc/spark.jpg" ) ||
		 !media.Image( "/spark2", "gfx/misc/spark2.jpg" ) || !media.Image( "/steam", "gfx/misc/steam.jpg" ) ||
		 !ExportSeekerSmoke( media ) || !ExportShieldMaterials( media ) || !ExportCarriedFlags( media ) ||
		 !ExportOrbitModels( media ) || !ExportMasterMedia( media ) ) {
		return false;
	}
	if ( academy && ( !ExportCloakCube( media ) || !media.Audio( "/jeton", "sound/chars/boba/jeton.wav" ) ||
					  !media.Audio( "/jethover", "sound/chars/boba/jethover.wav", true ) ||
					  !media.Audio( "/cloak", "sound/chars/shadowtrooper/cloak.wav" ) ||
					  !media.Audio( "/decloak", "sound/chars/shadowtrooper/decloak.wav" ) ) ) {
		return false;
	}
	const idStr &root = media.root;
	idStr		&fx	  = media.effects;

	// Keep the smoke child declarations independent. The scheduler samples
	// the count once, then a delay and a child for each actual invocation.
	idDict images;
	images.Set( "gfx/misc/spark", root + "/spark" );
	images.Set( "gfx/misc/spark2", root + "/spark2" );
	images.Set( "gfx/misc/steam", root + "/steam" );
	if ( !ExportSaberContactsMP( media, images ) ) {
		return false;
	}
	fx = "effect effects/" + root + "\n{\nsize 640\n";
	for ( int i = 0; i < 3; ++i ) {
		if ( !RunnerExplosionParticle( media, stages[ i ], i, images, true, "" ) ) {
			return false;
		}
	}
	fx += RunnerSparkBinding( call, academy );
	for ( int i = 0; i < call.refCount; ++i ) {
		fx += "effect \"effects/" + root + "/" + call.refs[ i ] + "\" ";
	}
	fx += "}\n";
	RunnerSound( fx, sound, root + "/expire" );
	fx += "}\n";
	if ( !ExportLimbSmoke( media ) ) {
		return false;
	}
	return media.Publish( true );
}

static void ExportArenaDeployables( const char *base ) {
	assetSet_t	  assets;
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 8u * 1024u * 1024u;
	idList<idStr> owned;
	flybyMedia_t  media = { assets, work, output, owned, idStr( outputNamespace.assets ) + "/deployables", "", "", "" };
	if ( !OpenSources( base, assets ) || !ExportDeployables( media ) ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: incomplete %s deployables", outputNamespace.assets );
		return;
	}
	common->Printf( "jkxQ3Convert: exported %s deployables\n", outputNamespace.assets );
}
