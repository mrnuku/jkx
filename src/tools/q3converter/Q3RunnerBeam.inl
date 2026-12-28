// Copyright (C) 2026 JKX
static bool ExportRunnerBeam( assetSet_t &assets, const idStr &root, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	const bool	  academy = outputNamespace.academy;
	const char	 *member  = academy ? "effects/mp/crystalbeamred.efx" : "effects/mp/laser.efx";
	runnerStage_t stages[ 3 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, member, stages, count, work, false, false, true, true ) ||
		 count != ( academy ? 2 : 3 ) || !stages[ 0 ].line || !stages[ 1 ].line || !stages[ 0 ].traceEnd ||
		 !stages[ 1 ].traceEnd || stages[ 0 ].refCount != 1 || stages[ 1 ].refCount != 1 ||
		 stages[ 0 ].refs[ 0 ].Icmp( "gfx/effects/sabers/red_line" ) ||
		 stages[ 1 ].refs[ 0 ].Icmp( "gfx/effects/demp2shell" ) ) {
		common->Warning( "jkxQ3Convert: unsupported runner beam '%s'", member );
		return false;
	}

	idStr		materials;
	idStr		plasma = "textures/" + root + "_plasma.jpg";
	if ( !PanelImage( assets, root, "_line", stages[ 0 ].refs[ 0 ] + ".jpg", "add", "vertexColor", materials, work,
					  output, owned ) ||
		 !BindSceneImage( assets, "gfx/effects/plasma.jpg", plasma, work, output, owned ) ) {
		return false;
	}
	materials += root +
				 "_shell\n{\nnoShadows\ntranslucent\ntwoSided\n"
				 "{\nblend add\nmap " +
				 plasma +
				 "\nvertexColor\nscale 2,3\nscroll time,time * 0.5\n}\n"
				 "{\nblend add\nmap " +
				 plasma + "\nvertexColor\nscale 3,2\nscroll time * 0.5,time * 2.6\n}\n}\n";

	// Both trace lines share the endpoint carried by the runner. The core
	// uses a continuous wave and the plasma shell rerolls its width every
	// presentation tick, including after the camera leaves and re-enters.
	idStr fx = "effect effects/" + root + "\n{\nsize 16384\n";
	RunnerLine( fx, stages[ 0 ], 0, root + "_line", true, NULL, true );
	RunnerLine( fx, stages[ 1 ], 1, root + "_shell", true, NULL, true );
	if ( !academy ) {
		// mp/laser does not trace the cylinder. Size stays at its start
		// radius. Size2 combines random with a zero-frequency wave, so
		// the entire near rim shares one random bias per tick.
		const runnerStage_t &ring  = stages[ 2 ];
		const idStr			 model = "models/" + root + ".lwo";
		if ( !ring.ring || ring.refCount != 1 || ring.refs[ 0 ].Icmp( stages[ 1 ].refs[ 0 ] ) || ring.sizeCurve.flags ||
			 ring.lengthCurve.flags || ring.rgbCurve.flags ||
			 ring.nearCurve.flags != ( runnerCurve_t::RANDOMIZE | runnerCurve_t::WAVE ) || ring.nearCurve.parm[ 0 ] ||
			 ring.nearCurve.parm[ 1 ] || ring.nearEnd[ 0 ] <= 0 || ring.nearRadius[ 0 ] <= 0 ||
			 ring.nearRadius[ 0 ] > ring.nearEnd[ 0 ] || ring.nearRadius[ 0 ] != ring.nearRadius[ 1 ] ||
			 ring.nearEnd[ 0 ] != ring.nearEnd[ 1 ] || ring.size[ 0 ] != ring.size[ 1 ] ||
			 ring.length[ 0 ] != ring.length[ 1 ] || ring.alphaCurve.flags != runnerCurve_t::CLAMPED ||
			 ring.fade[ 0 ] != ring.fadeEnd[ 0 ] ||
			 !RunnerRing( model, root + "_shell", ring.nearEnd[ 0 ], ring.size[ 0 ], work, output, owned ) ) {
			return false;
		}
		RunnerBurst( fx, ring, "cylinder", 2 );
		fx += va( "locked\nmodel { duration %g,%g blend add ravenCylinder ( %.9g 1 0 ) "
				  "material \"%s_shell\" model \"%s\"\nstart { size { point %g,1,1 } fade { box %g,%g } ",
				  ring.life[ 0 ] * .001f, ring.life[ 1 ] * .001f, ring.nearRadius[ 0 ] / ring.nearEnd[ 0 ],
				  root.c_str( ), model.c_str( ), ring.length[ 0 ], ring.fade[ 0 ], ring.fade[ 1 ] );
		RunnerVector( fx, "position", ring.origin );
		RunnerVector( fx, "tint", ring.tint );
		fx += "} } }\n";
	}
	fx += "}\n";
	return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}
