// Copyright (C) 2026 JKX
// Media referenced by Academy vehicle destruction and boost effects.
// The one-shot sequences use the Academy shader frame rates.
static const image_t vehicleImages[] = { { "gfx/effects/blasterfrontflash", "gfx/effects/blasterfrontflash.jpg" },
										 { "gfx/effects/blaster_blob", "gfx/effects/blaster_blob.tga" },
										 { "gfx/effects/blaster_blob_gs", "gfx/effects/blaster_blob_gs.tga" },
										 { "gfx/effects/flare1", "gfx/effects/flare1.jpg" },
										 { "gfx/effects/eplosion_wave", "gfx/effects/eplosion_wave.jpg" },
										 { "gfx/misc/spark4", "gfx/misc/spark4.jpg" },
										 { "gfx/misc/mine", "gfx/misc/mine.jpg" },
										 { "gfx/effects/blastersideflash", "gfx/effects/blastersideflash.jpg" },
										 { "gfx/effects/bryarfrontflash", "gfx/effects/bryarfrontflash.jpg" },
										 { "gfx/effects/bryarsideflash", "gfx/effects/bryarsideflash.jpg" },
										 { "effects/fire", "gfx/effects/fire.jpg" },
										 { "gfx/effects/embers", "gfx/effects/embers.jpg" },
										 { "gfx/effects/shock_ball", "gfx/effects/shock_ball.jpg" },
										 { "gfx/effects/whiteglow", "gfx/effects/whiteglow.jpg" },
										 { "gfx/effects/wookie1", "gfx/effects/wookie1.jpg" },
										 { "gfx/misc/spark2", "gfx/misc/spark2.jpg" },
										 { "gfx/misc/spark3", "gfx/misc/spark3.jpg" },
										 { "gfx/misc/steam3", "gfx/misc/steam3.jpg" },
										 { "gfx/misc/spikeb", "gfx/effects/spikeb.jpg" },
										 { "gfx/exp/wookie", "gfx/exp/kwookie" },
										 { "gfx/exp/slower_rocket_explosion", "gfx/exp/rocket_" },
										 { "gfx/effects/plume1", "gfx/effects/plume1.jpg" },
										 { "gfx/misc/black_smoke", "gfx/effects/black_smoke.tga" },
										 { "gfx/effects/fire2", "gfx/effects/fire2.jpg" },
										 { "gfx/effects/fire3", "gfx/effects/fire3.jpg" },
										 { "gfx/effects/fire4", "gfx/effects/fire4.jpg" },
										 { "gfx/effects/whiteflare", "gfx/effects/whiteflare.jpg" },
										 { "gfx/effects/alpha_smoke", "gfx/effects/alpha_smoke.tga" },
										 { "gfx/effects/fire_radial", "gfx/effects/fire_radial.jpg" },
										 { "gfx/effects/flamejet", "gfx/effects/flamejet.jpg" },
										 { "gfx/effects/saberflare", "gfx/effects/saberflare.jpg" },
										 { "sun", "gfx/misc/sun.jpg" },
										 { "sun2", "gfx/misc/sun.jpg" },
										 { "gfx/misc/blueline", "gfx/misc/blueline.jpg" },
										 { "gfx/effects/sabers/blue_line", "gfx/effects/sabers/blue_line.jpg" },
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
		const int rate = name == "wookie"					 ? 17
						 : name == "slower_rocket_explosion" ? 9
						 : name == "rocket_explosion"		 ? 6
						 : name == "explosion1"				 ? 7
															 : 0;
		// The seventh wookie shader frame is black, not kwookie7.
		const int frames = name == "wookie" ? 6 : rate ? 7 : 1;
		for ( int i = 0; i < frames; ++i ) {
			idStr source = image.source;
			if ( rate ) {
				source += va( "%d.jpg", i + 1 );
			}
			idStr leaf = source;
			leaf.StripPath( );
			const idStr path = "textures/jk3/ships/" + leaf;
			// Sun and rocket shader variants share source frames.
			if ( name != "sun2" && name != "slower_rocket_explosion" && !CopyImage( assets, source, path ) ) {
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
			materials += "map " + path + "\nclamp\n";
			if ( name == "flare1" ) {
				materials += "rotate time * -0.011111111\n"; // tcMod rotate 4 degrees per second
			}
			if ( name != "mine" ) {
				materials += "vertexColor\n";
			}
			materials += "}\n";
		}
		materials += "}\n";
	}
	// marks.shader maps burnmark4 to the third burn image. The proton
	// ripple has two independent, oppositely scrolling modulation passes.
	idStr ripple = "textures/jk3/ships/shock_ripple.jpg";
	idStr ring	 = "textures/jk3/ships/grayring.jpg";
	if ( !CopyImage( assets, "gfx/damage/burnmark3.tga", "textures/jk3/ships/burnmark3.tga" ) ||
		 !CopyImage( assets, "gfx/effects/scorch_mp.tga", "textures/jk3/ships/scorch_mp.tga" ) ||
		 !CampaignImage( assets, "gfx/effects/shock_ripple.jpg", ripple ) ||
		 !CampaignImage( assets, "gfx/misc/grayring.jpg", ring ) ) {
		return false;
	}
	materials +=
		"jk3/ships/burnmark4\n{\ntranslucent\nnoShadows\npolygonOffset\ndecalInfo 10 1 ( 1 1 1 1 ) ( 1 1 1 0 )\n"
		"{\nblend blend\nmap textures/jk3/ships/burnmark3.tga\nclamp\nvertexColor\n}\n}\n"
		"jk3/ships/scorch_mp\n{\ntranslucent\nnoShadows\ntwoSided\npolygonOffset\ndecalInfo 10 1 ( 1 1 1 1 ) ( 1 1 1 0 "
		")\n"
		"{\nblend blend\nmap textures/jk3/ships/scorch_mp.tga\nclamp\nvertexColor\n}\n}\n"
		"jk3/ships/shock_ripple\n{\ntranslucent\nnoShadows\ntwoSided\n";
	ShockRippleStages( materials, ripple );
	materials += "}\n";
	materials += "jk3/ships/grayring\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\nmap " + ring +
				 "\nvertexColor\nscale 2, 1\n}\n}\n";
	return WriteText( "materials/jk3/vehicle_explosion.mtr", materials );
}

// Reuse the pulse parser so CG_BoltedEffects and the loop scheduler own
// the clock. A persistent emitter would outlive the vehicle after detonation.
static bool VehiclePulse( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &actor, const char *key,
						  const char *binding, const char *expected,
						  vehicleParticle_t vehicle = vehicleParticle_t::NONE ) {
	const idStr effect = key ? fields.GetString( key ) : expected;
	if ( effect.IsEmpty( ) || effect.Icmp( expected ) ) {
		return true;
	}
	const idStr path	 = "effects/" + effect + ".efx";
	const idStr interval = "repeat_" + effect;
	if ( !seen.FindKey( interval ) ) {
		idList<byte> bytes;
		if ( !Source( assets, path, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
		idStr	output = "effect effects/jk3/" + effect + "\n{\nsize 256\n";
		idToken token;
		int		count = 0;
		int		delay = 300; // FxScheduler default when no repeatDelay is authored.
		while ( lex.ReadToken( &token ) ) {
			if ( !token.Icmp( "repeatDelay" ) && !count ) {
				delay = lex.ParseInt( );
				continue;
			}
			const bool electricity = !token.Icmp( "Electricity" );
			const bool tail		   = !token.Icmp( "Tail" ) || !token.Icmp( "Line" ) || electricity;
			if ( ( !tail && token.Icmp( "Particle" ) ) ||
				 !Particle( lex, binding, count++, output, 0, tail, vehicleImages,
							sizeof( vehicleImages ) / sizeof( vehicleImages[ 0 ] ), true, NULL, false, false, NULL,
							NULL, NULL, false, true, electricity, spriteRotation_t::NATIVE, false, false, vehicle ) ) {
				common->Warning( "jkxQ3Convert: unsupported vehicle pulse %s line %d", path.c_str( ),
								 lex.GetLineNum( ) );
				return false;
			}
		}
		if ( lex.HadError( ) || !count || delay <= 0 ||
			 !WriteText( "effects/jk3/" + effect + ".fx", output + "}\n" ) ) {
			return false;
		}
		seen.SetInt( interval, delay );
	}
	actor += va( "\"fx_%s\" \"effects/jk3/%s\"\n\"%sDelay\" \"%d\"\n", binding, effect.c_str( ), binding,
				 seen.GetInt( interval ) );
	return true;
}

#include "Q3ShipDebris.inl"

static bool VehicleFlightEffects( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &actor ) {
	const char *const engines[] = { "ships/shuttle_exhaust", "ships/tiebomber_exhaust", "ships/tiefighter_exhaust",
									"ships/xwing_exhaust" };
	for ( const char *engine : engines ) {
		if ( !VehiclePulse( assets, fields, seen, actor, "exhaustFX", "vehExhaust", engine,
							vehicleParticle_t::FIGHTER_EXHAUST ) ||
			 !VehiclePulse( assets, fields, seen, actor, "turboFX", "vehTurbo", va( "%s_turbo", engine ),
							vehicleParticle_t::FIGHTER_EXHAUST ) ) {
			return false;
		}
	}
	return ShipParts( assets, fields, seen, actor ) &&
		   VehiclePulse( assets, fields, seen, actor, "injureFX", "vehInjure", "ships/lightdmg" ) &&
		   VehiclePulse( assets, fields, seen, actor, "dmgFX", "vehDamage", "ships/heavydmg" );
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
		if ( !radius.Read( fields, "radius", 2, 10 ) ||
			 !bounce.Read( fields, fields.FindKey( "intensity" ) ? "intensity" : "bounce" ) ) {
			return false;
		}
		output += "shake \"shock\" {\nduration " + life.Format( 1000 ) +
				  va( "\nravenShake ( %g %g %g %g )\n}\n", bounce.v[ 0 ], bounce.v[ 1 ], radius.v[ 0 ], radius.v[ 1 ] );
	} else {
		const int start = fields.GetInt( "start" );
		const int end	= fields.GetInt( "end" );
		if ( start <= 0 || end < 0 ) {
			return false;
		}
		// Both Academy ship flashes specify linear radius and no RGB.
		// CLight::Update does not evaluate the separate particle alpha.
		output += "light \"flash\" {\nlight { ravenClock\nduration " + life.Format( 1000 ) +
				  "\nmaterial \"lights/defaultPointLight\"\nstart { ";
		char endpoint[ 384 ];
		WriteLightEndpoint( endpoint, start, start, NULL );
		output += endpoint;
		output += "}\nmotion { size { envelope linear } }\nend { ";
		WriteLightEndpoint( endpoint, end, end, NULL );
		output += endpoint;
		output += "}\n}\n}\n";
	}
	return true;
}

static bool VehicleBurst( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &sounds, idStr &actor,
						  idStr &contacts, bool turbo, bool detached = false ) {
	const idStr effect = detached ? "ships/dest_destroyed" : fields.GetString( turbo ? "turboStartFX" : "explodeFX" );
	if ( effect.IsEmpty( ) ) {
		return true;
	}
	if ( !detached && ( turbo ? effect != "ships/swoop_turbo_start"
							  : ( effect != "ships/swoop_explosion" && effect != "ships/ship_explosion2" ) ) ) {
		common->Warning( "jkxQ3Convert: unsupported vehicle burst %s", effect.c_str( ) );
		return false;
	}
	const char *key	   = detached ? "vehDetached" : turbo ? "turboStart" : "death";
	const idStr shader = turbo ? "jk3/mounts/fireburst" : "jk3/mounts/tieexplode";
	const bool	hull   = !detached && !turbo;
	const bool	swoop  = effect == "ships/swoop_explosion";
	actor += va( "\"fx_%s\" \"effects/jk3/%s\"\n\"snd_%s\" \"%s\"\n", hull ? "vehicleExplosion" : key, effect.c_str( ),
				 key, shader.c_str( ) );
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
	int		rings = 0;
	idStr	profile;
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
		} else if ( !turbo && token == "Cylinder" ) {
			if ( !ShipCylinder( lex, profile, rings++, swoop ) ) {
				return false;
			}
		} else if ( ( detached || effect == "ships/ship_explosion2" ) && token == "Emitter" ) {
			if ( !ShipFragments( assets, seen, lex, output ) ) {
				return false;
			}
		} else if ( token == "Cylinder" || token == "Emitter" ) {
			common->Printf( "jkxQ3Convert: pending %s primitive in %s\n", token.c_str( ), path.c_str( ) );
			if ( !lex.SkipBracedSection( ) ) {
				return false;
			}
		} else {
			return false;
		}
	}
	if ( hull ) {
		if ( rings != ( swoop ? 1 : 2 ) ) {
			return false;
		}
		// The accepted client effect owns the rings even if the hull has
		// already disappeared when its broadcast reaches a remote player.
		contacts += "entityDef vehicle_contact/" + effect + " {\n";
		contacts += va( "\"spawnclass\" \"jkxThermalShockwave\"\n\"material\" \"%s\"\n\"rings\" \"%d\"\n",
						swoop ? "jk3/ships/grayring" : "jkx/thermal/shockwave", rings );
		contacts += profile + "}\n";
	} else if ( detached ) {
		if ( rings != 2 || !WriteText( "def/jk3_ship_parts.def",
									   "entityDef ship_part {\n\"spawnclass\" \"jkxShipPart\"\n}\n"
									   "entityDef ship_shockwave {\n\"spawnclass\" \"jkxThermalShockwave\"\n"
									   "\"material\" \"jkx/thermal/shockwave\"\n" +
										   profile + "}\n" ) ) {
			return false;
		}
	}
	seen.SetBool( effect, true );
	return audio && index && !lex.HadError( ) && WriteText( "effects/jk3/" + effect + ".fx", output + "}\n" );
}
