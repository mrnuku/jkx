// Copyright (C) 2026 JKX
static idStr RunnerSparkBinding( const runnerStage_t &call, bool academy ) {
	return va( "effect \"call\" { ravenBurst %scount %g,%g start %g,%g ", academy ? "ravenAcademyCount " : "",
			   call.count[ 0 ], call.count[ 1 ], call.delay[ 0 ] * .001f, call.delay[ 1 ] * .001f );
}

// FxRunner starts the selected graph, not its individual sprites. In
// particular each smoke call samples a fresh count and a fresh delay.
static bool ExportRunnerSparkCalls( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work,
									uint64_t &output, idList<idStr> &owned ) {
	const bool	  flesh = !idStr::Icmp( path, "saber/blood_sparks" );
	runnerStage_t stages[ 5 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true ) ||
		 count != ( flesh ? 3 : 5 ) || !stages[ 0 ].line || !stages[ 1 ].tail || ( !flesh && !stages[ 4 ].sound ) ) {
		return false;
	}
	const runnerStage_t &call = stages[ flesh ? 2 : 3 ];
	if ( !call.play || call.refCount != ( flesh ? 1 : 2 ) ||
		 !RunnerSparkCount( call.count[ 0 ], call.count[ 1 ], call.refCount ) ||
		 call.refs[ 0 ].Icmp( flesh ? "blaster/flesh_impact" : "black_smoke" ) ||
		 ( !flesh && call.refs[ 1 ].Icmp( "smoke" ) ) ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	idDict		 images;
	const idStr	 name = "effects/" + root;
	idStr		 binding = RunnerSparkBinding( call, outputNamespace.academy );
	for ( int i = 0; i < call.refCount; ++i ) {
		runnerStage_t particles[ 2 ];
		int			  children;
		if ( !ReadRunnerGraph( assets, "effects/" + call.refs[ i ] + ".efx", particles, children, work, true ) ||
			 children != ( flesh ? 2 : 1 ) ) {
			return false;
		}
		const idStr suffix = va( "_child%d", i );
		binding += "effect \"" + name + suffix + "\" ";
		media.effects += "effect " + name + suffix + "\n{\nsize 256\n";
		for ( int j = 0; j < children; ++j ) {
			if ( !RunnerExplosionParticle( media, particles[ j ], j, images, false, suffix ) ) {
				return false;
			}
		}
		media.effects += "}\n";
	}
	media.effects += "effect " + name + "\n{\nsize 512\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( &stage == &call ) {
			media.effects += binding + "}\n";
		} else if ( stage.sound ? !RunnerExplosionSound( media, stage, i, false )
								: !RunnerExplosionParticle( media, stage, i, images, false, "" ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}

static bool ExportRunnerFlashArc( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work,
								  uint64_t &output, idList<idStr> &owned ) {
	const bool	  shaft = !idStr::Icmp( path, "env/shaft_core" );
	runnerStage_t stages[ 7 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, true, false,
						   false, false, false, true ) ||
		 count != ( shaft ? 7 : 2 ) ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	const idStr	 line  = root + "_line";
	if ( shaft ) {
		idStr image = "textures/" + line + ".jpg";
		if ( !BindSceneImage( assets, "gfx/effects/sho.jpg", image, work, output, owned ) ) {
			return false;
		}
		media.materials = line + "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend gl_dst_color, gl_src_color\nmap " +
						  image + "\nscale 1, 0.5\nscroll 0, time * 2.9\n}\n{\nblend gl_dst_color, gl_src_color\nmap " +
						  image + "\nscroll 0, time * -1.8\n}\n}\n";
	} else if ( !media.Image( "_line", "gfx/misc/blueline.jpg" ) ) {
		return false;
	}
	idDict images;
	media.effects = "effect effects/" + root + "\n{\nsize 131072\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.electricity != ( shaft ? i >= 5 : i == 0 ) || stage.line != ( shaft && i == 4 ) ) {
			return false;
		}
		if ( stage.electricity || stage.line ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( shaft ? "gfx/effects/sho" : "gfx/misc/blueLine" ) ) {
				return false;
			}
			RunnerLine( media.effects, stage, i, line, false, NULL, false, true );
		} else if ( !RunnerExplosionParticle( media, stage, i, images, false, "" ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}

static bool ExportRunnerBolt( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	runnerStage_t stages[ 5 ], impact[ 1 ];
	int			  count, children;
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	idStr		  bolt	= "textures/" + root + "_bolt.tga";
	idStr		  glow	= "textures/" + root + "_glow.tga";
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, true ) ||
		 !stages[ 0 ].traceEnd || !stages[ 0 ].traceImpact || stages[ 0 ].impactFx.Icmp( "env/btend" ) ||
		 !ReadRunnerGraph( assets, "effects/" + stages[ 0 ].impactFx + ".efx", impact, children, work, false, false,
						   false, false, true ) ||
		 !impact[ 0 ].oriented || impact[ 0 ].refCount != 1 || impact[ 0 ].refs[ 0 ].Icmp( "gfx/misc/csparks" ) ||
		 !BindSceneImage( assets, "gfx/misc/bolt1.tga", bolt, work, output, owned ) ||
		 !BindSceneImage( assets, "gfx/misc/blueline1.tga", glow, work, output, owned ) ||
		 !PanelImage( assets, root, "_ring", "textures/flares/flare_ring2.png", "gl_src_alpha, gl_one", "vertexColor",
					  media.materials, work, output, owned ) ) {
		return false;
	}
	// gfx2.shader scrolls two independent passes like vbolt, with blue art.
	const idStr material = root + "_bolt";
	media.materials += material + "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + bolt +
					   "\nscroll 0, time * -5\n}\n{\nblend gl_src_alpha, gl_one\nmap " + glow +
					   "\nscroll 0, time * -3\n}\n}\n";
	const idStr name = "effects/" + root;
	const idStr end	 = name + "_impact";
	media.effects	 = "effect " + end + "\n{\nsize 512\n";
	RunnerParticle( media.effects, impact[ 0 ], 0, root + "_ring", false, NULL, true );
	media.effects += "}\neffect " + name + "\n{\nsize 131072\n";
	idDict images;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.refCount != 1 ) {
			return false;
		}
		if ( stage.line ) {
			if ( stage.refs[ 0 ].Icmp( "gfx/misc/bolt1" ) || stage.impactFx.Icmp( "env/btend" ) ) {
				return false;
			}
			RunnerLine( media.effects, stage, i, material, false, NULL, false, true, end );
		} else if ( stage.refs[ 0 ].Icmp( "gfx/misc/fxflare" ) ||
					!RunnerExplosionParticle( media, stage, i, images, false, "" ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}
