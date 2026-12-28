// Copyright (C) 2026 JKX
// Raven bg_vehicleLoad.cpp looks up the first matching block, independently of its filename.
static bool VehicleFields( idLexer &lex, idDict &fields ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lex.HadError( );
		}
		idToken part;
		idStr	value;
		while ( lex.ReadTokenOnLine( &part ) ) {
			if ( part == "}" ) {
				lex.UnreadToken( &part );
				break;
			}
			value += part;
		}
		if ( !idGameDirPolicy::IsPortableSegment( key ) || value.IsEmpty( ) || value.Find( '"' ) >= 0 ||
			 value.Find( '\n' ) >= 0 || value.Find( '\r' ) >= 0 ) {
			common->Warning( "jkxQ3Convert: invalid vehicle field %s at %d", key.c_str( ), lex.GetLineNum( ) );
			return false;
		}
		fields.Set( key, value );
	}
	return false;
}

// Keep authored fighter names in the vehicle table. The skeletal importer
// uses portable identifier stems even for x-wing and z-95.
static idStr VehicleMeshName( const idStr &model, const idStr &skin ) {
	idStr mesh = "vehicle_" + model + "_" + skin;
	mesh.ToLower( );
	mesh.Replace( "-", "_" );
	return mesh;
}

static bool VehicleModels( assetSet_t &assets, const idDict &fields, idDict &seen, bool plan, idStr &output ) {
	const idStr model = fields.GetString( "model" );
	if ( !idGameDirPolicy::IsPortableSegment( model ) ) {
		return false;
	}
	const idStr		 root	  = "models/players/" + model + "/";
	idStr			 skeleton = root + model + ".gla";
	assetReference_t ref;
	if ( !assets.Find( skeleton, ref ) ) {
		skeleton = root + "model.gla";
	}
	idStr choices = fields.GetString( "skin", "default" );
	choices += "|";
	int start = 0;
	for ( int i = 0; i < choices.Length( ); ++i ) {
		if ( choices[ i ] != '|' ) {
			continue;
		}
		const idStr skin = choices.Mid( start, i - start );
		start			 = i + 1;
		if ( !idGameDirPolicy::IsPortableSegment( skin ) ) {
			return false;
		}
		const idStr mesh = VehicleMeshName( model, skin );
		if ( seen.FindKey( mesh ) ) {
			continue;
		}
		seen.Set( mesh, skin );
		const idStr binding = root + "model_" + skin + ".skin";
		if ( !assets.Find( binding, ref ) || !assets.Find( root + "model.glm", ref ) ||
			 !assets.Find( skeleton, ref ) ) {
			common->Warning( "jkxQ3Convert: unresolved vehicle skin or skeleton %s %s", binding.c_str( ),
							 skeleton.c_str( ) );
			return false;
		}
		if ( plan ) {
			output += "skeletal-skin " + root + "model.glm " + skeleton + " " + binding + " " + mesh + " actor-fill\n";
			continue;
		}
		output += "model " + mesh + " {\nmesh models/jk3/" + mesh + ".md5mesh\n";
		const idStr type = fields.GetString( "type" );
		const char *pose = !type.Icmp( "VH_SPEEDER" ) || !type.Icmp( "VH_FIGHTER" ) ? "ROOT" : "BOTH_STAND1";
		if ( !BindRigAnimations( assets, model, mesh, pose, false, seen, output ) ) {
			return false;
		}
		output += "}\n\n";
	}
	return true;
}

// SpeederNPC::Update starts the bolted cylinder on each numbered exhaust.
static bool VehicleBurner( assetSet_t &assets, idStr &output ) {
	idList<byte> bytes;
	const char	*path = "effects/ships/burner.efx";
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	if ( !lex.ExpectTokenString( "repeatDelay" ) ) {
		return false;
	}
	const int delay = lex.ParseInt( );
	if ( delay <= 0 || !lex.ExpectTokenString( "Cylinder" ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken field;
	idDict	fields;
	while ( lex.ReadToken( &field ) && field != "shaders" ) {
		if ( !lex.ExpectTokenString( "{" ) ) {
			return false;
		}
		idToken key;
		while ( lex.ReadToken( &key ) && key != "}" ) {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( field + "." + key, value );
		}
	}
	range_t size;
	range_t tip;
	range_t length;
	range_t end;
	range_t rgb;
	range_t tint;
	if ( !lex.ExpectTokenString( "[" ) || !lex.ExpectTokenString( "gfx/effects/fl_blue2orange" ) ||
		 !lex.ExpectTokenString( "]" ) || !lex.ExpectTokenString( "}" ) || lex.HadError( ) ||
		 !size.Read( fields, "size.end" ) || !tip.Read( fields, "size2.start" ) ||
		 !length.Read( fields, "length.start" ) || !end.Read( fields, "length.end" ) ||
		 !rgb.Read( fields, "rgb.start", 6 ) || !tint.Read( fields, "rgb.end", 6 ) ) {
		return false;
	}
	output += "\"mtr_exhaust\" \"jk3/ships/burner\"\n";
	output += va( "\"burnerDelay\" \"%d\"\n\"burnerSize\" \"%g %g %g\"\n\"burnerLength\" \"%g %g %g\"\n", delay,
				  size.v[ 0 ], size.v[ 1 ], tip.v[ 0 ], length.v[ 0 ], end.v[ 0 ], end.v[ 1 ] );
	output += va( "\"burnerRGB\" \"%g %g %g\"\n\"burnerEndRGB\" \"%g %g %g\"\n", rgb.v[ 0 ], rgb.v[ 1 ], rgb.v[ 2 ],
				  tint.v[ 0 ], tint.v[ 1 ], tint.v[ 2 ] );
	return true;
}

static bool VehicleTagPoints( const glmView_t &mesh, const glaView_t &rig, int i, const idStr &prefix, bool axes,
							  idStr &output ) {
	for ( int vertex = axes ? 0 : 2; vertex <= 2; ++vertex ) {
		const idStr			key = vertex == 2 ? prefix : idStr( va( "%sVertex%d", prefix.c_str( ), vertex ) );
		ravenTagInfluence_t parts[ 4 ];
		const int			count = ReadRavenTagOrigin( mesh, rig, i, parts, vertex );
		if ( !count ) {
			return false;
		}
		for ( int j = 0; j < count; ++j ) {
			output += va( "\"%sBone%d\" \"%s\"\n\"%sPoint%d\" \"%s\"\n\"%sWeight%d\" \"%.8f\"\n", key.c_str( ), j,
						  parts[ j ].joint, key.c_str( ), j, parts[ j ].offset.ToString( 7 ), key.c_str( ), j,
						  parts[ j ].weight );
		}
	}
	return true;
}

// The MD5 writer keeps the GLM traversal order, omitting unbound surfaces.
// Use its actual skin predicate: the Z-95 omits both caps, the X-wing keeps
// them, and multiple distinct wings can share a single material.
static bool VehicleDamageTags( assetSet_t &assets, const idStr &root, const char *skin, const glmView_t &mesh,
							   const glaView_t &rig, idStr &output ) {
	idList<byte>			 bytes;
	idList<ravenSkinEntry_t> entries;
	if ( !idGameDirPolicy::IsPortableSegment( skin ) || !Source( assets, root + "model_" + skin + ".skin", bytes ) ||
		 !ReadRavenSkin( bytes.Ptr( ), bytes.Num( ) - 1, entries ) ) {
		return false;
	}
	int index = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( RavenSurfaceShader( surface, entries ) ) {
			if ( !idGameDirPolicy::IsPortableSegment( surface.name ) ) {
				return false;
			}
			output += va( "\"veh_surface%d\" \"%s\"\n", index++, surface.name );
		}
		// CG_CreateSurfaceSmoke uses the first exhaust at the rear. Keep the
		// actual nose and wing tag triangles even on ships with no nose mesh.
		const char *const tags[] = { "*nosedamage",	  "*l_wingdamage", "*r_wingdamage", "*f_geardamage",
									 "*l_geardamage", "*r_geardamage", "*droidunit" };
		for ( const char *tag : tags ) {
			if ( !idStr::Icmp( surface.name, tag ) && !VehicleTagPoints( mesh, rig, i, tag + 1, true, output ) ) {
				return false;
			}
		}
	}
	return index > 0;
}

static bool VehicleTags( assetSet_t &assets, const idStr &model, const idDict &fields, idStr &output ) {
	const idStr		 root = "models/players/" + model + "/";
	assetReference_t ref;
	idStr			 skeleton = root + model + ".gla";
	if ( !assets.Find( skeleton, ref ) ) {
		skeleton = root + "model.gla";
	}
	idList<byte> glm;
	idList<byte> gla;
	glmView_t	 mesh;
	glaView_t	 rig;
	if ( !Source( assets, root + "model.glm", glm ) || !Source( assets, skeleton, gla ) ||
		 !rig.Open( gla.Ptr( ), gla.Num( ) - 1 ) || !mesh.Open( glm.Ptr( ), glm.Num( ) - 1, rig ) ) {
		return false;
	}
	const bool walker  = !idStr::Icmp( fields.GetString( "type" ), "VH_WALKER" );
	const bool fighter = !idStr::Icmp( fields.GetString( "type" ), "VH_FIGHTER" );
	const bool burner  = !idStr::Icmp( fields.GetString( "exhaustFX" ), "ships/burner" );
	// Both walker rigs have dedicated sole bolts. The humanoid
	// *l_leg_foot name refers to a different skeleton.
	if ( walker ) {
		for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return false;
			}
			const char *tags[] = { "*l_foot", "*r_foot" };
			for ( const char *tag : tags ) {
				if ( !idStr::Icmp( surface.name, tag ) && !VehicleTagPoints( mesh, rig, i, tag + 1, false, output ) ) {
					return false;
				}
			}
		}
	}
	if ( fighter && !VehicleDamageTags( assets, root, fields.GetString( "skin", "default" ), mesh, rig, output ) ) {
		return false;
	}
	if ( burner && !VehicleBurner( assets, output ) ) {
		return false;
	}
	for ( int n = 0; n <= ( burner || fighter ? 14 : 10 ); ++n ) {
		const bool exhaust = n > 10;
		if ( n == 0 ? walker : !exhaust && !fields.FindKey( va( "weapMuzzle%d", n ) ) ) {
			continue;
		}
		const idStr tag	   = exhaust ? va( "*exhaust%d", n - 10 )
							 : n	 ? va( walker ? "*flash%d" : "*muzzle%d", n )
									 : "*driver";
		const idStr prefix = exhaust ? va( "exhaust%d", n - 10 ) : n ? va( "muzzle%d", n ) : "driver";
		bool		found  = false;
		for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return false;
			}
			if ( tag.Icmp( surface.name ) ) {
				continue;
			}
			if ( !VehicleTagPoints( mesh, rig, i, prefix, n != 0 || burner, output ) ) {
				return false;
			}
			found = true;
			break;
		}
		if ( exhaust && !found && n > 11 ) {
			break;
		}
		// The shipped fighters hide their occupants and have no *driver
		// surface. Their native seat follows the vehicle origin.
		if ( !n && fighter && fields.GetBool( "hideRider" ) && !found ) {
			continue;
		}
		if ( !found ) {
			common->Warning( "jkxQ3Convert: missing %s on %s", tag.c_str( ), model.c_str( ) );
			return false;
		}
	}
	return true;
}

// Raven's SP WP_FireVehicleWeapon multiplies all three damage fields for
// owner zero. OpenJK later narrowed that to speeders. MP uses the base shot.
static void VehicleShot( const idStr &key, const idDict &fields, int scale, const idStr &cue, idStr &output ) {
	const idStr name   = ( scale == 1 ? "mount_" : "mount_player_" ) + key;
	const int	splash = fields.GetInt( "splashDamage" ) * scale;
	// SP omits DAMAGE_HEAVY_WEAP_CLASS. MP G_Damage instead recognizes
	// MOD_VEHICLE on both direct and splash damage from WP_FireVehicleWeapon.
	output += "entityDef " + name +
			  "_hit {\n\"inherit\" \"emplaced_damage\"\n\"filter_heavy\" \"0\"\n\"mod_vehicle\" \"1\"\n";
	output += va( "\"damage\" \"%d\"\n}\n", fields.GetInt( "damage" ) * scale );
	if ( splash > 0 ) {
		output += "entityDef " + name +
				  "_blast {\n\"inherit\" \"emplaced_damage\"\n\"filter_heavy\" \"0\"\n\"mod_vehicle\" \"1\"\n";
		output += va( "\"damage\" \"%d\"\n\"radius\" \"%g\"\n}\n", splash, fields.GetFloat( "splashRadius" ) * scale );
	}
	output += "entityDef " + name + " {\n\"inherit\" \"emplaced_projectile\"\n\"def_damage\" \"" + name + "_hit\"\n";
	if ( splash > 0 ) {
		output += "\"def_splash_damage\" \"" + name + "_blast\"\n";
	}
	const float halfWidth  = fields.GetFloat( "width" ) * 0.5f;
	const float halfHeight = fields.GetFloat( "height" ) * 0.5f;
	const int	lifetime   = fields.GetInt( "lifetime" );
	const int	health	   = fields.GetInt( "health" );
	const float homing	   = fields.GetFloat( "homing" );
	const float speed	   = fields.GetFloat( "speed" );
	// CreateMissile initially frees after ten seconds. An explicit lifetime
	// replaces both the deadline and the expiry action.
	output += va( "\"speed\" \"%g\"\n\"velocity\" \"%g 0 0\"\n\"fuse\" \"%g\"\n", speed, speed,
				  lifetime ? lifetime * 0.001f : 10.0f );
	output += va( "\"detonate_on_fuse\" \"%d\"\n\"gravity\" \"%d\"\n", lifetime && fields.GetBool( "explodeOnExpire" ),
				  fields.GetBool( "hasGravity" ) );
	if ( halfWidth || halfHeight ) {
		output += "\"mass\" \"10\"\n\"bounce_count\" \"0\"\n";
	} else {
		output += "\"bounce_count\" \"8\"\n";
	}
	if ( health > 0 ) {
		output += va(
			"\"health\" \"%d\"\n\"no_contents\" \"0\"\n\"detonate_on_death\" \"1\"\n\"interceptable_rocket\" \"1\"\n",
			health );
	}
	// A straight launch vector cannot reconstruct homing turns or bomb drop.
	if ( homing || fields.GetBool( "hasGravity" ) ) {
		output += "\"net_syncPhysics\" \"1\"\n";
	}
	if ( !speed ) {
		output += va( "\"spawnclass\" \"jkxVehicleMine\"\n\"veh_lifetime\" \"%d\"\n", lifetime );
	} else if ( homing ) {
		output += va( "\"spawnclass\" \"idGuidedProjectile\"\n\"veh_homing\" \"%g\"\n\"veh_lockOnTime\" \"%d\"\n",
					  homing, fields.GetInt( "lockOnTime" ) );
	} else if ( fields.GetBool( "saberBlockable" ) ) {
		output += "\"spawnclass\" \"jkxBoltProjectile\"\n";
	}
	output += cue;
	output += va( "\"mins\" \"%g %g %g\"\n\"maxs\" \"%g %g %g\"\n}\n", -halfWidth, -halfWidth, -halfHeight, halfWidth,
				  halfWidth, halfHeight );
}

// G_VehicleBoard starts one positional loop and an independent boarding cue.
// The declaration lexer treats a dash as subtraction even in path names.
// Preserve the retail key (including X-wing and TIE variants) as one token.
static idStr VehicleDeclName( const idStr &name ) {
	return name.Find( '-' ) < 0 ? name : idStr( "\"" ) + name + "\"";
}

// A profile may reuse a sample, but loop and one-shot shader identities differ.
static bool VehicleSounds( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &sounds, idStr &actor,
						   const char *prefix = "jk3/mounts/", bool exportSounds = true ) {
	const char *const keys[] = {
		"soundOn",	   "soundLoop",	  "soundTurbo",	 "soundFlyBy", "soundFlyBy2",  "soundShift1",
		"soundShift2", "soundShift3", "soundShift4", "hatchOpen",  "soundTakeOff", "soundEngineStart",
		"soundLand",   "soundOff",	  "soundHyper",	 "loopSound",  "vehicleFire",  "hyperEnd",
		"linkweaps",   "damaged1",	  "damaged2",	 "noammo" };
	for ( const char *key : keys ) {
		// StartDeathDelay picks the same loop in both releases. SP checks
		// armorGoneFX, MP checks flammable. The runtime decides when to play it.
		const bool fire = !idStr::Icmp( key, "vehicleFire" );
		if ( fire && !fields.GetBool( "flammable" ) && !fields.GetString( "armorGoneFX" )[ 0 ] ) {
			continue;
		}
		// The trigger supplies a common arrival cue. soundHyper is the
		// independently authored Imperial or Rebel departure cue.
		const bool hyperEnd = !idStr::Icmp( key, "hyperEnd" );
		const bool link		= !idStr::Icmp( key, "linkweaps" );
		const bool empty	= !idStr::Icmp( key, "noammo" );
		if ( empty && !fields.GetString( "weap1" )[ 0 ] ) {
			continue;
		}
		const bool walkerPain = !idStr::Icmpn( key, "damaged", 7 );
		if ( ( hyperEnd || link ) && idStr::Icmp( fields.GetString( "type" ), "VH_FIGHTER" ) ) {
			continue;
		}
		if ( walkerPain && idStr::Icmp( fields.GetString( "type" ), "VH_WALKER" ) ) {
			continue;
		}
		const char *member = fire		  ? "sound/vehicles/common/fire_lp.wav"
							 : hyperEnd	  ? "sound/vehicles/common/hyperend.wav"
							 : link		  ? "sound/vehicles/common/linkweaps.wav"
							 : empty	  ? "sound/weapons/noammo.wav"
							 : walkerPain ? va( "sound/chars/atst/atst_%s.wav", key )
										  : fields.GetString( key );
		if ( !*member ) {
			continue;
		}
		char path[ 512 ];
		if ( !archiveView_t::Normalize( member, path ) || idStr::Cmpn( path, "sound/", 6 ) ) {
			return false;
		}
		idStr stem = path + 6;
		stem.StripFileExtension( );
		const idStr sample = idStr( "sound/" ) + prefix + stem + ".wav";
		if ( !seen.FindKey( sample ) ) {
			assetReference_t source;
			if ( !assets.Find( "sound/" + stem + ".wav", source ) &&
				 !assets.Find( "sound/" + stem + ".mp3", source ) ) {
				common->Printf( "jkxQ3Convert: missing optional vehicle cue %s %s\n", key, path );
				continue;
			}
			if ( exportSounds ) {
				idFile_Memory audio;
				if ( !BuildCampaignSound( assets, path, audio ) ||
					 !WriteAsset( sample, audio.GetDataPtr( ), audio.Length( ) ) ) {
					common->Warning( "jkxQ3Convert: unresolved vehicle sound %s", path );
					return false;
				}
			}
			seen.Set( sample, path );
		}
		const bool	flight = !idStr::Icmp( key, "loopSound" );
		const bool	loop   = flight || fire || !idStr::Icmp( key, "soundLoop" );
		const idStr shader = idStr( prefix ) + stem + ( loop ? "_loop" : "_once" );
		if ( exportSounds && !seen.FindKey( shader ) ) {
			sounds += VehicleDeclName( shader ) + "\n{\n";
			if ( loop ) {
				sounds += "looping\n";
			}
			sounds += VehicleDeclName( sample ) + "\n}\n";
			seen.Set( shader, sample );
		}
		actor += va( "\"snd_%s\" \"%s\"\n", flight ? "fly" : key, shader.c_str( ) );
	}
	return true;
}

static bool WalkerTags( assetSet_t &assets, const char *title, idStr &output ) {
	idDict fields;
	fields.Set( "type", "VH_WALKER" );
	for ( int i = 1; i <= 4; ++i ) {
		fields.SetBool( va( "weapMuzzle%d", i ), true );
	}
	output += va( "entityDef %s_atst_tags {\n", title );
	if ( !VehicleTags( assets, "atst", fields, output ) ) {
		return false;
	}
	// misc_atst_use owns the empty walker. Its cues must also exist in
	// an Outcast-only installation without the Academy vehicle pack.
	idStr  sounds;
	idDict seen;
	fields.Set( "soundOn", "sound/chars/atst/atst_hatch_close" );
	fields.Set( "hatchOpen", "sound/chars/atst/atst_hatch_open" );
	const idStr prefix = va( "%s/walker/", title );
	if ( !VehicleSounds( assets, fields, seen, sounds, output, prefix ) ||
		 ( !sounds.IsEmpty( ) && !WriteText( va( "sound/%s_walker.sndshd", title ), sounds ) ) ) {
		return false;
	}
	output += "}\n";
	return true;
}

#include "Q3VehicleEffects.inl"
#include "Q3VehicleFire.inl"

static bool VehicleActor( assetSet_t &assets, const idList<assetReference_t> &sources, const idStr &key,
						  const idDict &fields, idDict &seen, idStr &sounds, idStr &output ) {
	idDict npc;
	if ( !ReadActorProfile( assets, sources, key, npc, true ) ) {
		common->Warning( "jkxQ3Convert: missing vehicle NPC %s", key.c_str( ) );
		return false;
	}
	const int	radius	= npc.GetInt( "width", "16" );
	const int	height	= npc.GetInt( "height", "64" );
	const idStr type	= fields.GetString( "type" );
	const bool	fighter = !type.Icmp( "VH_FIGHTER" );
	const char *seat	= fighter					  ? "fighter"
						  : !type.Icmp( "VH_WALKER" ) ? "walker"
						  : !type.Icmp( "VH_ANIMAL" ) ? "animal"
													  : "speeder";
	const idStr model	= fields.GetString( "model" );
	idStr		skins	= fields.GetString( "skin", "default" );
	if ( radius <= 0 || height <= 0 || !idGameDirPolicy::IsPortableSegment( model ) ) {
		return false;
	}
	output += "entityDef " + VehicleDeclName( "jk3_vehicle_" + key ) + " {\n\"inherit\" \"jk3_vehicle_profile_" + key +
			  "\"\n";
	// Hull contact is a one-shot graph with its own randomized sound list,
	// independent of the weapon projectile's impactFX and the engine loop.
	idStr impact = fields.GetString( "impactFX" );
	if ( !impact.IsEmpty( ) ) {
		impact.ToLower( );
		if ( impact != "ships/scrape_sparks" ) {
			common->Warning( "jkxQ3Convert: unsupported vehicle impact %s", impact.c_str( ) );
			return false;
		}
		const idStr name = "effects/jk3/" + impact;
		if ( !seen.FindKey( name ) ) {
			idStr graph = "effect " + name + "\n{\n";
			idStr audit;
			idStr profile;
			int	  index = 0;
			int	  rings = 0;
			if ( !VehicleFireGraph( assets, impact, seen, sounds, graph, audit, true, index, profile, rings ) ||
				 !index || !profile.IsEmpty( ) || !WriteText( name + ".fx", graph + "}\n" ) ) {
				return false;
			}
			seen.SetBool( name, true );
		}
		output += "\"fx_impact\" \"" + name + "\"\n";
	}
	idStr contacts;
	if ( ( fighter && ( !VehicleFlightEffects( assets, fields, seen, output ) ||
						!VehicleBurst( assets, fields, seen, sounds, output, contacts, false, true ) ) ) ||
		 ( type.Icmp( "VH_ANIMAL" ) &&
		   !VehiclePulse( assets, fields, seen, output, NULL, "vehBurn", "ships/dest_burning" ) ) ) {
		return false;
	}
	if ( !type.Icmp( "VH_SPEEDER" ) ) {
		output += "\"use_aas\" \"aas_swoop\"\n";
		if ( !VehiclePulse( assets, fields, seen, output, "armorLowFX", "armorLow", "volumetric/black_smoke" ) ||
			 !VehiclePulse( assets, fields, seen, output, "armorGoneFX", "armorGone", "ships/fire" ) ||
			 !VehiclePulse( assets, fields, seen, output, "turboFX", "vehTurbo", "ships/jet" ) ) {
			return false;
		}
	}
	output += "\"title\" \"jk3\"\n\"spawnclass\" \"jkxMount\"\n\"use_combat_bbox\" \"1\"\n\"sound_bone\" \"origin\"\n";
	output += va( "\"def_position\" \"mount_%s_position\"\n\"mins\" \"-%d -%d 0\"\n\"maxs\" \"%d %d %d\"\n", seat,
				  radius, radius, radius, radius, height );
	const int	damage = fields.GetInt( "explosionDamage" );
	const float range  = fields.GetFloat( "explosionRadius" );
	if ( damage > 0 && range > 0.0f ) {
		output += "\"def_vehicleExplosion\" \"mount_explosion_" + key + "\"\n";
	}
	// Fighter explosions use separate, multi-part graphs. Keep their source
	// identifiers in the profile rather than binding a swoop burst.
	if ( ( !fighter && ( !VehicleBurst( assets, fields, seen, sounds, output, contacts, false ) ||
						 !VehicleBurst( assets, fields, seen, sounds, output, contacts, true ) ) ) ||
		 !VehicleSounds( assets, fields, seen, sounds, output ) || !VehicleTags( assets, model, fields, output ) ) {
		return false;
	}
	skins += "|";
	int start = 0;
	int count = 0;
	for ( int i = 0; i < skins.Length( ); ++i ) {
		if ( skins[ i ] != '|' ) {
			continue;
		}
		const idStr skin = skins.Mid( start, i - start );
		if ( !idGameDirPolicy::IsPortableSegment( skin ) ) {
			return false;
		}
		const idStr mesh = VehicleMeshName( model, skin );
		if ( !start ) {
			output += "\"model\" \"" + mesh + "\"\n";
		}
		if ( skins.Find( '|' ) != skins.Length( ) - 1 ) {
			output += va( "\"vehicleModel_%d\" \"%s\"\n", count, mesh.c_str( ) );
		}
		++count;
		start = i + 1;
	}
	output += "}\n\n";
	output += contacts;
	if ( damage > 0 && range > 0.0f ) {
		output += "entityDef " + VehicleDeclName( "mount_explosion_" + key ) + " {\n";
		output += "\"inherit\" \"emplaced_splash\"\n\"arenaSplash\" \"1\"\n\"fixedBurst\" \"1\"\n";
		output += va( "\"damage\" \"%d\"\n\"radius\" \"%g\"\n}\n\n", damage, range );
	}
	return true;
}

// CG_DrawVehicleDamageHUD uses the profile's image handles for both panels.
static bool VehicleIndicators( assetSet_t &assets, const idDict &fields, idDict &seen, idStr &materials ) {
	const char *const keys[] = { "crosshairShader", "dmgIndicFrame", "dmgIndicBackground", "dmgIndicShield",
								 "icon_front",		"icon_back",	 "icon_left",		   "icon_right" };
	for ( const char *key : keys ) {
		const char *value = fields.GetString( key );
		if ( !*value ) {
			continue;
		}
		char path[ 512 ];
		if ( !archiveView_t::Normalize( value, path ) || idStr::Cmpn( path, "gfx/menus/radar/", 16 ) ) {
			return false;
		}
		const idStr name = idStr( "jk3/" ) + path;
		if ( seen.FindKey( name ) ) {
			continue;
		}
		const idStr dest = "textures/" + name + ".tga";
		if ( !CopyImage( assets, idStr( path ) + ".tga", dest ) ) {
			common->Warning( "jkxQ3Convert: missing vehicle indicator %s", path );
			return false;
		}
		materials += name + "\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + dest + "\nvertexColor\n}\n}\n";
		seen.Set( name, path );
	}
	return true;
}

static bool VehicleRecords( assetSet_t &assets, bool equipment, idDict &weapons, idStr &output, idStr &audit,
							idStr *models, bool plan, idStr *actors = NULL ) {
	idList<assetReference_t> sources;
	if ( !assets.List( equipment ? "ext_data/vehicles/weapons" : "ext_data/vehicles", equipment ? ".vwp" : ".veh",
					   sources ) ) {
		return false;
	}
	// FS_GetFileList visits higher priority archives first and entries in pack order.
	for ( int i = 1; i < sources.Num( ); ++i ) {
		const assetReference_t item = sources[ i ];
		int					   j	= i;
		while ( j > 0 && ( sources[ j - 1 ].archive < item.archive ||
						   ( sources[ j - 1 ].archive == item.archive && sources[ j - 1 ].entry > item.entry ) ) ) {
			sources[ j ] = sources[ j - 1 ];
			--j;
		}
		sources[ j ] = item;
	}
	idList<assetReference_t> npcs;
	if ( !equipment && actors && !assets.List( "ext_data/npcs", ".npc", npcs, bspSettings_t( ), true ) ) {
		return false;
	}
	idDict seen;
	idStr  sounds;
	idDict primary;
	idStr  indicators;
	idDict declarations;
	for ( int i = 0; i < sources.Num( ); ++i ) {
		const idStr	 source = sources[ i ].name;
		idList<byte> bytes;
		if ( !Source( assets, source, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, source, lexerFlags | LEXFL_ONLYSTRINGS );
		idToken block;
		while ( lex.ReadToken( &block ) ) {
			idDict fields;
			if ( !idGameDirPolicy::IsPortableSegment( block ) || !VehicleFields( lex, fields ) ) {
				common->Warning( "jkxQ3Convert: invalid vehicle block %s in %s", block.c_str( ), source.c_str( ) );
				return false;
			}
			block.ToLower( );
			const idStr type	= fields.GetString( "type" );
			const bool	fighter = !type.Icmp( "VH_FIGHTER" );
			if ( !equipment && !fighter && type.Icmp( "VH_SPEEDER" ) && type.Icmp( "VH_WALKER" ) &&
				 block != "tauntaun" && block != "wildtauntaun" ) {
				audit += "deferred " + block + " " + source + "\n";
				continue;
			}
			idStr key = block;
			if ( primary.FindKey( block ) ) {
				source.ExtractFileBase( key );
				key.ToLower( );
				audit += "shadowed " + block + " " + source + " by " + primary.GetString( block ) + "\n";
			} else {
				primary.Set( block, source );
			}
			if ( declarations.FindKey( key ) || !idGameDirPolicy::IsPortableSegment( key ) ) {
				return false;
			}
			declarations.Set( key, source );
			if ( equipment ) {
				weapons.Set( key, source );
			} else {
				// Retail includes the YT-1300 vehicle and NPC records but no
				// player rig. Keep the profile available for data lookups only.
				assetReference_t rig;
				const bool		 available =
					!fighter ||
					assets.Find( idStr( "models/players/" ) + fields.GetString( "model" ) + "/model.glm", rig );
				if ( !available ) {
					audit += "missing-rig " + block + " " + source + "\n";
				}
				if ( available && actors &&
					 ( !VehicleActor( assets, npcs, key, fields, seen, sounds, *actors ) ||
					   !VehicleIndicators( assets, fields, seen, indicators ) ) ) {
					return false;
				}
				if ( available && models && !VehicleModels( assets, fields, seen, plan, *models ) ) {
					return false;
				}
				const char *const slots[] = { "weap1", "weap2", "turret1Weap", "turret2Weap" };
				for ( const char *slot : slots ) {
					if ( fields.FindKey( slot ) && !weapons.FindKey( fields.GetString( slot ) ) ) {
						common->Warning( "jkxQ3Convert: unresolved %s in %s", slot, source.c_str( ) );
						return false;
					}
				}
			}
			const idStr prefix = equipment ? "jk3_vehicle_weapon_" : "jk3_vehicle_profile_";
			output += "entityDef " + VehicleDeclName( prefix + key ) + " {\n\t\"sourceBlock\" \"" + block + "\"\n";
			for ( int j = 0; j < fields.GetNumKeyVals( ); ++j ) {
				const idKeyValue *field = fields.GetKeyVal( j );
				output += "\t\"veh_" + field->GetKey( ) + "\" \"" + field->GetValue( ) + "\"\n";
			}
			output += "}\n\n";
			if ( equipment && fields.GetBool( "projectile" ) ) {
				// Weapon declarations belong to the profile job. Only the actor
				// job publishes the associated sounds, like the vehicle loops.
				idStr cue;
				if ( !VehicleSounds( assets, fields, seen, sounds, cue, "jk3/mounts/", actors != NULL ) ) {
					return false;
				}
				if ( !VehicleFireMedia( assets, fields, seen, sounds, cue, audit, output, actors != NULL ) ) {
					return false;
				}
				VehicleShot( key, fields, 1, cue, output );
				VehicleShot( key, fields, 20, cue, output );
			}
			audit += prefix + key + " " + source + "\n";
		}
		if ( lex.HadError( ) ) {
			return false;
		}
	}
	return declarations.GetNumKeyVals( ) > 0 &&
		   ( indicators.IsEmpty( ) || WriteText( "materials/jk3/vehicle_indicators.mtr", indicators ) ) &&
		   ( sounds.IsEmpty( ) ||
			 WriteText( equipment ? "sound/jk3_mount_shots.sndshd" : "sound/jk3_mounts.sndshd", sounds ) );
}

#include "Q3VehicleShield.inl"

static bool Vehicles( assetSet_t &assets, const idStr &task ) {
	idStr	   output;
	idStr	   audit;
	idStr	   models;
	idDict	   weapons;
	idStr	   actors;
	const bool plan = task == "vehicle-plan";
	if ( !VehicleRecords( assets, true, weapons, output, audit, NULL, false,
						  task == "vehicle-actors" ? &actors : NULL ) ||
		 !VehicleRecords( assets, false, weapons, output, audit, plan || task == "vehicle-models" ? &models : NULL,
						  plan, task == "vehicle-actors" ? &actors : NULL ) ) {
		return false;
	}
	if ( !actors.IsEmpty( ) ) {
		if ( !ExportVehicleShield( assets ) ) {
			return false;
		}
		// G_FlyVehicleDestroySurface uses its own burst, independent of the
		// final DeathUpdate explosion and excluding the source vehicle.
		actors += "entityDef damage_fighter_surface {\n\"inherit\" \"emplaced_splash\"\n"
				  "\"arenaSplash\" \"1\"\n\"fixedBurst\" \"1\"\n\"damage\" \"100\"\n\"radius\" \"500\"\n}\n\n";
		// fl_blue2orange uses additive scroll, a fivefold wrap and constant wave gain.
		if ( actors.Find( "\"burnerDelay\"" ) >= 0 &&
			 ( !CopyImage( assets, "gfx/effects/fl_blue2orange.jpg", "textures/jk3/ships/fl_blue2orange.jpg" ) ||
			   !WriteText( "materials/jk3/vehicle_burner.mtr",
						   "jk3/ships/burner\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
						   "map textures/jk3/ships/fl_blue2orange\nscale 5, 1\nscroll time * 0.03, "
						   "0\nvertexColor\n}\n}\n" ) ) ) {
			return false;
		}
		// Academy's AT-ST uses the same two images as the Outcast turret,
		// but must also work in installations with only Academy assets.
		return CopyImage( assets, "gfx/effects/bryar_blob.tga", "textures/jk3/ships/atst_core.tga" ) &&
			   CopyImage( assets, "gfx/effects/whiteglow.jpg", "textures/jk3/ships/atst_glow.jpg" ) &&
			   WriteText( "materials/jk3/atst_bolt.mtr",
						  "jk3/ships/atst_core\n{\ntranslucent\nnoShadows\ntwoSided\n"
						  "{\nblend blend\nmap textures/jk3/ships/atst_core.tga\nclamp\ncolored\n}\n}\n"
						  "jk3/ships/atst_glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
						  "{\nblend add\nmap textures/jk3/ships/atst_glow.jpg\nclamp\ncolored\n}\n}\n" ) &&
			   WalkerTags( assets, "jk3", actors ) && WriteText( "def/jk3_vehicle_actors.def", actors );
	}
	if ( !models.IsEmpty( ) ) {
		return WriteText( plan ? "jobs/vehicle-models.txt" : "def/jk3_vehicle_models.def", models );
	}
	return WriteText( "jobs/vehicles.txt", audit ) && WriteText( "def/jk3_vehicle_data.def", output );
}

// Academy ui/hud.menu, swoopvehiclehud, tauntaunhud and atsthud.
static bool VehicleHUD( assetSet_t &assets ) {
	const char *const images[] = { "vehicle_frame.tga",		  "vehicle_grid.jpg",
								   "vehicle_grid2.jpg",		  "vehicle_turbo_tick.tga",
								   "vehicle_health_tick.tga", "vehicle_armor_tick.tga",
								   "vehicle_ammo_tick.tga",	  "circle_base.tga",
								   "circle_base_frame.tga",	  "atst_dam.tga" };
	idStr			  materials;
	for ( const char *image : images ) {
		idStr name = image;
		name.StripFileExtension( );
		const idStr		 source = idStr( !name.Icmpn( "vehicle_", 8 ) ? "gfx/hud/" : "gfx/menus/radar/" ) + image;
		idStr			 path	= idStr( "textures/jk3/classic/" ) + image;
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 4194304 ) ||
			 !BindCampaignImage( ref, bytes, path ) ) {
			common->Warning( "jkxQ3Convert: cannot bind vehicle HUD image %s", source.c_str( ) );
			return false;
		}
		materials += "jk3/classic/" + name + "\n{\nnoShadows\n{\nblend " +
					 ( name.Icmpn( "vehicle_grid", 12 ) ? "blend" : "add" ) + "\nclamp\nmap " + path +
					 "\nvertexColor\n}\n}\n";
	}
	return WriteText( "materials/jk3/vehicle_hud.mtr", materials );
}
