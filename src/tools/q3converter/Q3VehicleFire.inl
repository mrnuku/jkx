// Academy vehicle weapon graphs are shared by both damage scales and by
// linked banks. Resolve media once, but emit the binding on every projectile.
static bool VehicleFireSound( assetSet_t &assets, idLexer &lex, const idStr &effect, idDict &seen, idStr &sounds,
							  idStr &output, bool publish ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	idStr	samples;
	while ( lex.ReadToken( &token ) && token != "}" ) {
		if ( token.Icmp( "sounds" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		if ( !lex.ExpectTokenString( "[" ) ) {
			return false;
		}
		while ( lex.ReadToken( &token ) && token != "]" ) {
			char path[ 512 ];
			if ( !archiveView_t::Normalize( token, path ) || idStr::Cmpn( path, "sound/", 6 ) ) {
				return false;
			}
			idStr stem = path + 6;
			stem.StripFileExtension( );
			const idStr sample = "sound/jk3/mounts/" + stem + ".wav";
			if ( !seen.FindKey( sample ) ) {
				if ( publish ) {
					idFile_Memory audio;
					if ( !BuildCampaignSound( assets, path, audio ) ||
						 !WriteAsset( sample, audio.GetDataPtr( ), audio.Length( ) ) ) {
						common->Warning( "jkxQ3Convert: missing shot audio %s", path );
						return false;
					}
				}
				seen.Set( sample, path );
			}
			samples += VehicleDeclName( sample ) + "\n";
		}
	}
	if ( samples.IsEmpty( ) ) {
		return false;
	}
	const idStr shader = "jk3/mounts/" + effect;
	if ( publish ) {
		sounds += VehicleDeclName( shader ) + "\n{\n" + samples + "}\n";
	}
	output += "sound \"shot\" {\nsoundShader \"" + shader + "\"\n}\n";
	return true;
}

static bool VehicleFireFlash( idLexer &lex, bool shake, idStr &output ) {
	idToken token;
	idDict	fields;
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idStr prefix;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( prefix.IsEmpty( ) ) {
				break;
			}
			prefix.Clear( );
		} else if ( !token.Icmp( "size" ) || !token.Icmp( "rgb" ) || !token.Icmp( "alpha" ) ) {
			if ( !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			prefix = token + ".";
		} else {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( prefix + token, value );
		}
	}
	// FxTemplate starts all primitives at 50 ms. Most muzzle lights omit life.
	range_t life;
	if ( !life.Read( fields, "life", 2, 50 ) ) {
		return false;
	}
	if ( shake ) {
		range_t intensity;
		range_t radius;
		if ( !intensity.Read( fields, fields.FindKey( "intensity" ) ? "intensity" : "bounce" ) ||
			 !radius.Read( fields, "radius" ) ) {
			return false;
		}
		output += "shake \"shock\" {\nduration " + life.Format( 1000 ) +
				  va( "\nscale %g\nattenuateEmitter\nattenuation 0,%g\n}\n",
					  ( intensity.v[ 0 ] + intensity.v[ 1 ] ) * 0.5, ( radius.v[ 0 ] + radius.v[ 1 ] ) * 0.5 );
		return true;
	}
	range_t size;
	range_t rgb;
	if ( !size.Read( fields, "size.start" ) || !rgb.Read( fields, "rgb.start", 6, 1 ) ) {
		return false;
	}
	const double start = ( size.v[ 0 ] + size.v[ 1 ] ) * 0.5;
	const double end   = fields.FindKey( "size.end" ) ? fields.GetFloat( "size.end" ) : start;
	const double fade  = fields.GetFloat( "alpha.end", "1" );
	output += "light \"flash\" {\nlight {\nduration " + life.Format( 1000 ) +
			  va( "\nmaterial \"lights/defaultPointLight\"\nstart { size { point %g,%g,%g } tint { box %s } }\n"
				  "motion { size { envelope linear } tint { envelope linear } }\n"
				  "end { size { point %g,%g,%g } tint { point %g,%g,%g } }\n}\n}\n",
				  start, start, start, rgb.Format( ).c_str( ), end, end, end, rgb.v[ 0 ] * fade, rgb.v[ 1 ] * fade,
				  rgb.v[ 2 ] * fade );
	return true;
}

static bool VehicleFireGraph( assetSet_t &assets, const idStr &effect, idDict &seen, idStr &sounds, idStr &output,
							  idStr &audit, bool publish, int &index ) {
	const idStr	 path = "effects/" + effect + ".efx";
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( !token.Icmp( "repeatDelay" ) ) {
			lex.ParseInt( );
		} else if ( !token.Icmp( "Sound" ) ) {
			if ( !VehicleFireSound( assets, lex, effect, seen, sounds, output, publish ) ) {
				common->Warning( "jkxQ3Convert: invalid %s in %s:%d", token.c_str( ), path.c_str( ),
								 lex.GetLineNum( ) );
				return false;
			}
		} else if ( !token.Icmp( "Light" ) || !token.Icmp( "CameraShake" ) ) {
			if ( !VehicleFireFlash( lex, !token.Icmp( "CameraShake" ), output ) ) {
				common->Warning( "jkxQ3Convert: invalid %s in %s:%d", token.c_str( ), path.c_str( ),
								 lex.GetLineNum( ) );
				return false;
			}
		} else if ( !token.Icmp( "Line" ) || !token.Icmp( "Tail" ) || !token.Icmp( "Particle" ) ||
					!token.Icmp( "OrientedParticle" ) ) {
			if ( !Particle( lex, "shot", index++, output, 0, !token.Icmp( "Line" ) || !token.Icmp( "Tail" ),
							vehicleImages, sizeof( vehicleImages ) / sizeof( vehicleImages[ 0 ] ), true, NULL, false,
							false, NULL, "jk3", "jk3/ships", !token.Icmp( "OrientedParticle" ), true ) ) {
				common->Warning( "jkxQ3Convert: invalid shot particle %s:%d", path.c_str( ), lex.GetLineNum( ) );
				return false;
			}
		} else if ( !token.Icmp( "FxRunner" ) && effect == "ships/swoop_blasterhit" ) {
			// This runner has one immediate child. Smoke further down the graph
			// selects a delayed random child, which cannot be flattened.
			if ( !lex.SkipUntilString( "[" ) || !lex.ExpectTokenString( "blaster/sparks" ) ||
				 !lex.ExpectTokenString( "]" ) || !lex.ExpectTokenString( "}" ) ||
				 !VehicleFireGraph( assets, "blaster/sparks", seen, sounds, output, audit, publish, index ) ) {
				return false;
			}
		} else {
			audit += "unsupported-shot-stage " + effect + " " + token + "\n";
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
		}
	}
	return !lex.HadError( );
}

static bool VehicleFireMedia( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &sounds, idStr &cue,
							  idStr &audit, bool publish ) {
	const char *const keys[] = { "muzzleFX", "impactFX" };
	for ( int i = 0; i < 2; ++i ) {
		idStr effect = fields.GetString( keys[ i ] );
		if ( effect.IsEmpty( ) ) {
			continue;
		}
		effect.ToLower( );
		assetReference_t source;
		if ( !assets.Find( "effects/" + effect + ".efx", source ) ) {
			audit += "missing-shot-effect " + effect + "\n";
			continue;
		}
		const idStr name = "effects/jk3/" + effect;
		cue += va( "\"fx_vehicle_%s\" \"%s\"\n", i ? "impact" : "muzzle", name.c_str( ) );
		if ( !seen.FindKey( name ) ) {
			idStr output = "effect " + name + "\n{\n";
			int	  index	 = 0;
			if ( !VehicleFireGraph( assets, effect, seen, sounds, output, audit, publish, index ) || !index ||
				 ( publish && !WriteText( name + ".fx", output + "}\n" ) ) ) {
				common->Warning( "jkxQ3Convert: invalid shot effect %s", effect.c_str( ) );
				return false;
			}
			seen.SetBool( name, true );
		}
	}
	return true;
}
