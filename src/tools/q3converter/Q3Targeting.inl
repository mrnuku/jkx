// Copyright (C) 2026 JKX
static bool ExportHudImageBounded( assetSet_t &assets, idStrList &owned, const idStr &source, idStr &path,
								   const char *folder, uint64_t byteLimit ) {
	return BindRetailArt( assets, owned, source, path, byteLimit, folder );
}

static bool ExportHudImage( assetSet_t &assets, idStrList &owned, const idStr &source, idStr &path,
							const char *folder = "classic/" ) {
	return ExportHudImageBounded( assets, owned, source, path, folder, 4u * 1024u * 1024u );
}

// effects.shader and mp.shader. Keep the two electric scroll patterns
// distinct from the white flicker overlay, since Rage and Drain tint them.
static bool ExportPowerBody( assetSet_t &assets ) {
	const bool	academy = outputNamespace.academy;
	const idStr prefix	= idStr( outputNamespace.assets ) + "/body/";
	idStrList	owned;
	idStr		shield;
	idStr		electric;
	if ( !ExportHudImage( assets, owned, "gfx/effects/p_shield.jpg", shield ) ||
		 !ExportHudImage( assets, owned, "gfx/misc/lightning3.jpg", electric ) ) {
		return false;
	}
	idStr materials = prefix + "shield\n{\nnoShadows\ntranslucent\n{\nblend gl_dst_color, gl_one\nmap " + shield +
					  "\ncolored\nrotate time * -0.55555556\n}\n{\nblend gl_dst_color, gl_one\nmap " + shield +
					  "\ncolored\nrotate time * 1.66666667\nscale 2, 3\n}\n}\n";
	for ( int i = 0; i < 2; ++i ) {
		materials += prefix + ( i ? "electric2" : "electric" ) +
					 "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + electric +
					 "\ncolored\nscroll time * 0.5, time\nscale " + ( i ? "-2, -3.5" : "3, 4.5" ) + "\n}\n}\n";
	}
	if ( academy ) {
		idStr red;
		if ( !ExportHudImage( assets, owned, "gfx/effects/sabers/red_glow2.jpg", red ) ) {
			return false;
		}
		// Academy CG_General tints the pose first. RF_DISINTEGRATE2
		// subsequently controls the same stages with per-vertex coverage.
		for ( int i = 0; i < 2; ++i ) {
			const idStr color = i ? "vertexColor" : "colored";
			materials +=
				prefix + ( i ? "shield_burn" : "shield_glow" ) +
				"\n{\nnoShadows\ntranslucent\n{\nblend gl_dst_color, gl_one\nmap " + shield + "\n" + color +
				"\ntexgen environmentTurb time * 200, 0.3, time * 0.6\n}\n{\nblend gl_dst_color, gl_one\nmap " +
				shield + "\n" + color + "\nscale 2,3\nrotate time * 1.66666667\n}\n}\n";
			materials += prefix + ( i ? "red_burn" : "red_glow" ) +
						 "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + red + "\n" + color + "\n}\n}\n";
		}
		// Academy SP registers forceShell as gfx/misc/forceprotect too.
		idStr glow;
		idStr caustic;
		if ( !ExportHudImage( assets, owned, "gfx/effects/whiteglow.jpg", glow ) ||
			 !ExportHudImage( assets, owned, "gfx/effects/caustic1.tga", caustic ) ) {
			return false;
		}
		materials += prefix +
					 "protect\n{\nnoShadows\ntranslucent\ndeform expand ( 1 + sinTable[ time ] )\n"
					 "{\nblend gl_one, gl_one_minus_src_color\nmap " +
					 glow +
					 "\ncolored\nrotate time * -0.02777778\ncenterScale 1 / ( 1.5 + 0.5 * sinTable[ time ] ), 1 / ( "
					 "1.5 + 0.5 * sinTable[ time ] )\n}\n"
					 "{\nblend gl_one, gl_one_minus_src_color\nmap " +
					 caustic + "\ncolored\nrotate time * 1.66666667\nscale 2, 3\n}\n}\n";
	} else {
		// The native transient sprite emitter supports this exact one-stage
		// profile. Reject modified graphs instead of silently changing them.
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( "effects/force/invin.efx", ref ) || !assets.Read( ref, bytes, 65536 ) ) {
			common->Warning( "jkxQ3Convert: missing effects/force/invin.efx" );
			return false;
		}
		idStr profile;
		bool  space = false;
		for ( int i = 0; i < bytes.Num( ); ++i ) {
			if ( bytes[ i ] <= 32 ) {
				space = profile.Length( ) != 0;
			} else {
				if ( space ) {
					profile.Append( ' ' );
					space = false;
				}
				profile.Append( static_cast<char>( bytes[ i ] ) );
			}
		}
		if ( profile.Icmp(
				 "Particle { name head spawnFlags orgOnSphere rgbComponentInterpolation count 10 life 300 400 "
				 "origin 5 0 0 radius 32 38 height 50 56 rotation 88 92 rotationDelta -4 4 gravity 10 100 "
				 "alpha { end 0 parm 50 flags linear nonlinear } size { start 0 end 3 4 flags linear } "
				 "shaders [ gfx/effects/whiteFlareMult ] }" ) ) {
			common->Warning( "jkxQ3Convert: unsupported effects/force/invin.efx profile" );
			return false;
		}
		idStr holo;
		if ( !ExportHudImage( assets, owned, "gfx/effects/mp_weapon_holo2.jpg", holo ) ) {
			return false;
		}
		// gfx/effects/irid_shield. The lathe supplies the specular alpha.
		materials += prefix + "irid_shield\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + holo +
					 "\nrgb 0.2\nscroll 0, time * -0.2\nscale 2, 6\n}\n{\nblend gl_src_alpha, gl_one\nmap " + holo +
					 "\nvertexColor\nscroll 0, time * -0.3\nscale 2, 10\n}\n}\n";
		idStr flare;
		if ( !ExportHudImage( assets, owned, "gfx/effects/whiteflare.jpg", flare ) ) {
			return false;
		}
		materials += prefix +
					 "whiteFlareMult\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend gl_dst_color, gl_one\nmap " +
					 flare + "\ncolored\n}\n}\n";
		idStr shell;
		if ( !ExportHudImage( assets, owned, "gfx/mp/forceshell.jpg", shell ) ) {
			return false;
		}
		materials += prefix + "master\n{\nnoShadows\ntranslucent\n{\nblend gl_dst_color, gl_one\nmap " + shell +
					 "\ncolored\nrotate time * -0.27777778\nscale 0.3, 0.3\n}\n}\n";
	}
	return PublishGeneratedFile( outputNamespace.Assets( "materials" ) + "body_effects.mtr", materials.c_str( ),
								 materials.Length( ) );
}

static bool ExportHitFeedback( assetSet_t &assets ) {
	const bool	academy = outputNamespace.academy;
	const idStr prefix	= idStr( outputNamespace.assets ) + "/classic/";
	idStrList	owned;
	idStr		materials;
	// CG_DamageBlendBlob uses the same additive eye flare in both
	// campaigns. Both arenas also bind the two shield variants.
	const char *const hits[] = {
		"gfx/misc/borgeyeflare.jpg", academy ? "gfx/mp/dmgshader_shields.jpg" : "gfx/mp/dmgshader_shields.tga",
		academy ? "gfx/mp/dmgshader_shieldsandhealth.jpg" : "gfx/mp/dmgshader_shieldsandhealth.tga" };
	for ( const char *hit : hits ) {
		idStr path;
		if ( !ExportHudImage( assets, owned, hit, path ) ) {
			return false;
		}
		idStr leaf;
		idStr( hit ).ExtractFileBase( leaf );
		materials += prefix + leaf + "\n{\nnoShadows\ntwoSided\n{\nblend add\nmap " + path + "\ncolored\n}\n}\n";
	}
	return PublishGeneratedFile( outputNamespace.Assets( "materials" ) + "hit_feedback.mtr", materials.c_str( ),
								 materials.Length( ) );
}

// CG_RegisterGraphics and CG_RegisterWeapon resolve several shader names to
// different image leaves. Preserve those bindings and the animated stages.
static bool ExportTargeting( assetSet_t &assets ) {
	const bool	academy = outputNamespace.academy;
	const idStr prefix	= idStr( outputNamespace.assets ) + "/classic/";
	idStrList	owned;
	idStr		materials;
	idDict		images;
	if ( !ExportHitFeedback( assets ) || !ExportPowerBody( assets ) ) {
		return false;
	}
	if ( academy ) {
		materials += idStr( "table " ) + outputNamespace.assets + "HintPulse { { ";
		for ( int i = 0; i < 128; ++i ) {
			materials += va( "%s%f", i ? ", " : "", i / 128.f );
		}
		materials += " } }\n";
		idStr inner;
		idStr outer;
		if ( !ExportHudImage( assets, owned, "gfx/2d/jedisns.jpg", inner ) ||
			 !ExportHudImage( assets, owned, "gfx/2d/jedisns1.jpg", outer ) ) {
			return false;
		}
		// gfx2.shader: Sight's two layers pulse around the screen center.
		// Raven rotates texture coordinates by negative degrees per second.
		materials += prefix + "jsense\n{\nnoShadows\ntwoSided\n{\nblend add\nlinear\nnopicmip\nmap " + inner +
					 "\nrotate time * -5 / 360\n"
					 "centerScale 1 / ( 1.4 + sinTable[ 1 + time * 0.1 ] * 0.05 ), "
					 "1 / ( 1.4 + sinTable[ 1 + time * 0.1 ] * 0.05 )\n}\n";
		materials += "{\nblend gl_one_minus_dst_color, gl_one\nlinear\nnopicmip\nmap " + outer +
					 "\ncenterScale 1 / ( 1.4 + sinTable[ 1 + time * 0.1 ] * 0.07 ), "
					 "1 / ( 1.4 + sinTable[ 1 + time * 0.1 ] * 0.07 )\n"
					 "rotate time * -2 / 360\n}\n}\n";
	}
	static const char *const common[]  = { "2d/lag.jpg",
										   "2d/binmask.tga",
										   "2d/bincircle.jpg",
										   "2d/binsidearrow.jpg",
										   "2d/bintoptri.jpg",
										   "2d/zoomwindow.jpg",
										   "2d/zoomnumoverlay.jpg",
										   "2d/zoomnumoverlay2.jpg",
										   "misc/scanline.jpg",
										   "misc/scanline2.jpg",
										   "2d/cropcircle2.tga",
										   "2d/cropcircle.tga",
										   "2d/crop_charge.tga",
										   "2d/tick.jpg",
										   "2d/numbers/c_zero.tga",
										   "2d/numbers/c_one.tga",
										   "2d/numbers/c_two.tga",
										   "2d/numbers/c_three.tga",
										   "2d/numbers/c_four.tga",
										   "2d/numbers/c_five.tga",
										   "2d/numbers/c_six.tga",
										   "2d/numbers/c_seven.tga",
										   "2d/numbers/c_eight.tga",
										   "2d/numbers/c_nine.tga",
										   "2d/wedge.tga",
										   "2d/lock.jpg",
										   "hud/force_swirl.jpg",
										   "hud/force_swirl2.jpg",
										   "mp/f_icon_ragerec.tga",
										   "2d/mp_imp_symbol.tga",
										   "2d/mp_rebel_symbol.tga",
										   "mp/chat_icon.tga" };
	// Academy's Classic menu already registers the additive button background.
	static const char *const outcast[] = { "menus/menu_buttonback.jpg",
										   "2d/side_bit.tga",
										   "2d/bracket.jpg",
										   "2d/bracket2.jpg",
										   "mp/f_icon_levitation.tga",
										   "mp/f_icon_saber_throw.tga",
										   "mp/f_icon_saber_attack.tga",
										   "mp/f_icon_saber_defend.tga",
										   "hud/mpi_rflag.tga",
										   "hud/mpi_bflag.tga",
										   "hud/mpi_ysamari.tga",
										   "hud/mpi_jlight.jpg",
										   "hud/mpi_dklight.jpg",
										   "hud/mpi_fboon.jpg" };
	static const char *const jedi[]	   = {
		"hud/useablehint.tga",		"hud/useablehint_circle.tga", "mp/voice_icon.tga",		 "mp/pduel_icon_lone.tga",
		"mp/pduel_icon_double.tga", "2d/mp_imp_symbol_2.tga",	  "2d/mp_rebel_symbol_2.tga" };
	for ( int group = 0; group < 2; ++group ) {
		const char *const *list	 = !group ? common : academy ? jedi : outcast;
		const int		   count = int( ( !group	? sizeof( common )
										  : academy ? sizeof( jedi )
													: sizeof( outcast ) ) /
										sizeof( *list ) );
		for ( int i = 0; i < count; ++i ) {
			const idStr source = idStr( "gfx/" ) + list[ i ];
			idStr		path;
			if ( !ExportHudImage( assets, owned, source, path ) ) {
				return false;
			}
			idStr leaf;
			source.ExtractFileBase( leaf );
			images.Set( leaf, path );
		}
	}
	if ( academy ) {
		// Academy's zoom.shader names four optional pictures that its base
		// PK3s omit. Resolve each independently, including Raven's JPG lookup.
		const char *const optics[] = { "side_bit", "bracket", "bracket2", "amp_mask" };
		for ( const char *leaf : optics ) {
			assetReference_t ref;
			idStr			 source = va( "gfx/2d/%s.tga", leaf );
			if ( !assets.Find( source, ref ) ) {
				source.SetFileExtension( "jpg" );
				if ( !assets.Find( source, ref ) ) {
					continue;
				}
			}
			idStr path;
			if ( !ExportHudImage( assets, owned, source, path ) ) {
				return false;
			}
			images.Set( leaf, path );
		}
	}
	for ( int i = 0; i < images.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = images.GetKeyVal( i );
		const idStr		  name	= entry->GetKey( );
		const idStr		  path	= entry->GetValue( );
		if ( name == "scanline" || name == "scanline2" || name == "force_swirl2" || name == "zoomnumoverlay2" ||
			 name == "useablehint_circle" ) {
			continue;
		}
		const char *leaf = name == "mp_imp_symbol"	   ? "team_red"
						   : name == "mp_rebel_symbol" ? "team_blue"
						   : name == "voice_icon"	   ? "vchat_icon"
													   : name.c_str( );
		materials += prefix + leaf + "\n{\nnoShadows\n";
		if ( name == "force_swirl" ) {
			for ( int pass = 0; pass < 3; ++pass ) {
				materials += "{\nblend add\ncolored\nclamp\nmap ";
				materials += images.GetString( pass == 1 ? "force_swirl2" : "force_swirl" );
				materials += pass == 1 ? "\nrotate time * 0.83333333\n}\n" : "\nrotate time * -0.54166667\n}\n";
			}
		} else if ( name == "zoomwindow" || name == "zoomnumoverlay" ) {
			if ( name == "zoomwindow" ) {
				materials += "{\nblend gl_dst_color, gl_src_color\nmap " + path +
							 "\ncolored\nscroll time * 60, time * 41.5\n}\n";
				materials += idStr( "{\nblend gl_dst_color, gl_src_color\nmap " ) + images.GetString( "scanline" ) +
							 "\nscale 1, 5\n}\n";
			} else {
				materials += idStr( "{\nblend gl_dst_color, gl_src_color\nmap " ) +
							 images.GetString( "zoomnumoverlay2" ) + "\n}\n";
				materials += "{\nblend add\nmap " + path + "\n}\n";
				materials += idStr( "{\nblend gl_dst_color, gl_src_color\nmap " ) + images.GetString( "scanline2" ) +
							 "\nscale 1, 0.7\nscroll 0, time * 6.2\n}\n";
			}
		} else {
			if ( name == "cropcircle2" ) {
				materials += idStr( "{\nblend gl_dst_color, gl_src_color\nmap " ) + images.GetString( "scanline" ) +
							 "\nscale 1, 10.5\n}\n";
			} else if ( name == "useablehint" ) {
				materials += idStr( "{\nblend add\nmap " ) + images.GetString( "useablehint_circle" ) + "\nrgb " +
							 outputNamespace.assets + "HintPulse[time * 0.75]\n}\n";
			}
			const bool additive = name == "wedge" || name == "lock" || name == "tick" || name == "bincircle" ||
								  name == "binsidearrow" || name == "bintoptri" || name == "bracket" ||
								  name == "bracket2";
			materials += additive ? "{\nblend add\n" : "{\nblend blend\n";
			materials += name == "side_bit" ? "scale 1, 1.5\nscroll 0, time * 3\n" : "clamp\n";
			materials += "map " + path + "\ncolored\n}\n";
		}
		materials += "}\n";
	}
	idStr					 sounds;
	static const char *const cues[] = { "tick", "lock" };
	for ( int vehicle = 0; vehicle <= int( academy ); ++vehicle ) {
		for ( const char *cue : cues ) {
			const idStr stem = outputNamespace.Assets( "sound" ) + ( vehicle ? "vehicle/" : "rocket/" ) + cue;
			idStr		file;
			const idStr member =
				idStr( vehicle ? "sound/vehicles/weapons/common/" : "sound/weapons/rocket/" ) + cue + ".mp3";
			assetReference_t sample;
			if ( !assets.Find( member, sample ) ||
				 !BindRetailSound( assets, sample, file, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
				return false;
			}
			sounds += stem + "\n{\n" + file + "\n}\n";
		}
	}
	return PublishGeneratedFile( outputNamespace.Assets( "materials" ) + "targeting.mtr", materials.c_str( ),
								 materials.Length( ) ) &&
		   PublishGeneratedFile( idStr( "sound/" ) + outputNamespace.assets + "_targeting.sndshd", sounds.c_str( ),
								 sounds.Length( ) );
}
