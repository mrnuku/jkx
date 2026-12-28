// Copyright (C) 2026 JKX
// CG_CreateSurfaceDebris uses an independent model emitter for each
// authored lost-part graph. The effect handle may select several MD3s.
static bool ShipPartMesh( assetSet_t &assets, const idStr &member, idDict &seen, idStr &model, idStr &material ) {
	idStr stem = member;
	stem.StripPath( );
	stem.StripFileExtension( );
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || !idStr::CheckExtension( member, ".md3" ) ) {
		return false;
	}
	model	 = "models/jk3/ships/" + stem + ".lwo";
	material = "jk3/ships/debris/" + stem;
	if ( seen.FindKey( model ) ) {
		return member.Icmp( seen.GetString( model ) ) == 0;
	}
	idList<byte>		  bytes;
	idList<surfaceMesh_t> meshes;
	bspSettings_t		  limits;
	if ( !Source( assets, member, bytes ) || !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ) - 1, limits, meshes ) ||
		 meshes.Num( ) != 1 ) {
		common->Warning( "jkxQ3Convert: unsupported ship part %s", member.c_str( ) );
		return false;
	}
	idStr source = meshes[ 0 ].shader.name;
	source.SetFileExtension( "jpg" );
	idStr image = "textures/jk3/ships/" + source;
	if ( !seen.FindKey( image ) ) {
		if ( !CopyImage( assets, source, image ) ) {
			return false;
		}
		seen.SetBool( image, true );
	}
	lwoSettings_t settings;
	const char	 *name		   = material.c_str( );
	settings.materialNames	   = &name;
	settings.materialNameCount = 1;
	idFile_Memory file;
	lwoReport_t	  report;
	if ( !WriteLwoStaticMeshes( meshes, file, settings, report ) ||
		 !WriteAsset( model, file.GetDataPtr( ), file.Length( ) ) ||
		 !WriteText( "materials/jk3/debris_" + stem + ".mtr",
					 material + "\n{\nnoShadows\ndiffusemap " + image + "\n}\n" ) ) {
		return false;
	}
	seen.Set( model, member );
	return true;
}

static bool ShipPartEmitter( assetSet_t &assets, idDict &seen, const idStr &effect, idStr &actor, const char *key ) {
	const idStr	 path = "effects/" + effect + ".efx";
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path,
				 ( lexerFlags & ~LEXFL_NOERRORS ) | LEXFL_NOFATALERRORS );
	if ( !lex.ExpectTokenString( "repeatDelay" ) || lex.ParseInt( ) <= 0 || !lex.ExpectTokenString( "Emitter" ) ||
		 !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "name" ) ) {
		return false;
	}
	lex.SkipRestOfLine( );
	const char *const flags[] = { "flags", "useModel", "emitFx", "spawnFlags", "absoluteAccel", "life" };
	for ( const char *flag : flags ) {
		if ( !lex.ExpectTokenString( flag ) ) {
			return false;
		}
	}
	const int life	  = lex.ParseInt( );
	const int longest = lex.ParseInt( );
	if ( life <= 0 || longest < life || longest > 60000 ) {
		return false;
	}
	actor += va( "\"%sLife\" \"%d %d\"\n", key, life, longest );
	const char *const ranges[] = { "origin", "angleDelta", "velocity" };
	for ( const char *range : ranges ) {
		if ( !lex.CheckTokenString( range ) ) {
			if ( !idStr::Cmp( range, "origin" ) ) {
				continue;
			}
			return false;
		}
		for ( int j = 0; j < 2; ++j ) {
			idVec3 value;
			for ( int axis = 0; axis < 3; ++axis ) {
				value[ axis ] = lex.ParseFloat( );
			}
			actor += va( "\"%s_%s%d\" \"%s\"\n", key, range, j, value.ToString( 4 ) );
		}
	}
	if ( !lex.ExpectTokenString( "density" ) ) {
		return false;
	}
	const float density = lex.ParseFloat( );
	const float high	= lex.ParseFloat( );
	if ( density <= 0 || high < density || !lex.ExpectTokenString( "models" ) || !lex.ExpectTokenString( "[" ) ) {
		return false;
	}
	actor += va( "\"%sDensity\" \"%g %g\"\n", key, density, high );
	idToken member;
	int		count = 0;
	// X-wing and Z-95 use unquoted hyphenated directories. Retain the
	// numeric lexer for signed velocity ranges above the media list.
	lex.SetFlags( lexerFlags | LEXFL_ONLYSTRINGS );
	while ( lex.ReadToken( &member ) && member != "]" ) {
		idStr model;
		idStr material;
		if ( !ShipPartMesh( assets, member, seen, model, material ) ) {
			common->Warning( "jkxQ3Convert: could not export %s from %s at line %d", member.c_str( ), path.c_str( ),
							 lex.GetLineNum( ) );
			return false;
		}
		actor += va( "\"%sModel%d\" \"%s\"\n", key, count++, model.c_str( ) );
	}
	actor += va( "\"%sCount\" \"%d\"\n", key, count );
	const char *const end[] = { "emitfx", "[", "emitter/smoke_trail_fire", "]", "}" };
	for ( const char *word : end ) {
		if ( !lex.ExpectTokenString( word ) ) {
			return false;
		}
	}
	return count > 0 && !lex.HadError( ) && !lex.ReadToken( &member );
}

static bool ShipParts( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &actor ) {
	if ( !fields.GetBool( "surfDestruction" ) ) {
		return true;
	}
	const char *const parts[] = { "lwingFX", "rwingFX", "noseFX" };
	for ( const char *part : parts ) {
		const idStr effect = fields.GetString( part );
		if ( !effect.IsEmpty( ) && !ShipPartEmitter( assets, seen, effect, actor, part ) ) {
			common->Warning( "jkxQ3Convert: invalid lost-part emitter %s", effect.c_str( ) );
			return false;
		}
	}
	return VehiclePulse( assets, fields, seen, actor, NULL, "vehPartTrail", "emitter/smoke_trail_fire" );
}

// The two cylinders share the thermal radius envelope. Unlike thermal,
// their axis follows the positive Z of the destroyed surface.
static bool ShipCylinder( idLexer &lex, idStr &profile, int index, bool swoop ) {
	if ( index >= 2 || !lex.ExpectTokenString( "{" ) ||
		 ( swoop &&
		   ( !lex.ExpectTokenString( "spawnFlags" ) || !lex.ExpectTokenString( "rgbComponentInterpolation" ) ) ) ||
		 !lex.ExpectTokenString( "life" ) ) {
		return false;
	}
	const int life = lex.ParseInt( );
	if ( life <= 0 || !lex.ExpectTokenString( "origin" ) ) {
		return false;
	}
	const float offset = lex.ParseFloat( );
	if ( lex.ParseFloat( ) != 0 || lex.ParseFloat( ) != 0 ) {
		return false;
	}
	if ( swoop ) {
		if ( !lex.ExpectTokenString( "rgb" ) || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "start" ) ) {
			return false;
		}
		const float red	  = lex.ParseFloat( );
		const float green = lex.ParseFloat( );
		const float blue  = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "}" ) || !lex.ExpectTokenString( "alpha" ) || !lex.ExpectTokenString( "{" ) ||
			 !lex.ExpectTokenString( "start" ) ) {
			return false;
		}
		const float alpha = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "end" ) || lex.ParseFloat( ) != 0 || !lex.ExpectTokenString( "parm" ) ) {
			return false;
		}
		const float split = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "flags" ) || !lex.ExpectTokenString( "linear" ) ||
			 !lex.ExpectTokenString( "nonlinear" ) || !lex.ExpectTokenString( "}" ) ) {
			return false;
		}
		profile +=
			va( "\"tint%d\" \"%g %g %g %g\"\n\"alphaSplit%d\" \"%g\"\n", index, red, green, blue, alpha, index, split );
	} else if ( !lex.ExpectTokenString( "alpha" ) || !lex.SkipBracedSection( ) ) {
		return false;
	}
	const char *const sizes[] = { "size", "size2" };
	for ( const char *size : sizes ) {
		if ( !lex.ExpectTokenString( size ) || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "start" ) ) {
			return false;
		}
		const float start = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "end" ) ) {
			return false;
		}
		const float end = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "parm" ) ) {
			return false;
		}
		const float split = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "flags" ) || !lex.ExpectTokenString( "linear" ) ||
			 !lex.ExpectTokenString( "nonlinear" ) || !lex.ExpectTokenString( "}" ) ) {
			return false;
		}
		profile += va( "\"%s_%d\" \"%g %g %g\"\n", size, index, start, end, split );
	}
	if ( !lex.ExpectTokenString( "length" ) || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "start" ) ) {
		return false;
	}
	const float start = lex.ParseFloat( );
	float		end	  = start;
	if ( lex.CheckTokenString( "end" ) ) {
		end = lex.ParseFloat( );
		if ( !lex.ExpectTokenString( "flags" ) || !lex.ExpectTokenString( "linear" ) ) {
			return false;
		}
	}
	const char *const tail[] = { "}", "shaders", "[", swoop ? "gfx/misc/grayRing" : "gfx/misc/shockwave", "]", "}" };
	for ( const char *word : tail ) {
		if ( !lex.ExpectTokenString( word ) ) {
			return false;
		}
	}
	profile += va( "\"life%d\" \"%d\"\n\"extent%d\" \"%g %g %g\"\n", index, life, index, offset, start, end );
	return !lex.HadError( );
}

static bool ShipFragments( assetSet_t &assets, idDict &seen, idLexer &lex, idStr &output ) {
	// Hull and detached-surface bursts share one emitter. Each fragment
	// chooses its model independently, including two copies of one leg.
	if ( !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "flags" ) || !lex.ExpectTokenString( "useModel" ) ||
		 !lex.ExpectTokenString( "useBBox" ) || !lex.ExpectTokenString( "usePhysics" ) ) {
		return false;
	}
	idToken field;
	idDict	fields;
	while ( lex.ReadToken( &field ) && field != "models" ) {
		if ( field == "}" || fields.FindKey( field ) ) {
			return false;
		}
		idStr value;
		lex.ReadRestOfLine( value );
		value.StripTrailingWhitespace( );
		fields.Set( field, value );
	}
	range_t count, life, bounce, origin, angle, delta, velocity, gravity, mins, maxs;
	if ( fields.GetNumKeyVals( ) != 10 || !count.Read( fields, "count" ) || !life.Read( fields, "life" ) ||
		 !bounce.Read( fields, "bounce" ) || !origin.Read( fields, "origin", 6 ) || !angle.Read( fields, "angle", 6 ) ||
		 !delta.Read( fields, "angleDelta", 6 ) || !velocity.Read( fields, "velocity", 6 ) ||
		 !gravity.Read( fields, "gravity" ) || !mins.Read( fields, "min", 3 ) || !maxs.Read( fields, "max", 3 ) ||
		 life.v[ 0 ] <= 0 || life.v[ 1 ] > 60000 || count.v[ 0 ] < 0 || count.v[ 1 ] > 2 ||
		 !lex.ExpectTokenString( "[" ) ) {
		return false;
	}
	// Both retail files specify an inverted box on all axes. Never feed
	// an invalid trace model into Q4. Model particles retain their point trace.
	for ( int i = 0; i < 3; ++i ) {
		if ( mins.v[ i ] != -1 || maxs.v[ i ] != -2 ) {
			return false;
		}
	}
	output += "spawner \"legs\" { ravenBurst ravenAcademyCount count " + count.Format( ) + "\nmodel { duration " +
			  life.Format( 1000 ) + " ravenGravity " + gravity.Format( ) + " ravenAcademyProbe impact { bounce " +
			  bounce.Format( ) + " }\n";
	for ( int i = 0; i < 2; ++i ) {
		idToken member;
		idStr	model;
		idStr	material;
		if ( !lex.ReadToken( &member ) || !ShipPartMesh( assets, member, seen, model, material ) ) {
			return false;
		}
		if ( i ) {
			output += "ravenModel \"" + model + "\"\n";
		} else {
			output += "material \"" + material + "\" model \"" + model + "\"\n";
		}
	}
	output += "start { position { box " + origin.Format( ) + " } velocity { box " + velocity.Format( ) +
			  " } size { point 1,1,1 } rotate { box " + angle.Format( 360 ) +
			  " } }\nmotion { rotate { envelope linear } } end { rotate { box " + delta.Format( 360 ) +
			  " relative } }\n}\n}\n";
	return lex.ExpectTokenString( "]" ) && lex.ExpectTokenString( "}" );
}
