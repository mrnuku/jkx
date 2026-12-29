// Copyright (C) 2026 JKX
// The two Korriban shields are open, scrolling cylinders. BSE model
// particles draw a single surface, so give each taper and scroll direction
// its own native surface. As in RB_SurfaceCylinder, size2 is at the origin
// and size is at the far end. Use the full-detail ring and split the UV seam.
static bool RunnerRing( const idStr &name, const idStr &material, float nearRadius, float farRadius, uint64_t &work,
						uint64_t &output, idList<idStr> &owned ) {
	constexpr int		  segments = 32;
	idList<surfaceMesh_t> meshes;
	meshes.SetNum( 1 );
	surfaceMesh_t &mesh = meshes[ 0 ];
	mesh.valid			= true;
	mesh.renderable		= true;
	for ( int i = 0; i <= segments; ++i ) {
		float s;
		float c;
		idMath::SinCos( ( i % segments ) * ( idMath::TWO_PI / segments ), s, c );
		for ( int end = 0; end < 2; ++end ) {
			const float	 radius = end ? farRadius : nearRadius;
			meshVertex_t vertex = { };
			vertex.xyz[ 0 ]		= float( end );
			vertex.xyz[ 1 ]		= -s * radius;
			vertex.xyz[ 2 ]		= c * radius;
			vertex.normal[ 1 ]	= -s;
			vertex.normal[ 2 ]	= c;
			vertex.st[ 0 ]		= float( i ) / segments;
			vertex.st[ 1 ]		= 1.0f - end;
			for ( int channel = 0; channel < 4; ++channel ) {
				vertex.color[ 0 ][ channel ] = 1.0f;
			}
			mesh.vertices.Append( vertex );
		}
		if ( i < segments ) {
			const int first = i * 2;
			// A pointed cone has just one nondegenerate face per segment.
			if ( farRadius != 0 ) {
				mesh.indices.Append( first );
				mesh.indices.Append( first + 1 );
				mesh.indices.Append( first + 3 );
			}
			if ( nearRadius != 0 ) {
				mesh.indices.Append( first + 3 );
				mesh.indices.Append( first + 2 );
				mesh.indices.Append( first );
			}
		}
	}
	const char	 *surface = material.c_str( );
	lwoSettings_t settings;
	settings.materialNames					   = &surface;
	settings.materialNameCount				   = 1;
	settings.geometry.limits.maximumReferences = work;
	settings.outputLimit					   = output;
	lwoReport_t	  report;
	idFile_Memory file;
	if ( !WriteLwoStaticMeshes( meshes, file, settings, report ) || report.references > work ) {
		return false;
	}
	work -= report.references;
	return PublishSharedSceneMedia( name, file.GetDataPtr( ), file.Length( ), output, owned );
}

static bool ExportRunnerTractor( assetSet_t &assets, const idStr &root, const char *path, bool multiplayer,
								 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	static const char *const stages[] = { "textures/common/nightbeam" };
	flybyMedia_t			 media	  = { assets, work, output, owned, root, "", "", "" };
	const bool				 tiny	  = !idStr::Icmp( path, "cinematics/tiny_tractor_beam" );
	const idStr				 model	  = "models/" + root + ".lwo";
	idStr					 image	  = "textures/" + root + ".jpg";
	if ( !media.Effect( idStr( "effects/" ) + path + ".efx", stages, 1 ) ||
		 !BindSceneImage( assets, "textures/common/gradient.jpg", image, work, output, owned ) ||
		 !RunnerRing( model, root, tiny ? 1 : 100, tiny ? 50 : 1000, work, output, owned ) ) {
		return false;
	}
	// common.shader's nightbeam uses additive constant RGB, not vertex
	// color. Keep the one-sided shell and the clamped gradient.
	media.materials = root + "\n{\nnoShadows\ntranslucent\n{\nblend add\nmap " + image +
					  "\nclamp\ncolor 0.145098, 0.180392, 0.321569, 1\n}\n}\n";
	// FxTemplate defaults the missing size2 and length end to one.
	// Academy SP runs the linear length even with org2fromTrace set.
	media.effects = va( "effect effects/%s\n{\nsize %d\n"
						"spawner \"tractor\" { ravenBurst count 1,1\n"
						"model { duration 2,2 ravenTraceCylinder material \"%s\" model \"%s\"\n"
						"start { size { point %d,1,1 } tint { line 0.502,0,0.502,1,0,0.502 } fade { point 0.1 } }\n"
						"motion { size { envelope linear } }\nend { size { point 1,1,1 } }\n}\n}\n}\n",
						root.c_str( ),
						multiplayer ? 17408
						: tiny		? 536
									: 10732,
						root.c_str( ), model.c_str( ), tiny ? 486 : 9732 );
	return PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ), output,
							  owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", media.effects.c_str( ), media.effects.Length( ), output,
							  owned );
}

static bool RunnerScroll( assetSet_t &assets, const idStr &root, bool reverse, idStr &materials, uint64_t &work,
						  uint64_t &output, idList<idStr> &owned ) {
	// shaders/gfx.shader's ftailside_c and ftailside_r are aliases. Scroll
	// the authored stage image, not the shared editor preview.
	idStr stage;
	if ( !PanelImage( assets, root, reverse ? "_reverse" : "_forward",
					  reverse ? "gfx/misc/flaretailside_c1.jpg" : "gfx/misc/flaretailside_c.jpg", "add", "vertexColor",
					  stage, work, output, owned ) ) {
		return false;
	}
	if ( !stage.Replace( "\nclamp\n", reverse ? "\nscroll time * -5, 0\n" : "\nscroll time * 5, 0\n" ) ) {
		return false;
	}
	materials += stage;
	return true;
}

static bool RunnerDome( const idStr &root, idStr &fx, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	// Each evenDistribution stage emits just one primitive. FxScheduler
	// starts that primitive at t=0 regardless of the authored delay range.
	static const int radii[]   = { 320, 300, 270, 230, 180, 110, 25 };
	static const int lengths[] = { 32, 32, 36, 30, 20, 12 };
	int				 origin	   = 0;
	fx						   = "effect effects/" + root + "\n{\nsize 640\n";
	for ( int i = 0; i < 6; ++i ) {
		const idStr model	 = "models/" + root + va( "_ring%d.lwo", i );
		const idStr material = root + ( i == 0 || i == 2 ? "_forward" : "_reverse" );
		if ( !RunnerRing( model, material, radii[ i ], radii[ i + 1 ], work, output, owned ) ) {
			return false;
		}
		fx += va( "spawner \"ring%d\" { ravenBurst count 1,1\nmodel { duration 0.5,0.5 ravenCylinder ( 1 1 16 ) "
				  "material \"%s\" model \"%s\"\n"
				  "start { position { point %d,0,0 } size { point %d,1,1 } tint { line 1,0,0,1,0.3255,0 } }\n}\n}\n",
				  i, material.c_str( ), model.c_str( ), origin, lengths[ i ] );
		origin += lengths[ i ];
	}
	fx += "}\n";
	return true;
}

static bool RunnerCrystalShield( flybyMedia_t &media, bool multiplayer ) {
	runnerStage_t stages[ 10 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, "effects/env/red_cyc.efx", stages, count, media.work, false, false, true,
						   true ) ||
		 count != 10 ) {
		return false;
	}
	const idStr materials[]	   = { media.root + "_forward", media.root + "_reverse" };
	const idStr models[]	   = { "models/" + materials[ 0 ] + ".lwo", "models/" + materials[ 1 ] + ".lwo" };
	idStr	   &fx			   = media.effects;
	fx						   = "effect effects/" + media.root + "\n{\nsize 1024\n";
	const runnerStage_t *first = NULL;
	int					 rings = 0;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.line ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/effects/whiteGlow" ) || stage.traceEnd ) {
				return false;
			}
			// UpdateSize randomizes the width bias every presentation tick,
			// interpolating towards FxTemplate's omitted size end of one.
			RunnerLine( fx, stage, i, media.root + "_glow", false, NULL, multiplayer, true );
			continue;
		}
		if ( !stage.ring || stage.refCount != 2 || stage.refs[ 0 ].Icmp( "gfx/misc/ftailside_c" ) ||
			 stage.refs[ 1 ].Icmp( "gfx/misc/ftailside_r" ) || stage.sizeCurve.flags || stage.nearCurve.flags ||
			 stage.lengthCurve.flags || stage.size[ 0 ] != stage.size[ 1 ] ||
			 stage.nearRadius[ 0 ] != stage.nearRadius[ 1 ] || stage.size[ 0 ] <= 0 || stage.nearRadius[ 0 ] <= 0 ) {
			return false;
		}
		if ( !first ) {
			first = &stage;
			for ( int j = 0; j < 2; ++j ) {
				if ( !RunnerRing( models[ j ], materials[ j ], stage.nearRadius[ 0 ], stage.size[ 0 ], media.work,
								  media.output, media.owned ) ) {
					return false;
				}
			}
		} else if ( first->nearRadius[ 0 ] != stage.nearRadius[ 0 ] || first->size[ 0 ] != stage.size[ 0 ] ) {
			return false;
		}
		// Each cylinder chooses its scrolling surface at birth. A one-member
		// evenDistribution starts at zero, including the second cylinder.
		RunnerBurst( fx, stage, "ring", i );
		fx += va( "model { duration %g,%g ravenCylinder ( 1 1 16 ) material \"%s\" model \"%s\" ravenModel \"%s\"\n"
				  "start { size { line %g,1,1,%g,1,1 } ",
				  stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f, materials[ 0 ].c_str( ), models[ 0 ].c_str( ),
				  models[ 1 ].c_str( ), stage.length[ 0 ], stage.length[ 1 ] );
		RunnerVector( fx, "position", stage.origin );
		RunnerVector( fx, "tint", stage.tint, stage.pairedTint ? "line" : "box" );
		fx += "} } }\n";
		++rings;
	}
	fx += "}\n";
	return rings == 2;
}

static bool ExportRunnerSky( assetSet_t &assets, const idStr &root, bool dome, bool multiplayer, uint64_t &work,
							 uint64_t &output, idList<idStr> &owned ) {
	static const char *const forward		= "gfx/misc/ftailside_c";
	static const char *const reverse		= "gfx/misc/ftailside_r";
	static const char *const domeStages[]	= { forward, reverse, forward, reverse, reverse, reverse };
	flybyMedia_t			 media			= { assets, work, output, owned, root, "", "", "" };
	if ( ( dome && !media.Effect( "effects/env/dome.efx", domeStages, 6 ) ) ||
		 !RunnerScroll( assets, root, false, media.materials, work, output, owned ) ||
		 !RunnerScroll( assets, root, true, media.materials, work, output, owned ) ) {
		return false;
	}
	if ( dome ) {
		if ( !RunnerDome( root, media.effects, work, output, owned ) ) {
			return false;
		}
	} else if ( !media.Image( "_glow", "gfx/effects/whiteglow.jpg" ) || !RunnerCrystalShield( media, multiplayer ) ) {
		return false;
	}
	return PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ), output,
							  owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", media.effects.c_str( ), media.effects.Length( ), output,
							  owned );
}
