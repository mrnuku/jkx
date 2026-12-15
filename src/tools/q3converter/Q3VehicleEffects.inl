// Media referenced by Academy vehicle destruction and boost effects.
// The two one-shot sequences use the Academy shader frame rates.
static const image_t vehicleImages[] = { { "gfx/effects/plume1", "gfx/effects/plume1.jpg" },
										 { "gfx/effects/plume2", "gfx/effects/plume2.jpg" },
										 { "gfx/effects/metal_shard", "gfx/effects/metal_shard.tga" },
										 { "gfx/effects/burst", "gfx/effects/burst.tga" },
										 { "gfx/misc/exp02_2", "gfx/misc/exp02_2.jpg" },
										 { "gfx/misc/exp02_3", "gfx/misc/exp02_3.jpg" },
										 { "gfx/exp/rocket_explosion", "gfx/exp/rocket_" },
										 { "gfx/exp/explosion1", "gfx/exp/exp1_" },
										 { "gfx/effects/alpha_smoke2", "gfx/effects/alpha_smoke2.tga" },
										 { "gfx/misc/dotfill_a", "gfx/misc/dotfill_a.tga" },
										 { "gfx/misc/spark", "gfx/misc/spark.jpg" },
										 { "gfx/misc/probechunk01", "gfx/misc/probechunk01.tga" },
										 { "gfx/misc/probechunk02", "gfx/misc/probechunk02.tga" },
										 { "gfx/misc/probechunk03", "gfx/misc/probechunk03.tga" },
										 { "gfx/misc/exp01_1", "gfx/misc/exp01_1.jpg" },
										 { "gfx/misc/exp01_2", "gfx/misc/exp01_2.jpg" },
										 { "gfx/misc/steam", "gfx/misc/steam.jpg" },
										 { "gfx/effects/caustic1", "gfx/effects/caustic2.tga" },
										 { "gfx/misc/fxflare", "gfx/misc/flare.jpg" },
										 { "gfx/effects/gcircle", "gfx/effects/gcircle.tga" },
										 { "gfx/misc/steam2", "gfx/misc/steam2.jpg" } };

static bool VehicleExplosionImages( assetSet_t &assets ) {
	idStr materials;
	for ( const image_t &image : vehicleImages ) {
		idStr name = image.shader;
		name.StripPath( );
		materials += "jk3/ships/" + name + "\n{\ntranslucent\nnoShadows\ntwoSided\n";
		const int rate = name == "rocket_explosion" ? 6 : name == "explosion1" ? 7 : 0;
		for ( int i = 0; i < ( rate ? 7 : 1 ); ++i ) {
			idStr source = image.source;
			if ( rate ) {
				source += va( "%d.jpg", i + 1 );
			}
			idStr leaf = source;
			leaf.StripPath( );
			const idStr path = "textures/jk3/ships/" + leaf;
			if ( !CopyImage( assets, source, path ) ) {
				return false;
			}
			materials += "{\n";
			if ( rate ) {
				materials +=
					va( "if ( ( time * %d ) %% 7 >= %d ) && ( ( time * %d ) %% 7 < %d )\n", rate, i, rate, i + 1 );
			}
			materials += source.Find( ".tga" ) >= 0 && name != "burst" && name != "caustic1" && name != "gcircle"
							 ? "blend blend\n"
							 : "blend add\n";
			materials += "map " + path + "\nclamp\nvertexColor\n}\n";
		}
		materials += "}\n";
	}
	return WriteText( "materials/jk3/vehicle_explosion.mtr", materials );
}

static bool VehicleFlash( idLexer &lex, bool shake, idStr &output ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idDict	fields;
	idToken key;
	while ( lex.ReadToken( &key ) && key != "}" ) {
		if ( key == "alpha" ) {
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
		} else if ( key == "size" ) {
			if ( !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			while ( lex.ReadToken( &key ) && key != "}" ) {
				idStr value;
				lex.ReadRestOfLine( value );
				value.StripTrailingWhitespace( );
				fields.Set( key, value );
			}
		} else {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( key, value );
		}
	}
	range_t life;
	if ( !life.Read( fields, "life" ) || life.v[ 0 ] <= 0 ) {
		return false;
	}
	if ( shake ) {
		range_t radius;
		range_t bounce;
		if ( !radius.Read( fields, "radius" ) || !bounce.Read( fields, "bounce" ) ) {
			return false;
		}
		output += "shake \"shock\" {\nduration " + life.Format( 1000 ) +
				  va( "\nscale %g\nattenuateEmitter\nattenuation 0,%g\n}\n", ( bounce.v[ 0 ] + bounce.v[ 1 ] ) * 0.5,
					  ( radius.v[ 0 ] + radius.v[ 1 ] ) * 0.5 );
	} else {
		const int start = fields.GetInt( "start" );
		const int end	= fields.GetInt( "end" );
		if ( start <= 0 || end < 0 ) {
			return false;
		}
		output +=
			"light \"flash\" {\nlight {\nduration " + life.Format( 1000 ) +
			va( "\nmaterial \"lights/defaultPointLight\"\nstart { size { point %d,%d,%d } tint { point 1,1,1 } }\n"
				"motion { size { envelope linear } tint { envelope linear } }\n"
				"end { size { point %d,%d,%d } tint { point 0,0,0 } }\n}\n}\n",
				start, start, start, end, end, end );
	}
	return true;
}

static bool VehicleBurst( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &sounds, idStr &actor,
						  bool turbo ) {
	const idStr effect = fields.GetString( turbo ? "turboStartFX" : "explodeFX" );
	if ( effect.IsEmpty( ) ) {
		return true;
	}
	if ( turbo ? effect != "ships/swoop_turbo_start"
			   : ( effect != "ships/swoop_explosion" && effect != "ships/ship_explosion2" ) ) {
		common->Warning( "jkxQ3Convert: unsupported vehicle burst %s", effect.c_str( ) );
		return false;
	}
	const char *key	   = turbo ? "turboStart" : "death";
	const idStr shader = turbo ? "jk3/mounts/fireburst" : "jk3/mounts/tieexplode";
	actor += va( "\"fx_%s\" \"effects/jk3/%s\"\n\"snd_%s\" \"%s\"\n", key, effect.c_str( ), key, shader.c_str( ) );
	if ( !seen.FindKey( "vehicleImages" ) ) {
		if ( !VehicleExplosionImages( assets ) ) {
			return false;
		}
		seen.SetBool( "vehicleImages", true );
	}
	if ( seen.FindKey( effect ) ) {
		return true;
	}
	const idStr	 path = "effects/" + effect + ".efx";
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idStr	output = "effect effects/jk3/" + effect + "\n{\nsize 640\n";
	idToken token;
	int		index = 0;
	bool	audio = false;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "repeatDelay" ) {
			lex.ParseInt( );
		} else if ( token == "Particle" || token == "Tail" ) {
			if ( !Particle( lex, "debris", index++, output, 0, token == "Tail", vehicleImages,
							sizeof( vehicleImages ) / sizeof( vehicleImages[ 0 ] ), true ) ) {
				common->Warning( "jkxQ3Convert: unsupported particle %s line %d", path.c_str( ), lex.GetLineNum( ) );
				return false;
			}
		} else if ( token == "Light" || token == "CameraShake" ) {
			if ( !VehicleFlash( lex, token == "CameraShake", output ) ) {
				return false;
			}
		} else if ( token == "Sound" ) {
			const char *source = turbo ? "sound/effects/fireburst.mp3" : "sound/weapons/tie_fighter/tieexplode.wav";
			if ( !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			if ( lex.CheckTokenString( "name" ) ) {
				lex.SkipRestOfLine( );
			}
			if ( !lex.ExpectTokenString( "sounds" ) || !lex.ExpectTokenString( "[" ) ||
				 !lex.ExpectTokenString( source ) || !lex.ExpectTokenString( "]" ) || !lex.ExpectTokenString( "}" ) ) {
				return false;
			}
			if ( !seen.FindKey( shader ) ) {
				const idStr	  dest = "sound/" + shader + ".wav";
				idFile_Memory sample;
				if ( !BuildCampaignSound( assets, source, sample ) ||
					 !WriteAsset( dest, sample.GetDataPtr( ), sample.Length( ) ) ) {
					return false;
				}
				sounds += shader + "\n{\n" + dest + "\n}\n";
				seen.SetBool( shader, true );
			}
			audio = true;
		} else if ( token == "Cylinder" || token == "Emitter" ) {
			common->Printf( "jkxQ3Convert: pending %s primitive in %s\n", token.c_str( ), path.c_str( ) );
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
		} else {
			return false;
		}
	}
	seen.SetBool( effect, true );
	return audio && index && !lex.HadError( ) && WriteText( "effects/jk3/" + effect + ".fx", output + "}\n" );
}
