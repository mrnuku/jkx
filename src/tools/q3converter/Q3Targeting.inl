static bool ExportHudImage( assetSet_t &assets, idStrList &owned, const idStr &source, idStr &path,
							const char *folder = "classic/" ) {
	idStr leaf;
	source.ExtractFileName( leaf );
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 4u * 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing arena HUD art %s", source.c_str( ) );
		return false;
	}
	if ( !SharedSource( source, bytes, "image", path ) ) {
		path = outputNamespace.Assets( "textures" ) + folder + leaf;
	}
	idFileLocal prior( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( prior ) != NULL ) {
		idList<byte> existing;
		existing.SetNum( bytes.Num( ) );
		if ( prior->Length( ) != bytes.Num( ) || prior->Read( existing.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ||
			 memcmp( existing.Ptr( ), bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: conflicting arena HUD art %s", path.c_str( ) );
			return false;
		}
	} else if ( !PublishGeneratedFile( path, bytes.Ptr( ), bytes.Num( ) ) ) {
		return false;
	} else {
		owned.Append( path );
	}
	return true;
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
	if ( !ExportHitFeedback( assets ) ) {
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
	static const char *const jedi[]	   = { "hud/useablehint.tga", "hud/useablehint_circle.tga", "mp/voice_icon.tga",
										   "mp/pduel_icon_lone.tga", "mp/pduel_icon_double.tga" };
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
			const idStr file = stem + ".wav";
			const idStr member =
				idStr( vehicle ? "sound/vehicles/weapons/common/" : "sound/weapons/rocket/" ) + cue + ".mp3";
			assetReference_t sample;
			if ( !assets.Find( member, sample ) ||
				 ( fileSystem->ReadFile( file, NULL ) < 0 && !ExportResolvedSound( assets, sample, file ) ) ) {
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
