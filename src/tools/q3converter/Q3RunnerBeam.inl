static bool ExportRunnerBeam( assetSet_t &assets, const idStr &root, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	const bool	  academy = outputNamespace.academy;
	const char	 *member  = academy ? "effects/mp/crystalbeamred.efx" : "effects/mp/laser.efx";
	idList<idStr> shaders;
	idList<idStr> sounds;
	if ( !PanelEffectMedia( assets, member, shaders, sounds, work ) || shaders.Num( ) != ( academy ? 2 : 3 ) ||
		 shaders[ 0 ].Icmp( "gfx/effects/sabers/red_line" ) || shaders[ 1 ].Icmp( "gfx/effects/demp2shell" ) ||
		 ( !academy && shaders[ 2 ].Icmp( shaders[ 1 ] ) ) ) {
		common->Warning( "jkxQ3Convert: unsupported runner beam '%s'", member );
		return false;
	}

	idStr		materials;
	const idStr plasma = "textures/" + root + "_plasma.jpg";
	if ( !PanelImage( assets, root, "_line", shaders[ 0 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !EmplacedImage( assets, "gfx/effects/plasma.jpg", plasma, work, output, owned ) ||
		 ( !academy && !RunnerRing( "models/" + root + ".lwo", root + "_shell", 95, 20, work, output, owned ) ) ) {
		return false;
	}
	materials += root +
				 "_shell\n{\nnoShadows\ntranslucent\ntwoSided\n"
				 "{\nblend add\nmap " +
				 plasma +
				 "\nvertexColor\nscale 2,3\nscroll time,time * 0.5\n}\n"
				 "{\nblend add\nmap " +
				 plasma + "\nvertexColor\nscale 3,2\nscroll time * 0.5,time * 2.6\n}\n}\n";

	// CParticle::UpdateSize combines linear and wave by multiplying the
	// remaining fraction by cos(elapsedMS * parm * PI / 1000). BSE's
	// table evaluates the fraction towards the end size instead.
	const idStr wave = root + "_beamWidth";
	materials += "table " + wave + " { clamp { ";
	for ( int i = 0; i <= 128; ++i ) {
		const float t = float( i ) / 128.0f;
		materials += va( "%s%.7f", i ? ", " : "", 1.0f - ( 1.0f - t ) * idMath::Cos( t * 3.2f * idMath::PI ) );
	}
	materials += " } }\n";

	idStr fx = "effect effects/" + root + "\n{\nsize 16384\n";
	fx +=
		va( "spawner \"core\" { count 1,1 locked\nline { duration 0.4,0.4 blend add material \"%s_line\"\n"
			"start { size { point 4 } tint { point %s } fade { point 0.3 } length { line 0,0,0,0,0,0 useEndOrigin } }\n"
			"motion { size { envelope \"%s\" } tint { envelope linear } }\n"
			"end { size { point 2 } tint { point 1,0,0 } }\n}\n}\n",
			root.c_str( ), academy ? "1,1,1" : "1,1,0", wave.c_str( ) );
	// Outcast combines linear with clamp at zero. UpdateRGB averages
	// these weights, so only half the yellow start's green survives.
	fx += va( "spawner \"shell\" { count 1,1 locked\nline { duration 0.4,0.4 blend add material \"%s_shell\"\n"
			  "start { size { line 4,8 } tint { point %s } length { line 0,0,0,0,0,0 useEndOrigin } }\n"
			  "motion { tint { envelope linear } }\nend { tint { point 1,0,0 } }\n}\n}\n",
			  root.c_str( ), academy ? "1,0,0" : "1,0.5,0" );
	if ( !academy ) {
		// Native model particles sample the 90..100 spread per spawn and
		// scale both rings together. The original jittered the near ring each frame.
		fx += va( "spawner \"cylinder\" { count 1,1 locked\nmodel { duration 0.4,0.4 blend add "
				  "material \"%s_shell\" model \"models/%s.lwo\"\n"
				  "start { size { line 2470,0.947368,0.947368,2470,1.052632,1.052632 } tint { point 0,0.502,0 } fade { "
				  "point 0.4 } }\n}\n}\n",
				  root.c_str( ), root.c_str( ) );
	}
	fx += "}\n";
	return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}
