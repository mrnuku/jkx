// Copyright (C) 2026 JKX
// Academy vehicle weapon graphs are shared by both damage scales and by
// linked banks. Resolve media once, but emit the binding on every projectile.
static bool VehicleFireSound( assetSet_t &assets, idLexer &lex, const idStr &effect, idDict &seen, idStr &sounds,
							  idStr &output, bool publish ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	idStr	samples;
	idDict	fields;
	while ( lex.ReadToken( &token ) && token != "}" ) {
		if ( token.Icmp( "sounds" ) ) {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( token, value );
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
	range_t count, delay, cull;
	if ( token != "}" || samples.IsEmpty( ) || !count.Read( fields, "count", 2, 1 ) || !delay.Read( fields, "delay" ) ||
		 !cull.Read( fields, "cullrange" ) ) {
		return false;
	}
	const int  voices = RunnerSoundVoices( float( count.v[ 0 ] ), float( count.v[ 1 ] ) );
	const bool even	  = idStr( fields.GetString( "spawnFlags" ) ).Find( "evenDistribution", false ) >= 0;
	const int  full	  = RunnerFullVolume( true, false, false );
	for ( int i = 0; i < voices; ++i ) {
		const idStr shader = "jk3/mounts/" + effect + ( i ? "_voice2" : "" );
		if ( publish ) {
			sounds += VehicleDeclName( shader ) +
					  va( "\n{\nminDistance %d\nmaxDistance %d\n", full, RavenSilentDistance( full ) ) + samples +
					  "}\n";
		}
		const int offset = RunnerVoiceDelay( float( delay.v[ 0 ] ), float( delay.v[ 1 ] ), i, voices );
		output += va( "sound \"shot%d\" { ravenBurst ravenAcademyCount count %g,%g start %g,%g ", i,
					  voices == 1 ? count.v[ 0 ] : 1, voices == 1 ? count.v[ 1 ] : 1,
					  ( even ? offset : delay.v[ 0 ] ) * 0.001, ( even ? offset : delay.v[ 1 ] ) * 0.001 );
		if ( cull.v[ 0 ] > 0 ) {
			output += va( "ravenCampaignCullRange %g ", cull.v[ 0 ] );
		}
		output += "soundShader \"" + shader + "\"\n}\n";
	}
	return voices > 0;
}

static bool VehicleStageFields( idLexer &lex, idDict &fields ) {
	idToken token;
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
		} else if ( !token.Icmp( "shaders" ) || !token.Icmp( "shader" ) || !token.Icmp( "playfx" ) ) {
			if ( !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			// Raven effects also list unquoted shader paths, including the repeater rings.
			const int flags = lex.GetFlags( );
			lex.SetFlags( flags | LEXFL_ALLOWPATHNAMES );
			int index = 0;
			while ( lex.ReadToken( &token ) && token != "]" ) {
				fields.Set( va( "media%d", index++ ), token );
			}
			lex.SetFlags( flags );
		} else if ( !token.Icmp( "size" ) || !token.Icmp( "size2" ) || !token.Icmp( "length" ) ||
					!token.Icmp( "rgb" ) || !token.Icmp( "alpha" ) ) {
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
	return token == "}" && prefix.IsEmpty( ) && !lex.HadError( );
}

static bool VehicleFireFlash( idLexer &lex, bool shake, idStr &output, bool muzzle = false, bool flight = false ) {
	idDict fields;
	if ( !VehicleStageFields( lex, fields ) ) {
		return false;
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
			 !radius.Read( fields, "radius", 2, 10 ) ) {
			return false;
		}
		output +=
			"shake \"shock\" {\nduration " + life.Format( 1000 ) +
			va( "\nravenShake ( %g %g %g %g )\n}\n", intensity.v[ 0 ], intensity.v[ 1 ], radius.v[ 0 ], radius.v[ 1 ] );
		return true;
	}
	// Both Academy schedulers pass only size and RGB to FX_AddLight.
	// Impact stages animate the radius but their particle alpha never dims
	// the light. The AT-ST side muzzle samples one radius for all axes.
	range_t size[ 2 ];
	range_t rgb[ 2 ];
	range_t origin;
	if ( flight && !origin.Read( fields, "origin", 6 ) ) {
		return false;
	}
	idStr	motion;
	if ( !size[ 0 ].Read( fields, "size.start", 2, 1 ) || !size[ 1 ].Read( fields, "size.end", 2, 1 ) ||
		 !rgb[ 0 ].Read( fields, "rgb.start", 6, 1 ) || !rgb[ 1 ].Read( fields, "rgb.end", 6, 1 ) ||
		 !SpriteMotion( fields, "size", "ravenSizeCurve", size[ 0 ], size[ 1 ], motion ) ||
		 !SpriteMotion( fields, "rgb", "ravenRGBCurve", rgb[ 0 ], rgb[ 1 ], motion ) ) {
		return false;
	}
	// The arena muzzle rides the vehicle. SP dispatches the same template
	// at a detached world transform, so its frame stays fixed.
	output += muzzle ? "light \"flash\" { locked\n" : "light \"flash\" {\n";
	output +=
		"light { ravenClock\nduration " + life.Format( 1000 ) + "\nmaterial \"lights/defaultPointLight\"\n" + motion;
	for ( int i = 0; i < 2; ++i ) {
		float tint[ 6 ];
		for ( int j = 0; j < 6; ++j ) {
			tint[ j ] = float( rgb[ i ].v[ j ] );
		}
		char endpoint[ 384 ];
		WriteLightEndpoint( endpoint, float( size[ i ].v[ 0 ] ), float( size[ i ].v[ 1 ] ), tint );
		output += i ? "motion { size { envelope linear } tint { envelope linear } }\nend { " : "start { ";
		if ( !i && flight ) {
			output += "position { box " + origin.Format( ) + " } ";
		}
		output += endpoint;
		output += "}\n";
	}
	output += "}\n}\n";
	return true;
}

static bool VehicleMark( idLexer &lex, idStr &profile ) {
	idDict	fields;
	range_t radius;
	range_t count;
	range_t rotation;
	if ( !VehicleStageFields( lex, fields ) || !radius.Read( fields, "size.start" ) ||
		 !count.Read( fields, "count", 2, 1 ) || !rotation.Read( fields, "rotation" ) ) {
		return false;
	}
	const char *name = fields.GetString( "media0" );
	if ( idStr::Icmp( name, "gfx/damage/burnmark4" ) && idStr::Icmp( name, "gfx/effects/scorch_mp" ) ) {
		return false;
	}
	idStr leaf = name;
	leaf.StripPath( );
	profile += va( "\"mtr_mark\" \"jk3/ships/%s\"\n\"markRange\" \"%d\"\n\"markCount\" \"%g %g\"\n"
				   "\"markRadius\" \"%g %g\"\n\"markRotation\" \"%g %g\"\n",
				   leaf.c_str( ), fields.GetInt( "cullrange" ), count.v[ 0 ], count.v[ 1 ], radius.v[ 0 ],
				   radius.v[ 1 ], rotation.v[ 0 ], rotation.v[ 1 ] );
	return true;
}

static bool VehicleShotSmoke( assetSet_t &assets, idLexer &lex, idDict &seen, idStr &profile, bool publish ) {
	idDict	fields;
	range_t delay;
	range_t count;
	if ( !VehicleStageFields( lex, fields ) || !delay.Read( fields, "delay" ) || !count.Read( fields, "count", 2, 1 ) ||
		 idStr::Icmp( fields.GetString( "media0" ), "volumetric/black_smoke" ) ||
		 idStr::Icmp( fields.GetString( "media1" ), "volumetric/smoke" ) ) {
		return false;
	}
	profile += va( "\"smokeCount\" \"%g %g\"\n\"smokeDelay\" \"%g %g\"\n", count.v[ 0 ], count.v[ 1 ], delay.v[ 0 ],
				   delay.v[ 1 ] );
	for ( int i = 0; i < 2; ++i ) {
		const idStr child = fields.GetString( va( "media%d", i ) );
		idStr		leaf  = child;
		leaf.StripPath( );
		const idStr name = "effects/jk3/ships/" + leaf;
		profile += va( "\"fx_smoke%d\" \"%s\"\n", i, name.c_str( ) );
		if ( seen.FindKey( name ) ) {
			continue;
		}
		const idStr	 source = "effects/" + child + ".efx";
		idList<byte> bytes;
		if ( !Source( assets, source, bytes ) ) {
			return false;
		}
		idLexer input( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, source, lexerFlags );
		idStr	graph = "effect " + name + "\n{\n";
		if ( !input.ExpectTokenString( "Particle" ) ||
			 !Particle( input, "smoke", 0, graph, 0, false, vehicleImages,
						sizeof( vehicleImages ) / sizeof( vehicleImages[ 0 ] ), true, NULL, false, false, NULL, "jk3",
						"jk3/ships", false, true ) ||
			 ( publish && !WriteText( name + ".fx", graph + "}\n" ) ) ) {
			return false;
		}
		seen.SetBool( name, true );
	}
	return true;
}

static bool VehicleFireGraph( assetSet_t &assets, const idStr &effect, idDict &seen, idStr &sounds, idStr &output,
							  idStr &audit, bool publish, int &index, idStr &profile, int &rings, bool muzzle = false,
							  bool flight = false ) {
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
			if ( !VehicleFireFlash( lex, !token.Icmp( "CameraShake" ), output, muzzle, flight ) ) {
				common->Warning( "jkxQ3Convert: invalid %s in %s:%d", token.c_str( ), path.c_str( ),
								 lex.GetLineNum( ) );
				return false;
			}
		} else if ( !token.Icmp( "Line" ) || !token.Icmp( "Tail" ) || !token.Icmp( "Particle" ) ||
					!token.Icmp( "OrientedParticle" ) ) {
			if ( !Particle( lex, "shot", index++, output, 0, !token.Icmp( "Line" ) || !token.Icmp( "Tail" ),
							vehicleImages, sizeof( vehicleImages ) / sizeof( vehicleImages[ 0 ] ), true, NULL, false,
							false, NULL, "jk3", "jk3/ships", !token.Icmp( "OrientedParticle" ), true, false,
							flight ? spriteRotation_t::ACADEMY_MP : spriteRotation_t::NATIVE, false, muzzle,
							flight ? vehicleParticle_t::SHOT : vehicleParticle_t::NONE ) ) {
				common->Warning( "jkxQ3Convert: invalid shot particle %s:%d", path.c_str( ), lex.GetLineNum( ) );
				return false;
			}
		} else if ( !token.Icmp( "FxRunner" ) && effect == "ships/swoop_blasterhit" ) {
			// The immediate spark child shares its parent's point. Its own
			// delayed smoke below retains the independent random choice.
			if ( !lex.SkipUntilString( "[" ) || !lex.ExpectTokenString( "blaster/sparks" ) ||
				 !lex.ExpectTokenString( "]" ) || !lex.ExpectTokenString( "}" ) ||
				 !VehicleFireGraph( assets, "blaster/sparks", seen, sounds, output, audit, publish, index, profile,
									rings ) ) {
				return false;
			}
		} else if ( !token.Icmp( "Decal" ) ) {
			if ( !VehicleMark( lex, profile ) ) {
				return false;
			}
		} else if ( !token.Icmp( "Cylinder" ) && effect == "ships/proton_impact" ) {
			if ( !ReadShockRipple( lex, rings, profile ) ) {
				return false;
			}
		} else if ( !token.Icmp( "FxRunner" ) && ( effect == "atst/wall_impact" || effect == "blaster/sparks" ) ) {
			if ( !VehicleShotSmoke( assets, lex, seen, profile, publish ) ) {
				return false;
			}
		} else if ( !token.Icmp( "Flash" ) && ( effect == "atst/side_alt_explosion" || effect == "ships/mine_impact" ||
												effect == "ships/conc_impact" ) ) {
			// QueueEffectFlash receives the accepted parent once, including
			// remotely broadcast hits, and samples the optional echo there.
			if ( !lex.SkipBracedSection( ) ) {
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
							  idStr &audit, idStr &profiles, bool publish ) {
	// CG_Missile keeps drawing an authored model alongside the shot FX.
	// The arsenal owns the one MD3 used by the retail vehicle weapons.
	const char *model = fields.GetString( "model" );
	if ( *model ) {
		assetReference_t source;
		if ( idStr::Icmp( model, "models/weapons2/merr_sonn/projectile.md3" ) || !assets.Find( model, source ) ) {
			common->Warning( "jkxQ3Convert: unresolved vehicle projectile model %s", model );
			return false;
		}
		cue += "\"model\" \"models/jk3/weapons2/merr_sonn/projectile.lwo\"\n";
	}
	const char *const keys[]  = { "muzzleFX", "impactFX", "shotFX" };
	const char *const slots[] = { "muzzle", "impact", "flight" };
	for ( int i = 0; i < 3; ++i ) {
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
		cue += va( "\"fx_vehicle_%s\" \"%s\"\n", slots[ i ], name.c_str( ) );
		if ( !seen.FindKey( name ) ) {
			idStr output = "effect " + name + "\n{\n";
			int	  index	 = 0;
			idStr profile;
			int	  rings = 0;
			if ( !VehicleFireGraph( assets, effect, seen, sounds, output, audit, publish, index, profile, rings, i == 0,
									i == 2 ) ||
				 !index || ( publish && !WriteText( name + ".fx", output + "}\n" ) ) ) {
				common->Warning( "jkxQ3Convert: invalid shot effect %s", effect.c_str( ) );
				return false;
			}
			if ( !profile.IsEmpty( ) ) {
				profiles += "entityDef vehicle_contact/" + effect + " {\n";
				if ( rings ) {
					profiles += va( "\"spawnclass\" \"jkxThermalShockwave\"\n\"material\" "
									"\"jk3/ships/shock_ripple\"\n\"rings\" \"%d\"\n",
									rings );
				}
				profiles += profile + "}\n";
			}
			seen.SetBool( name, true );
		}
	}
	return true;
}
