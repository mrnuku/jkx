// Copyright (C) 2026 JKX
#include "Q3RunnerDeath.inl"
#include "Q3RunnerLinked.inl"

// Both campaign AT-ST side cannons use a single graph for flesh and walls.
// The light, report and burn mark have independent cull ranges. In particular
// the flash can disappear well before the sound or smoke is out of range.
static bool ExportWalkerImpact( assetSet_t &assets, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr	  root = idStr( outputNamespace.assets ) + "/atst/side_main_impact";
	runnerStage_t stages[ 7 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, "effects/atst/side_main_impact.efx", stages, count, work, true, false, false, false,
						   false, true ) ||
		 count != 7 || !stages[ 2 ].light || !stages[ 4 ].shake || !stages[ 5 ].sound || !stages[ 6 ].decal ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	idStr		&fx	   = media.effects;
	fx				   = "effect effects/" + root + "\n{\nsize 512\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.light ) {
			RunnerParticle( fx, stage, i, "", false );
		} else if ( stage.shake ) {
			RotorPrimitive( fx, stage, i, "", false );
		} else if ( stage.sound ) {
			if ( !RunnerAudio( assets, root, stage.refs, stage.refCount, false, stage.lessAttenuation, media.sounds,
							   work, output, owned ) ) {
				return false;
			}
			RunnerSound( fx, stage, root );
		} else if ( stage.decal ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/damage/burnmark4" ) ||
				 !RunnerBurnMark( media, stage ) ) {
				return false;
			}
		} else {
			if ( stage.tail || stage.model || stage.refCount < 1 || stage.refCount > 4 ) {
				return false;
			}
			idStr		paths[ 4 ];
			const char *alternates[ 3 ] = { };
			for ( int j = 0; j < stage.refCount; ++j ) {
				const idStr suffix = va( "_s%d_%d", i, j );
				const idStr member = !stage.refs[ j ].Icmp( "effects/fire" )
										 ? idStr( "gfx/effects/fire.jpg" )
										 : stage.refs[ j ] + ( stage.alpha ? ".tga" : ".jpg" );
				if ( !media.Image( suffix, member, stage.alpha ) ) {
					return false;
				}
				paths[ j ] = root + suffix;
				if ( j ) {
					alternates[ j - 1 ] = paths[ j ].c_str( );
				}
			}
			RunnerParticle( fx, stage, i, paths[ 0 ], false, alternates );
		}
	}
	fx += "}\n";
	return media.Publish( true );
}

static bool ExportBoltCone( assetSet_t &assets, bool walker, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const char	 *path	= walker ? "atst/side_main_shot" : "bowcaster/shot";
	const idStr	  root	= idStr( outputNamespace.assets ) + "/" + path;
	const idStr	  model = "models/" + root + ".lwo";
	runnerStage_t stages[ 4 ];
	int			  count;
	// The walker reuses the Bowcaster graph with a different palette and taper.
	// The enhanced Bowcaster already owns its axial beam.
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, true,
						   true ) ||
		 count != 4 || !stages[ 0 ].line || !stages[ 1 ].line || stages[ 0 ].refCount != 1 ||
		 stages[ 0 ].refs[ 0 ].Icmp( walker ? "gfx/effects/rorangeShot" : "gfx/effects/greenShot" ) ||
		 stages[ 1 ].refCount != 1 || stages[ 1 ].refs[ 0 ].Icmp( "gfx/effects/whiteGlow" ) ) {
		return false;
	}
	const runnerStage_t &glow = stages[ 2 ];
	const runnerStage_t &cone = stages[ 3 ];
	if ( glow.line || glow.ring || glow.refCount != 1 || glow.refs[ 0 ].Icmp( "gfx/effects/whiteGlow" ) || !cone.ring ||
		 !cone.alpha || cone.refCount != 1 || cone.refs[ 0 ].Icmp( walker ? "gfx/effects/jet4" : "gfx/effects/jet3" ) ||
		 cone.sizeCurve.flags || cone.nearCurve.flags || cone.lengthCurve.flags || cone.size[ 0 ] != 0 ||
		 cone.size[ 1 ] != 0 ) {
		return false;
	}
	idStr materials;
	if ( !PanelImage( assets, root, "", walker ? "gfx/effects/jet4.tga" : "gfx/effects/jet3.tga", "blend",
					  "vertexColor", materials, work, output, owned ) ||
		 !materials.Replace( "\nclamp\n", "\nscroll time, 0\n" ) ||
		 !PanelImage( assets, root, "_glow", "gfx/effects/whiteglow.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 ( walker && !PanelImage( assets, root, "_line", "gfx/effects/rorange_shot.tga", "blend", "vertexColor",
								  materials, work, output, owned ) ) ) {
		return false;
	}
	idStr fx;
	for ( int arena = 0; arena < ( walker ? 1 : 2 ); ++arena ) {
		fx += "effect effects/" + root + ( arena ? "_mp" : "" ) + ( walker ? "\n{\nsize 128\n" : "\n{\nsize 32\n" );
		if ( walker ) {
			RunnerLine( fx, stages[ 0 ], 0, root + "_line", false, NULL, false );
			RunnerLine( fx, stages[ 1 ], 1, root + "_glow", false, NULL, false );
		}
		RunnerParticle( fx, glow, 0, root + "_glow", arena != 0 );
		RunnerBurst( fx, cone, "cone", 0 );
		// Outcast CCylinder::Cull never discards the shell, even in MP.
		fx += va( "\nmodel { duration %g,%g ravenCylinder ( 1 1 %d ) material \"%s\" model \"%s\"\n"
				  "start { size { box %g,%g,1,%g,%g,1 } ",
				  cone.life[ 0 ] * .001f, cone.life[ 1 ] * .001f, outputNamespace.academy ? 16 : 0, root.c_str( ),
				  model.c_str( ), cone.length[ 0 ], cone.nearRadius[ 0 ], cone.length[ 1 ], cone.nearRadius[ 1 ] );
		RunnerVector( fx, "position", cone.origin );
		fx += "} } }\n}\n";
	}
	return ( !walker || ExportWalkerImpact( assets, work, output, owned ) ) &&
		   RunnerRing( model, root, 1, 0, work, output, owned ) &&
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

// The item projector and both campaign spotlights share a cylinder
// and five flares. Each graph supplies its own size, tint and timing.
static bool ExportLightCone( assetSet_t &assets, bool item, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const bool	  spotlight = !item && !outputNamespace.academy;
	const char	 *path		= item ? "mp/itemcone" : spotlight ? "env/light_cone" : "rockettrooper/light_cone";
	const idStr	  root	= idStr( outputNamespace.assets ) + "/" + path;
	const idStr	  model = "models/" + root + ".lwo";
	runnerStage_t stages[ 6 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, false, true,
						   true ) ||
		 count != 6 ) {
		return false;
	}
	const runnerStage_t &cone = stages[ 0 ];
	if ( !cone.ring || cone.refCount != 1 || cone.refs[ 0 ].Icmp( "gfx/effects/light_cone" ) || cone.sizeCurve.flags ||
		 cone.nearCurve.flags || cone.lengthCurve.flags || cone.alphaCurve.flags || cone.rgbCurve.flags ||
		 ( spotlight ? cone.size[ 0 ] <= 0 || cone.size[ 1 ] < cone.size[ 0 ] : cone.size[ 0 ] != cone.size[ 1 ] ) ||
		 cone.nearRadius[ 0 ] != cone.nearRadius[ 1 ] || cone.length[ 0 ] != cone.length[ 1 ] ) {
		return false;
	}
	idStr materials;
	// Both retail shaders counter-scroll two additive passes on the shell.
	idStr image = "textures/" + root + ".jpg";
	if ( !BindSceneImage( assets, "gfx/effects/light_cone.jpg", image, work, output, owned ) ) {
		return false;
	}
	materials = root +
				"\n{\nnoShadows\ntranslucent\ntwoSided\n"
				"{\nblend add\nmap " +
				image +
				"\nvertexColor\nscale 3, 1\nscroll time * 0.3, 0\n}\n"
				"{\nblend add\nmap " +
				image + "\nvertexColor\nscale 4, 1\nscroll time * -0.1, 0\n}\n}\n";
	if ( !PanelImage( assets, root, "_flare", "gfx/effects/whiteflare.jpg", "add", "vertexColor", materials, work,
					  output, owned ) ) {
		return false;
	}
	const float extent = Max( 192.0f, idMath::Fabs( cone.length[ 0 ] ) + cone.size[ 1 ] );
	idStr		fx	   = "effect effects/" + root + va( "\n{\nsize %g\n", extent );
	RunnerBurst( fx, cone, "cone", 0 );
	fx += va( "\nmodel { duration %g,%g blend add ravenCylinder ( 1 1 %d ) material \"%s\" model \"%s\"\n",
			  cone.life[ 0 ] * .001f, cone.life[ 1 ] * .001f, outputNamespace.academy ? 16 : 0, root.c_str( ),
			  model.c_str( ) );
	if ( spotlight ) {
		// env/light_cone samples only the far radius (90..91). A uniform
		// scale would also pulse the four-unit lens on the rotating gun.
		fx += va( "ravenSizeCurve 0 0 0 start { size { box %g,%.9g,1,%g,1,1 } ", cone.length[ 0 ],
				  cone.size[ 0 ] / cone.size[ 1 ], cone.length[ 0 ] );
	} else {
		fx += va( "start { size { point %g,1,1 } ", cone.length[ 0 ] );
	}
	fx += va( "fade { box %g,%g } ", cone.fade[ 0 ], cone.fade[ 1 ] );
	RunnerVector( fx, "tint", cone.tint );
	fx += "} } }\n";
	for ( int i = 1; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.ring || stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/effects/whiteFlare" ) ) {
			return false;
		}
		RunnerParticle( fx, stage, i, root + "_flare", item, NULL, stage.oriented );
	}
	fx += "}\n";
	return RunnerRing( model, root, cone.nearRadius[ 0 ], cone.size[ 1 ], work, output, owned ) &&
		   PublishSharedSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output,
									owned ) &&
		   PublishSharedSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportGeneratorRings( assetSet_t &assets, const idStr &root, uint64_t &work, uint64_t &output,
								  idList<idStr> &owned ) {
	runnerStage_t stages[ 2 ];
	int			  count;
	idStr		  materials;
	if ( !ReadRunnerGraph( assets, "effects/misc/genrings.efx", stages, count, work, false, false, false, true ) ||
		 count != 2 || !RunnerScroll( assets, root, false, materials, work, output, owned ) ) {
		return false;
	}
	const idStr material = root + "_forward";
	const idStr model	 = "models/" + root + ".lwo";
	idStr		fx		 = "effect effects/" + root + "\n{\nsize 256\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		// UpdateSize/UpdateSize2 retain the start radii with no flags,
		// even though both endpoints and a parameter are present.
		if ( !stage.ring || stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/misc/ftailside_c" ) ||
			 stage.sizeCurve.flags || stage.nearCurve.flags || stage.lengthCurve.flags ||
			 stage.rgbCurve.flags != runnerCurve_t::LINEAR ||
			 stage.alphaCurve.flags != ( runnerCurve_t::LINEAR | runnerCurve_t::RANDOMIZE ) ||
			 stage.size[ 0 ] != stage.size[ 1 ] || stage.nearRadius[ 0 ] != stage.nearRadius[ 1 ] ||
			 stage.size[ 0 ] != stages[ 0 ].size[ 0 ] || stage.nearRadius[ 0 ] != stages[ 0 ].nearRadius[ 0 ] ||
			 stage.length[ 0 ] != stage.length[ 1 ] ) {
			return false;
		}
		RunnerBurst( fx, stage, "generator", i );
		fx += va( "\nmodel { duration %g,%g blend add ravenCylinder ( 1 1 16 ) ravenAlphaCurve 17 0 0 "
				  "material \"%s\" model \"%s\"\nstart { size { point %g,1,1 } ",
				  stage.life[ 0 ] * .001f, stage.life[ 1 ] * .001f, material.c_str( ), model.c_str( ),
				  stage.length[ 0 ] );
		RunnerVector( fx, "position", stage.origin );
		RunnerVector( fx, "tint", stage.tint );
		fx += va( "fade { box %g,%g } }\nmotion { tint { envelope linear } fade { envelope linear } }\nend { ",
				  stage.fade[ 0 ], stage.fade[ 1 ] );
		RunnerVector( fx, "tint", stage.tintEnd );
		fx += va( "fade { box %g,%g } } } }\n", stage.fadeEnd[ 0 ], stage.fadeEnd[ 1 ] );
	}
	fx += "}\n";
	return RunnerRing( model, material, stages[ 0 ].nearRadius[ 0 ], stages[ 0 ].size[ 0 ], work, output, owned ) &&
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

// The vbolt lines have traceImpactFx and usePhysics but no org2fromTrace
// or relative attachment. FxScheduler and CLine::Update both leave these
// endpoints alone, so the registered env/btend child never plays.
static bool ExportRunnerVBolt( assetSet_t &assets, const idStr &root, uint64_t &work, uint64_t &output,
							   idList<idStr> &owned ) {
	runnerStage_t stages[ 6 ];
	int			  count;
	idStr		  materials;
	const idStr	  material = root + "_forward";
	const idStr	  line	   = root + "_line";
	const idStr	  model	   = "models/" + root + ".lwo";
	idStr		  bolt	   = "textures/" + root + "_bolt.tga";
	idStr		  glow	   = "textures/" + root + "_glow.tga";
	if ( !ReadRunnerGraph( assets, "effects/env/vbolt.efx", stages, count, work, false, false, true, true ) ||
		 count != 6 || !RunnerScroll( assets, root, false, materials, work, output, owned ) ||
		 !BindSceneImage( assets, "gfx/misc/bolt1_green.tga", bolt, work, output, owned ) ||
		 !BindSceneImage( assets, "gfx/misc/blueline1_green.tga", glow, work, output, owned ) ) {
		return false;
	}
	// gfx2.shader has two independently scrolling passes, neither using
	// vertex color. Only the second pass uses the source image alpha.
	materials += line + "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + bolt +
				 "\nscroll 0, time * -5\n}\n{\nblend gl_src_alpha, gl_one\nmap " + glow +
				 "\nscroll 0, time * -3\n}\n}\n";
	idStr fx = "effect effects/" + root + "\n{\nsize 3072\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.refCount != 1 ) {
			return false;
		}
		if ( i < 2 ) {
			if ( !stage.line || stage.traceEnd || stage.refs[ 0 ].Icmp( "gfx/misc/vbolt" ) ||
				 stage.impactFx.Icmp( "env/btend" ) ) {
				return false;
			}
			RunnerLine( fx, stage, i, line, false, NULL, false );
			continue;
		}
		if ( !stage.ring || stage.refs[ 0 ].Icmp( "gfx/misc/ftailside_c" ) ||
			 stage.sizeCurve.flags != runnerCurve_t::LINEAR || stage.nearCurve.flags != runnerCurve_t::LINEAR ||
			 stage.lengthCurve.flags != runnerCurve_t::LINEAR || stage.rgbCurve.flags != runnerCurve_t::LINEAR ||
			 stage.alphaCurve.flags != runnerCurve_t::LINEAR || stage.size[ 0 ] != stage.size[ 1 ] ||
			 stage.sizeEnd[ 0 ] != stage.sizeEnd[ 1 ] || stage.length[ 0 ] != stage.length[ 1 ] ||
			 stage.lengthEnd[ 0 ] != stage.lengthEnd[ 1 ] ) {
			return false;
		}
		for ( int j = 0; j < 2; ++j ) {
			if ( stage.size[ j ] != stage.nearRadius[ j ] || stage.sizeEnd[ j ] != stage.nearEnd[ j ] ) {
				return false;
			}
		}
		// Unit shell, X is length and the equal radial axes expand
		// independently of the contracting length.
		RunnerBurst( fx, stage, "ring", i );
		fx += va( "\nmodel { duration %g,%g blend add ravenCylinder ( 1 1 16 ) material \"%s\" model \"%s\"\n"
				  "start { size { point %g,%g,%g } fade { box %g,%g } ",
				  stage.life[ 0 ] * .001f, stage.life[ 1 ] * .001f, material.c_str( ), model.c_str( ),
				  stage.length[ 0 ], stage.size[ 0 ], stage.size[ 0 ], stage.fade[ 0 ], stage.fade[ 1 ] );
		RunnerVector( fx, "position", stage.origin );
		RunnerVector( fx, "tint", stage.tint );
		fx +=
			va( "}\nmotion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
				"end { size { point %g,%g,%g } fade { box %g,%g } ",
				stage.lengthEnd[ 0 ], stage.sizeEnd[ 0 ], stage.sizeEnd[ 0 ], stage.fadeEnd[ 0 ], stage.fadeEnd[ 1 ] );
		RunnerVector( fx, "tint", stage.tintEnd );
		fx += "} } }\n";
	}
	fx += "}\n";
	return RunnerRing( model, material, 1, 1, work, output, owned ) &&
		   PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportRunnerPool( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	runnerStage_t stages[ 6 ];
	int			  count;
	idStr		  materials;
	idStr		  pool	  = "textures/" + root + "_pool.jpg";
	idStr		  glitter = "textures/" + root + "_static.jpg";
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, false,
						   true ) ||
		 count != 6 || stages[ 5 ].ring || stages[ 5 ].refCount != 1 ||
		 stages[ 5 ].refs[ 0 ].Icmp( "gfx/effects/whiteFlare" ) ||
		 !BindSceneImage( assets, "gfx/effects/pool1.jpg", pool, work, output, owned ) ||
		 !BindSceneImage( assets, "gfx/effects/static2.jpg", glitter, work, output, owned ) ||
		 !PanelImage( assets, root, "_flare", "gfx/effects/whiteflare.jpg", "add", "vertexColor", materials, work,
					  output, owned ) ) {
		return false;
	}
	// Both pool shaders use the same image. Their sin waves have a zero
	// frequency, so the authored phase alone determines the brightness.
	const char *shaders[] = { "pool1", "pool2", "pool_static" };
	for ( int i = 0; i < 3; ++i ) {
		const idStr material = root + "_" + shaders[ i ];
		if ( !RunnerRing( "models/" + material + ".lwo", material, 1, 1, work, output, owned ) ) {
			return false;
		}
		materials += material + "\n{\nnoShadows\ntwoSided\ntranslucent\n{\n";
		if ( i == 2 ) {
			materials += "blend gl_dst_color, gl_one\nmap " + glitter +
						 "\ncolor 0.7, 0.7, 0.3, 1\nscroll time * -0.02, 0\nscale 7, 3\n";
		} else {
			const float intensity = 0.7f + 0.3f * idMath::Sin( ( i ? 0.7f : 0.6f ) * idMath::TWO_PI );
			materials += va( "blend add\nmap %s\nrgb %g\nscroll time * %g, 0\nscale %d, 1\n", pool.c_str( ), intensity,
							 i ? 0.1 : 0.03, i ? 3 : 5 );
		}
		materials += "}\n}\n";
	}
	idStr fx = "effect effects/" + root + "\n{\nsize 1024\n";
	for ( int i = 0; i < count - 1; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( !stage.ring || stage.refCount != 1 || stage.nearCurve.flags || stage.rgbCurve.flags ||
			 ( stage.alphaCurve.flags && stage.alphaCurve.flags != runnerCurve_t::RANDOMIZE ) ||
			 ( stage.sizeCurve.flags & ~runnerCurve_t::WAVE ) || ( stage.lengthCurve.flags & ~runnerCurve_t::WAVE ) ||
			 stage.sizeCurve.parm[ 0 ] != stage.sizeCurve.parm[ 1 ] ||
			 stage.lengthCurve.parm[ 0 ] != stage.lengthCurve.parm[ 1 ] ) {
			return false;
		}
		idStr material;
		for ( const char *shader : shaders ) {
			if ( !stage.refs[ 0 ].Icmp( idStr( "gfx/effects/" ) + shader ) ) {
				material = root + "_" + shader;
			}
		}
		if ( material.IsEmpty( ) ) {
			return false;
		}
		// The shaders do not sample vertex alpha. Size2 stays fixed, even
		// when an end radius is supplied, while the other axes can pulse.
		RunnerBurst( fx, stage, "pool", i );
		fx +=
			va( "\nmodel { duration %g,%g blend add ravenCylinder ( 1 1 0 ) material \"%s\" model \"models/%s.lwo\"\n",
				stage.life[ 0 ] * .001f, stage.life[ 1 ] * .001f, material.c_str( ), material.c_str( ) );
		char directive[ 96 ];
		stage.sizeCurve.WriteDirective( directive, "ravenSizeCurve", false );
		fx += directive;
		stage.lengthCurve.WriteDirective( directive, "ravenLengthCurve", false );
		fx += directive;
		fx += "start { ";
		RunnerVector( fx, "position", stage.origin );
		fx += va( "size { box %g,%g,%g,%g,%g,%g } }\nmotion { size { envelope linear } }\n", stage.length[ 0 ],
				  stage.size[ 0 ], stage.nearRadius[ 0 ], stage.length[ 1 ], stage.size[ 1 ], stage.nearRadius[ 1 ] );
		fx += va( "end { size { box %g,%g,%g,%g,%g,%g } } } }\n", stage.lengthEnd[ 0 ], stage.sizeEnd[ 0 ],
				  stage.nearRadius[ 0 ], stage.lengthEnd[ 1 ], stage.sizeEnd[ 1 ], stage.nearRadius[ 1 ] );
	}
	RunnerParticle( fx, stages[ 5 ], 5, root + "_flare", false );
	fx += "}\n";
	return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportRunnerTube( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	runnerStage_t stages[ 9 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, true ) ||
		 !count ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( !media.Image( "_flare", "gfx/effects/whiteflare.jpg" ) ) {
		return false;
	}
	const idStr material = root + "_flare";
	media.effects		 = "effect effects/" + root + "\n{\nsize 128\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( !RunnerTubeStage( count, i, stage.line ) || stage.sound || stage.light || stage.refCount != 1 ||
			 stage.refs[ 0 ].Icmp( "gfx/effects/whiteFlare" ) ) {
			return false;
		}
		if ( stage.line ) {
			// Raven's origin2 is local to the emitter, not to the start
			// point. Preserve both offsets through the runner's UP axis.
			RunnerLine( media.effects, stage, i, material, false, NULL, false, true );
		} else {
			RunnerParticle( media.effects, stage, i, material, false );
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}

// Catalog only the graphs referenced by fx_runner entities. An
// unsupported declaration can still own targets or deal radius damage.
static bool ExportRunnerMedia( const char *base, const entityView_t &entities, assetSet_t &assets, const char *stem,
							   bool multiplayer, const campaignRunners_t &campaign, idList<mapVolumeCue_t> &cues,
							   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	enum graph_t {
		PARTICLES,
		SMOKE,
		TRACE_BEAM,
		ELECTRICITY,
		ARC,
		SPARK_CALLS,
		BOLT,
		FLASH_ARC,
		BEAM_TRAIL,
		DOME,
		TRACTOR,
		SHIELD,
		EXPLOSION,
		BLAST,
		SPARK,
		ION,
		ION_EXPLOSION,
		SHOT_SPRAY,
		CAMPAIGN_EFFECT,
		PROBE_HEAD,
		PROBE_EXPLOSION,
		GENERATOR_RINGS,
		VBOLT,
		POOL,
		DROID_EXPLOSION,
		MOVING_MODEL,
		CHUNK_BURST,
		METEOR,
		TUBE,
		SPLASH,
		PARTICLE_GRAPH
	};

	struct entry_t {
		const char *path;
		graph_t		graph;
		bool		outcast;
		bool		academy;
		bool		campaignOnly = false;
	};

	static const entry_t graphs[]			= { { "env/small_fire", PARTICLES, true, true },
												{ "large_steam", PARTICLES, true, false },
												{ "pressurized_steam", PARTICLES, true, false },
												{ "mp/laser", TRACE_BEAM, true, false },
												{ "env/small_fire_LOD", PARTICLES, false, true },
												{ "env/small_fire_red", PARTICLES, false, true },
												{ "env/small_fire_green", PARTICLES, false, true },
												{ "env/small_fire_blue", PARTICLES, false, true },
												{ "chunks/dustFall", PARTICLES, false, true },
												{ "mp/crystalbeamred", TRACE_BEAM, false, true },
												{ "env/dome", DOME, false, true },
												{ "env/red_cyc", SHIELD, false, true },
												{ "explosions/explosion2", EXPLOSION, false, true },
												{ "env/ion_cannon", ION, false, true },
												{ "env/fire_wall", CAMPAIGN_EFFECT, false, true, true },
												{ "env/waterfall_mist", CAMPAIGN_EFFECT, false, true, true },
												{ "env/waterfall_splash", CAMPAIGN_EFFECT, false, true, true },
												{ "env/ion_cannon_explosion", ION_EXPLOSION, true, true, true },
												{ "explosion2", EXPLOSION, true, false, true },
												{ "volumetric/large_steam", PARTICLES, false, true, true },
												{ "volumetric/pressurized_steam", PARTICLES, false, true, true },
												{ "volumetric/steam", PARTICLES, false, true, true },
												{ "volumetric/dust_cloud", PARTICLES, false, true, true },
												{ "volumetric/large_fast_steam2", PARTICLES, false, true, true },
												{ "env/fire", PARTICLES, true, true, true },
												{ "env/mini_flamejet", PARTICLES, true, true, true },
												{ "env/mini_flamejet2", PARTICLES, true, false, true },
												{ "bespin/flamejet", PARTICLES, true, true, true },
												{ "bespin/dust", PARTICLES, true, true, true },
												{ "bespin/small_dust", PARTICLES, true, false, true },
												{ "air_vent_dust", PARTICLES, true, false, true },
												{ "env/water_mist", PARTICLES, true, true, true },
												{ "env/coolant", PARTICLES, true, false, true },
												{ "env/green_shot_spray", SHOT_SPRAY, true, false, true },
												{ "env/red_shot_spray", SHOT_SPRAY, true, true, true },
												{ "env/electricity", ELECTRICITY, true, true },
												{ "smoke", SMOKE, true, false, true },
												{ "volumetric/droid_smoke", SMOKE, false, true, true },
												{ "black_smoke", SMOKE, true, false, true },
												{ "probehead", PROBE_HEAD, true, false },
												{ "chunks/probehead", PROBE_HEAD, false, true },
												{ "cinematics/tiny_tractor_beam", TRACTOR, false, true },
												{ "ships/tractor_beam", TRACTOR, false, true },
												{ "spark", SPARK, true, false },
												{ "sparks/spark", SPARK, false, true },
												{ "sparks/spark_light", SPARK, false, true, true },
												{ "sparks/bluesparks_w_sound", SPARK, false, true },
												{ "env/impact_dust", PARTICLES, true, true },
												{ "large_fast_steam2", PARTICLES, true, false },
												{ "volumetric/byss_air", PARTICLES, false, true },
												{ "droidexplosion1", DROID_EXPLOSION, true, false },
												{ "explosions/probeexplosion1", PROBE_EXPLOSION, false, true },
												{ "explosions/droidexplosion1", DROID_EXPLOSION, false, true },
												{ "misc/genrings", GENERATOR_RINGS, false, true, true },
												{ "env/vbolt", VBOLT, false, true, true },
												{ "env/pool", POOL, true, false, true },
												{ "env/pool2", POOL, true, false, true },
												{ "explosions/wedge_explosion1", EXPLOSION, false, true, true },
												{ "explosion1", BLAST, true, false, true },
												{ "explosions/explosion1", EXPLOSION, false, true, true },
												{ "bluesparks", SPARK, true, false, true },
												{ "sparks/bluesparks", SPARK, false, true, true },
												{ "sparks/spark_nosnd", SPARK, false, true, true },
												{ "volumetric/steam_jet", EXPLOSION, false, true, true },
												{ "black_smoke2", PARTICLES, true, false, true },
												{ "env/huge_explosion", BLAST, true, false, true },
												{ "explosions/hugeexplosion1", EXPLOSION, false, true, true },
												{ "env/powerbolt", EXPLOSION, false, true, true },
												{ "env/powerbolt_long", EXPLOSION, false, true, true },
												{ "env/spout", PARTICLES, false, true, true },
												{ "lightning", ARC, true, false, true },
												{ "env/huge_lightning", ARC, true, false, true },
												{ "env/mini_beam", ARC, true, false, true },
												{ "env/kejim_bolts", ARC, true, false, true },
												{ "env/small_electricity", ARC, true, true, true },
												{ "env/small_electricity2", ARC, false, true, true },
												{ "env/beam", BEAM_TRAIL, true, true, true },
												{ "env/tie_death", MOVING_MODEL, true, false, true },
												{ "env/rockfall_noshake", MOVING_MODEL, false, true, true },
												{ "small_chunks", CHUNK_BURST, true, false, true },
												{ "smaller_chunks", CHUNK_BURST, true, false, true },
												{ "chunks/rock_falling", CHUNK_BURST, false, true, true },
												{ "doom/one_sec_light_pulse", EXPLOSION, true, false, true },
												{ "env/quake_small", EXPLOSION, false, true, true },
												{ "env/meteor", METEOR, true, false, true },
												{ "env/meteor_big", METEOR, true, false, true },
												{ "env/lava_splurt", EXPLOSION, true, true, true },
												{ "env/med_explode", CAMPAIGN_EFFECT, true, false, true },
												{ "env/smoke_wall", EXPLOSION, true, false, true },
												{ "env/slime_pour", SPLASH, true, false, true },
												{ "env/thruster", SPLASH, true, false, true },
												{ "env/water_spout", SPLASH, true, false, true },
												{ "env/water_spout2", SPLASH, true, false, true },
												{ "env/water_spout_noimp", EXPLOSION, true, false, true },
												{ "env/water_drops", SPLASH, false, true, true },
												{ "doom/drip", SPLASH, true, false, true },
												{ "env/water_drops_steam", SPLASH, false, true, true },
												{ "env/beam_cairn", BEAM_TRAIL, true, false, true },
												{ "env/beam_cairn2", BEAM_TRAIL, true, false, true },
												{ "spark_light", SPARK, true, false, true },
												{ "ships/ship_explosion2", EXPLOSION, false, true, true },
												{ "explosions/fighter_explosion2", EXPLOSION, false, true, true },
												{ "ships/tiebomber_explosion2", EXPLOSION, false, true, true },
												{ "env/flame_jet", EXPLOSION, false, true, true },
												{ "env/lava_flow2", EXPLOSION, false, true, true },
												{ "env/lavacool", EXPLOSION, false, true, true },
												{ "env/sand_dive", EXPLOSION, false, true, true },
												{ "volumetric/t3_rift_steam1", EXPLOSION, false, true, true },
												{ "cinematics/takeoff", EXPLOSION, false, true, true },
												{ "env/yavin_force", BEAM_TRAIL, true, false, true },
												{ "env/mine_ore", PARTICLE_GRAPH, true, false, true },
												{ "mouseexplosion1", EXPLOSION, true, false, true },
												{ "cinematics/hugesparks", EXPLOSION, true, false, true },
												{ "kejim/radiation", EXPLOSION, true, false, true },
												{ "env/waterspray", SPLASH, false, true, true },
												{ "world/waterfall3", EXPLOSION, false, true, true },
												{ "env/tgas_4emit", EXPLOSION, false, true, true },
												{ "misc/possession", EXPLOSION, false, true, true },
												{ "ships/wedge_bomb", EXPLOSION, false, true, true },
												{ "volumetric/black_smoke2", EXPLOSION, false, true, true },
												{ "explosions/wall_break", EXPLOSION, false, true, true },
												{ "explosions/hugeexplosion3", PROBE_EXPLOSION, false, true, true },
												{ "chunks/chain", EXPLOSION, false, true, true },
												{ "spark_explosion", SPARK_CALLS, true, false, true },
												{ "saber/blood_sparks", SPARK_CALLS, true, false, true },
												{ "env/shaft_core", FLASH_ARC, true, false, true },
												{ "force/lightning", FLASH_ARC, false, true, true },
												{ "env/veryelectric", ARC, false, true, true },
												{ "env/tractor_beam", ARC, false, true, true },
												{ "env/lbolt1", BOLT, false, true, true },
												{ "env/hevil_bolt", BOLT, false, true, true },
												{ "env/tasbolt", BOLT, false, true, true },
												{ "env/tasbolt1", BOLT, false, true, true },
												{ "env/fire_wall", EXPLOSION, true, false, true },
												{ "kejim/tube1", TUBE, true, false, true },
												{ "kejim/tube2", TUBE, true, false, true },
												{ "kejim/tube3", TUBE, true, false, true },
												{ "tripmine/explosion", EXPLOSION, true, true } };
	const int			 total				= sizeof( graphs ) / sizeof( graphs[ 0 ] );
	int					 published[ total ] = { };
	idDict				 simpleIndices;
	idList<int>			 simpleChoices;
	// The large and ion blasts use the same animated sheets and projected mark.
	// Keep one material bank per map, with a separate graph for each runner type.
	const idStr	 runnerRoot = idStr( outputNamespace.assets ) + "/" + stem + "_runner";
	flybyMedia_t blasts		= { assets, work, output, owned, runnerRoot, "", "", "" };
	blastBank_t	 bank;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "fx_runner" ) ||
			 ScriptOwnsRunner( multiplayer, campaign.entries.Ptr( ), campaign.entries.Num( ), i ) ) {
			continue;
		}
		char file[ 512 ];
		if ( !entities.CopyAssetValue( entities.EffectRunnerFile( i, multiplayer ), file, sizeof( file ) ) ) {
			return false;
		}
		idStr path = file + ( idStr::Icmpn( file, "effects/", 8 ) == 0 ? 8 : 0 );
		if ( path.Length( ) >= 4 && !path.Right( 4 ).Icmp( ".efx" ) ) {
			path.StripFileExtension( );
		}
		int index = 0;
		for ( ; index < total; ++index ) {
			const entry_t &candidate = graphs[ index ];
			if ( multiplayer && candidate.campaignOnly ) {
				continue;
			}
			if ( ( outputNamespace.academy ? candidate.academy : candidate.outcast ) && !path.Icmp( candidate.path ) ) {
				break;
			}
		}
		const entry_t  simple  = { NULL, PARTICLES, true, true };
		const entry_t &entry   = index == total ? simple : graphs[ index ];
		idStr		   root	   = runnerRoot + va( "_%d", index );
		int			   choices = 0;
		if ( index == total ) {
			char member[ 512 ];
			if ( !path.IsEmpty( ) && archiveView_t::Normalize( "effects/" + path + ".efx", member ) ) {
				int slot = simpleIndices.GetInt( member, "-1" );
				if ( slot < 0 ) {
					slot = simpleChoices.Append( 0 );
					simpleIndices.SetInt( member, slot );
					root = runnerRoot + va( "_efx%d", slot );
					if ( !ExportSimpleRunner( assets, root, member, multiplayer, work, output, owned,
											  simpleChoices[ slot ] ) ) {
						return false;
					}
				}
				root	= runnerRoot + va( "_efx%d", slot );
				choices = simpleChoices[ slot ];
			}
			if ( !choices ) {
				common->Warning( "jkxQ3Convert: %s runner %d has %s fxFile '%s'", stem, i,
								 *file ? "unsupported" : "missing", file );
				if ( campaign.requiredEffects.FindIndex( i ) >= 0 ) {
					return false;
				}
				continue;
			}
		} else if ( entry.graph == CAMPAIGN_EFFECT ) {
			// ExportAcademyCampaign and the Outcast medium explosion
			// already provide these effect declarations.
			root = idStr( outputNamespace.assets ) + "/" + ( entry.path + 4 );
		}
		if ( index < total ) {
			choices = published[ index ];
		}
		if ( !choices ) {
			choices = 1;
			bool ok = false;
			switch ( entry.graph ) {
				case PARTICLE_GRAPH:
					ok = ExportSimpleRunner( assets, root, idStr( "effects/" ) + entry.path + ".efx", multiplayer,
											 work, output, owned, choices ) && choices > 0;
					break;
				case SPLASH:
					ok = ExportRunnerSplash( assets, root, entry.path, work, output, owned );
					break;
				case TUBE:
					ok = ExportRunnerTube( assets, root, entry.path, work, output, owned );
					break;
				case METEOR:
					ok = ExportRunnerMeteor( base, assets, root, entry.path, work, output, owned );
					break;
				case CHUNK_BURST:
					ok = ExportRunnerChunks( base, assets, root, entry.path, work, output, owned );
					break;
				case MOVING_MODEL:
					ok = ExportMovingRunner( base, assets, root, entry.path, work, output, owned );
					break;
				case POOL:
					ok = ExportRunnerPool( assets, root, entry.path, work, output, owned );
					break;
				case VBOLT:
					ok = ExportRunnerVBolt( assets, root, work, output, owned );
					break;
				case GENERATOR_RINGS:
					ok = ExportGeneratorRings( assets, root, work, output, owned );
					break;
				case PROBE_HEAD:
					ok = ExportRunnerHead( base, assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case CAMPAIGN_EFFECT:
					ok = true;
					break;
				case BLAST:
				case ION_EXPLOSION: {
					if ( !outputNamespace.academy ) {
						const idStr suffix = va( "_%d%s", index, entry.graph == ION_EXPLOSION ? "_explode" : "" );
						ok = RunnerBlast( blasts, bank, entry.path, suffix, multiplayer ) &&
							 PublishSceneMedia( "effects/" + runnerRoot + suffix + ".fx", blasts.effects.c_str( ),
												blasts.effects.Length( ), output, owned );
						break;
					}
					idStr materials;
					idStr sounds;
					ok = IonExplosionEffect( assets, root, sounds, materials, work, output, owned, multiplayer ) &&
						 PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ),
											output, owned ) &&
						 PublishSceneMedia( RunnerSoundBank( root ), sounds.c_str( ), sounds.Length( ), output, owned );
					break;
				}
				case PARTICLES:
				case SMOKE:
					ok = ExportRunnerParticles( assets, root, idStr( "effects/" ) + entry.path + ".efx", choices, work,
												output, owned, entry.graph == SMOKE, multiplayer );
					break;
				case SHOT_SPRAY:
					ok = ExportRunnerSpray( assets, root, entry.path, choices, work, output, owned );
					break;
				case ELECTRICITY:
					ok = ExportRunnerElectricity( assets, root, multiplayer, work, output, owned );
					break;
				case ARC:
					ok = ExportRunnerArcs( assets, root, entry.path, work, output, owned );
					break;
				case SPARK_CALLS:
					ok = ExportRunnerSparkCalls( assets, root, entry.path, work, output, owned );
					break;
				case BOLT:
					ok = ExportRunnerBolt( assets, root, entry.path, work, output, owned );
					break;
				case FLASH_ARC:
					ok = ExportRunnerFlashArc( assets, root, entry.path, work, output, owned );
					break;
				case BEAM_TRAIL:
					ok = ExportRunnerBeamTrail( assets, root, entry.path, work, output, owned );
					break;
				case TRACE_BEAM:
					ok = ExportRunnerBeam( assets, root, work, output, owned );
					break;
				case TRACTOR:
					ok = ExportRunnerTractor( assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case DOME:
				case SHIELD:
					ok = ExportRunnerSky( assets, root, entry.graph == DOME, multiplayer, work, output, owned );
					break;
				case DROID_EXPLOSION:
					ok = ExportDroidExplosion( assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case PROBE_EXPLOSION:
					ok = ExportRunnerProbeBlast( base, assets, root, idStr( "effects/" ) + entry.path + ".efx",
												 multiplayer, work, output, owned );
					break;
				case SPARK:
				case EXPLOSION:
				case ION:
					ok = ExportRunnerExplosion( base, assets, root, entry.path, entry.graph == ION, multiplayer, work,
												output, owned );
					break;
			}
			published[ index ] = choices;
			if ( !ok ) {
				common->Warning( "jkxQ3Convert: %s runner %d failed to convert '%s'", stem, i, file );
				return false;
			}
		}
		mapVolumeCue_t cue	 = { };
		const idStr	   name	 = "effects/" + root + ( entry.graph == ION_EXPLOSION ? "_explode" : "" );
		const bool	   trace = entry.graph == TRACE_BEAM || entry.graph == ELECTRICITY;
		if ( cues.Num( ) + 1 + ( choices > 1 ) + trace > 16384 || name.Length( ) >= int( sizeof( cue.shader ) ) ) {
			return false;
		}
		cue.sourceEntity = i;
		cue.key			 = "fx_runner";
		idStr::Copynz( cue.shader, name, sizeof( cue.shader ) );
		cues.Append( cue );
		if ( choices > 1 || trace ) {
			cue.key = trace ? "fx_trace" : "fx_choices";
			idStr::snPrintf( cue.shader, sizeof( cue.shader ), "%d", choices );
			cues.Append( cue );
		}
	}
	return blasts.effects.IsEmpty( ) ||
		   ( PublishSceneMedia( "materials/" + runnerRoot + "_blasts.mtr", blasts.materials.c_str( ),
								blasts.materials.Length( ), output, owned ) &&
			 ( blasts.sounds.IsEmpty( ) ||
			   PublishSceneMedia( RunnerSoundBank( runnerRoot + "_blasts" ), blasts.sounds.c_str( ),
								  blasts.sounds.Length( ), output, owned ) ) );
}
