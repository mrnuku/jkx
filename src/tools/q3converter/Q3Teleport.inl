// Copyright (C) 2026 JKX
// Both MP clients use mp/spawn for arrival and departure, including ordinary
// respawns on maps with no teleport brush. Each line traces its own endpoint.
static bool TeleportCue( idList<mapVolumeCue_t> &cues, const char *key, const idStr &name ) {
	mapVolumeCue_t cue = { };
	if ( cues.Num( ) >= 16384 || name.Length( ) >= int( sizeof( cue.shader ) ) ) {
		return false;
	}
	cue.sourceEntity = 0;
	cue.key			 = key;
	idStr::Copynz( cue.shader, name, sizeof( cue.shader ) );
	cues.Append( cue );
	return true;
}

static bool ExportTeleportEffects( assetSet_t &assets, const idStr &root, idList<mapVolumeCue_t> &cues, uint64_t &work,
								   uint64_t &output, idList<idStr> &owned ) {
	// These authored graphs are identical in both releases. Do not silently
	// apply their native envelopes to a mod's replacement EFX program.
	static const char *const graphs[][ 2 ] = {
		{ "effects/mp/spawn.efx", "d1f3a0bbc47fcf82a698a4a80ef374c0684036e82065c1afafafded0cc8cbf8a" },
		{ "effects/env/beam_lights.efx", "6e74de9ad70eac63f15aaa9524af05e7d24ab7c00e64e1f8ac57b189c4a3b4f4" },
		{ "effects/env/beam_bolts.efx", "15a689e476d0d12f468db66f0d8d03e97a8edade3d5ba29841d48b0cf7e70b62" } };
	assetReference_t source;
	for ( const char *const( &graph )[ 2 ] : graphs ) {
		if ( !assets.Find( graph[ 0 ], source ) ) {
			common->Warning( "jkxQ3Convert: missing multiplayer spawn effect '%s'", graph[ 0 ] );
			return true;
		}
		idList<byte> bytes;
		if ( !assets.Read( source, bytes, 64u * 1024u ) ||
			 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
		char hash[ 65 ];
		HashSourceBytes( bytes, hash );
		if ( idStr::Cmp( hash, graph[ 1 ] ) ) {
			common->Warning( "jkxQ3Convert: unsupported multiplayer spawn effect '%s'", graph[ 0 ] );
			return true;
		}
	}
	const char *image = "gfx/misc/whiteline2.jpg";
	if ( !assets.Find( image, source ) ) {
		common->Warning( "jkxQ3Convert: missing multiplayer spawn image '%s'", image );
		return true;
	}
	idStr materials;
	if ( !PanelImage( assets, root, "_line", image, "add", "vertexColor", materials, work, output, owned ) ) {
		return false;
	}
	// CParticle::UpdateSize uses WAVE without LINEAR here. The original
	// frequency is 8 * PI per second and both lines live for 200 ms.
	const idStr width = root + "_width";
	materials += "table " + width + " { clamp { ";
	for ( int i = 0; i <= 128; ++i ) {
		const float t = float( i ) / 128.0f;
		materials += va( "%s%.7f", i ? ", " : "", 1.0f - idMath::Cos( t * 1.6f * idMath::PI ) );
	}
	materials += " } }\n";
	if ( !PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) ) {
		return false;
	}

	static const char *const parts[] = { "core", "shell", "light", "bolt1", "bolt2" };
	static const char *const keys[] = { "fx_teleport_in", "fx_teleport_shell", "fx_teleport_light", "fx_teleport_bolt1",
										"fx_teleport_bolt2" };
	for ( int i = 0; i < 5; ++i ) {
		const idStr name = "effects/" + root + "_" + parts[ i ];
		idStr		fx	 = "effect " + name + "\n{\nsize 32768\n";
		if ( i == 2 ) {
			fx += "light \"beam\" { light { duration 0.04,0.04 material \"lights/defaultPointLight\"\n"
				  "start { size { point 300,300,300 } tint { point 0.1,0.5,0.4 } } } }\n";
		} else {
			const bool bolt = i > 2;
			fx += "spawner \"beam\" { count 1,1 locked\n";
			if ( bolt ) {
				// DoBoltSeg varies transverse chaos by 7 * intensity.
				// BSE's jitter is fixed per declaration, use each range's centre.
				fx += "electricity { duration 0.125,0.225 ";
				fx += i == 3 ? "jitterSize 3,19.25,19.25 " : "jitterSize 3,22.75,22.75 ";
			} else {
				fx += "line { duration 0.2,0.2 ";
			}
			fx += "blend add material \"" + root + "_line\"\nstart { length { line 0,0,0,0,0,0 useEndOrigin } ";
			if ( bolt ) {
				fx += "size { line 4,7 } ";
				fx += i == 3 ? "tint { line 0.2,1,1,0.2,1,0.7 }" : "tint { line 0.2,1,0.9,0.2,1,0.6 }";
			} else {
				fx += i == 0 ? "size { point 8 } tint { point 0.65,1,0.95 }"
							 : "size { point 40 } tint { line 0,1,0.7,0,1,0.5 } fade { line 0.4,0.6 }";
			}
			fx += " }\nmotion { size { envelope ";
			fx += bolt ? idStr( "linear" ) : "\"" + width + "\"";
			fx += va( " } }\nend { size { point %d } }\n}\n}\n", bolt ? 1 : i == 0 ? 6 : 36 );
		}
		fx += "}\n";
		if ( !PublishSceneMedia( name + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ||
			 !TeleportCue( cues, keys[ i ], name ) || ( i == 0 && !TeleportCue( cues, "fx_teleport_out", name ) ) ) {
			return false;
		}
	}
	return true;
}

static bool ExportTeleportMedia( assetSet_t &assets, const char *stem, const idDict &published, idStr &sounds,
								 idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
								 idList<idStr> &owned ) {
	const idStr root = idStr( outputNamespace.assets ) + "/" + stem + "_teleport";
	for ( int i = 0; i < 2; ++i ) {
		const char *sample = i ? "sound/player/teleout.wav" : "sound/player/telein.wav";
		idStr		shader = published.GetString( sample );
		if ( shader.IsEmpty( ) ) {
			assetReference_t source;
			if ( !ResolveIcarusSound( assets, sample, source ) ) {
				common->Warning( "jkxQ3Convert: missing multiplayer spawn sound '%s'", sample );
				continue;
			}
			const idStr name = root + ( i ? "_out" : "_in" );
			if ( !TurretSound( assets, name, sample, false, sounds, work, output, owned ) ) {
				return false;
			}
			shader = "sound/" + name;
		}
		if ( !TeleportCue( cues, i ? "snd_teleport_out" : "snd_teleport_in", shader ) ) {
			return false;
		}
	}
	return ExportTeleportEffects( assets, root, cues, work, output, owned );
}
