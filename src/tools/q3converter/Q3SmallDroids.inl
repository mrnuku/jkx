// Copyright (C) 2026 JKX
// Raven's mouse and remote_sp use a single lower.md3 pose. The remote
// playerModel in the same NPC file is the seeker, not the practice droid.
static bool SmallDroidModel( assetSet_t &assets, const char *role, const char *skin, idStr &materials, idStr &path,
							 const idStr &stem, uint64_t *budget, idList<idStr> *owned ) {
	const idStr			  source   = va( "models/players/%s/lower.md3", role );
	const idStr			  shader   = va( "models/players/droids/%s.tga", skin );
	const idStr			  material = "models/" + stem;
	idStr				  image	   = "textures/" + stem + ".jpg";
	assetReference_t	  ref;
	idList<byte>		  bytes;
	idList<surfaceMesh_t> meshes;
	lwoSettings_t		  settings;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 16u * 1024u * 1024u ) ||
		 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits, meshes ) || !meshes.Num( ) ) {
		common->Warning( "jkxQ3Convert: missing or unsupported lower model %s", source.c_str( ) );
		return false;
	}
	idList<const char *> names;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		if ( shader.Icmp( meshes[ i ].shader.name ) ) {
			common->Warning( "jkxQ3Convert: unsupported %s skin %s", role, meshes[ i ].shader.name );
			return false;
		}
		names.Append( material.c_str( ) );
	}
	settings.materialNames	   = names.Ptr( );
	settings.materialNameCount = names.Num( );
	lwoReport_t	  report;
	idFile_Memory model;
	if ( !WriteLwoStaticMeshes( meshes, model, settings, report ) ) {
		return false;
	}
	// The MD3 records .tga, but both games ship the implicit shader as a
	// JPEG. Validate with the native decoder and retain the original pixels.
	idStr jpeg = shader;
	jpeg.SetFileExtension( "jpg" );
	idList<byte>			pixels;
	int						width;
	int						height;
	imageDecodeDiagnostic_t diagnostic;
	if ( !assets.Find( jpeg, ref ) || !assets.Read( ref, bytes, 16u * 1024u * 1024u ) ||
		 !R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, imageDecodeSettings_t( ),
							  diagnostic ) ) {
		common->Warning( "jkxQ3Convert: missing or invalid droid image %s", jpeg.c_str( ) );
		return false;
	}
	path = material + ".lwo";
	if ( budget && owned ) {
		if ( !PublishSceneImage( ref, bytes, image, *budget, *owned ) ) {
			return false;
		}
	} else if ( !BindCampaignImage( ref, bytes, image ) ) {
		return false;
	}
	materials += material + "\n{\n\tdiffusemap " + image + "\n}\n";
	if ( budget && owned ) {
		return PublishSceneMedia( path, model.GetDataPtr( ), model.Length( ), *budget, *owned );
	}
	return WriteAsset( path, model.GetDataPtr( ), model.Length( ) );
}

static bool SmallDroidSound( assetSet_t &assets, const char *member, idStr &sounds ) {
	idStr sample;
	if ( !BindCampaignSound( assets, member, sample ) ) {
		common->Warning( "jkxQ3Convert: cannot import droid sound %s", member );
		return false;
	}
	sounds += sample + "\n";
	return true;
}

// SP_NPC_Droid_Seeker chooses seeker, not the player-deployed inventory
// drone. Academy's legsmodel remote shares the remote_sp lower mesh.
static bool CampaignSeeker( assetSet_t &assets, const idStr &model, idStr &sounds, idStr &out ) {
	idDict profile;
	if ( !ReadSmallDroidProfile( assets, "seeker", profile ) ||
		 idStr::Icmp( profile.GetString( "legsmodel" ), "remote" ) ||
		 idStr::Icmp( profile.GetString( "class" ), "class_seeker" ) ||
		 idStr::Icmp( profile.GetString( "playerTeam" ), "team_player" ) ||
		 idStr::Icmp( profile.GetString( "moveType" ), "flyswim" ) ||
		 idStr::Icmp( profile.GetString( "weapon" ), "wp_bot_laser" ) ) {
		common->Warning( "jkxQ3Convert: unsupported Academy seeker profile" );
		return false;
	}
	const int width	 = profile.GetInt( "width" );
	const int height = profile.GetInt( "height" );
	const int speed	 = profile.GetInt( "runSpeed" );
	const int health = profile.GetInt( "health" );
	if ( width < 1 || width > 1024 || height < 1 || height > 1024 || speed <= 0 ) {
		return false;
	}
	out += "entityDef academy_seeker_npc {\n\"spawnclass\" \"jkxNPC\"\n\"title\" \"jk3\"\n"
		   "\"npc_type\" \"seeker\"\n\"npc_class\" \"seeker\"\n\"team\" \"0\"\n\"model\" \"" +
		   model + "\"\n";
	NPCProfileFields( profile, out );
	out += va( "\"mins\" \"-%d -%d -24\"\n\"maxs\" \"%d %d %d\"\n\"eye_height\" \"%d\"\n\"chest_height\" \"%d\"\n",
			   width, width, width, width, height - 24, height - 28, height / 2 - 24 );
	out += va( "\"health\" \"%d\"\n\"npc_default_health\" \"%d\"\n\"turn_rate\" \"%d\"\n\"fov\" \"%d\"\n",
			   health ? health : 100, int( !health ), profile.GetInt( "yawSpeed" ), profile.GetInt( "hfov" ) * 2 );
	out += va( "\"script_walk_speed\" \"%d\"\n\"script_run_speed\" \"%d\"\n\"fly_speed\" \"%d\"\n",
			   profile.GetInt( "walkSpeed" ), speed, speed );
	out +=
		"\"flying\" \"1\"\n\"fly_pitch_max\" \"0\"\n\"fly_roll_max\" \"0\"\n\"fly_offset\" \"0\"\n"
		"\"fly_bob_strength\" \"0\"\n\"use_combat_bbox\" \"1\"\n\"can_pickup_weapons\" \"0\"\n\"use_aas\" \"aas48\"\n"
		"\"def_seeker_bolt\" \"academy_seeker_projectile\"\n\"fx_muzzle\" \"effects/jk2/bryar_flash.fx\"\n"
		"\"fx_seeker_death\" \"effects/jk2/small_explode\"\n"
		"\"snd_hiss\" \"duelist_droid_seeker_hiss\"\n}\n";
	// AI_Seeker explicitly registers this hiss even though snd names remote.
	sounds += "duelist_droid_seeker_hiss\n{\n";
	if ( !SmallDroidSound( assets, "sound/chars/seeker/misc/hiss.wav", sounds ) ) {
		return false;
	}
	sounds += "}\n";
	return true;
}

bool SmallDroids( assetSet_t &assets, idStr &out ) {
	idStr			  materials;
	idStr			  sounds;
	const char *const roles[] = { "mouse", "remote_sp" };
	for ( const char *role : roles ) {
		const bool	remote = !idStr::Cmp( role, "remote_sp" );
		const char *kind   = remote ? "remote" : "mouse";
		idDict		profile;
		idStr		model;
		if ( !ReadSmallDroidProfile( assets, role, profile ) || idStr::Icmp( profile.GetString( "legsmodel" ), role ) ||
			 idStr::Icmp( profile.GetString( "class" ), va( "class_%s", kind ) ) ||
			 !SmallDroidModel( assets, role, kind, materials, model, idStr( "jk3/duelist_droid_" ) + role, NULL,
							   NULL ) ) {
			common->Warning( "jkxQ3Convert: invalid Academy static droid %s", role );
			return false;
		}
		const int width	 = profile.GetInt( "width" );
		const int height = profile.GetInt( "height" );
		const int bottom = remote ? -24 : 0;
		const int health = profile.GetInt( "health" );
		if ( width < 1 || width > 1024 || height < 1 || height > 1024 ) {
			return false;
		}
		out += va( "entityDef academy_%s {\n\"spawnclass\" \"%s\"\n\"title\" \"jk3\"\n\"npc_type\" \"%s\"\n"
				   "\"npc_class\" \"%s\"\n\"model\" \"%s\"\n",
				   role, remote ? "jkxRemote" : "jkxMouseDroid", role, kind, model.c_str( ) );
		NPCProfileFields( profile, out );
		out += va( "\"mins\" \"-%d -%d %d\"\n\"maxs\" \"%d %d %d\"\n\"offsetModel\" \"0 0 %d\"\n"
				   "\"eye_height\" \"%d\"\n\"chest_height\" \"%d\"\n\"use_combat_bbox\" \"1\"\n",
				   width, width, bottom, width, width, bottom + height, bottom + 24, bottom + height - 4,
				   bottom + height / 2 );
		out += va( "\"team\" \"%d\"\n\"health\" \"%d\"\n\"npc_default_health\" \"%d\"\n", remote ? 1 : 2,
				   health ? health : 100, int( !health ) );
		out += va( "\"walkSpeed\" \"%d\"\n\"runSpeed\" \"%d\"\n\"turn_rate\" \"%d\"\n\"fov\" \"%d\"\n",
				   profile.GetInt( "walkSpeed" ), profile.GetInt( "runSpeed" ), profile.GetInt( "yawSpeed" ),
				   profile.GetInt( "hfov" ) * 2 );
		if ( remote ) {
			out += va( "\"fly_speed\" \"%d\"\n", profile.GetInt( "runSpeed" ) );
			out += "\"use_aas\" \"aas48\"\n\"weapon_attack\" \"bot_laser\"\n\"flying\" \"1\"\n"
				   "\"fly_pitch_max\" \"0\"\n\"fly_roll_max\" \"0\"\n\"fly_offset\" \"0\"\n\"fly_bob_strength\" \"0\"\n"
				   "\"def_remote_bolt\" \"academy_remote_bolt\"\n\"snd_remote_hiss\" \"duelist_droid_remote_hiss\"\n"
				   "\"fx_remote_death\" \"effects/jk2/small_explode\"\n\"fx_probe_muzzle\" "
				   "\"effects/jk2/bryar_flash.fx\"\n}\n";
			sounds += "duelist_droid_remote_hiss\n{\n";
			if ( !SmallDroidSound( assets, "sound/chars/remote/misc/hiss.wav", sounds ) ) {
				return false;
			}
			sounds += "}\n";
			if ( !CampaignSeeker( assets, model, sounds, out ) ) {
				return false;
			}
		} else {
			out += "\"use_aas\" \"aas32\"\n\"can_pickup_weapons\" \"0\"\n\"weapon_none\" \"1\"\n"
				   "\"patrol_weave\" \"25\"\n\"fx_death\" \"effects/jk2/small_explode\"\n";
			const char *const cues[] = { "chatter", "motor",  "death",	 "pain25",
										 "pain50",	"pain75", "pain100", "shocked" };
			for ( const char *cue : cues ) {
				const idStr name = va( "duelist_droid_mouse_%s", cue );
				out += va( "\"snd_%s\" \"%s\"\n", cue, name.c_str( ) );
				sounds += name + "\n{\n";
				if ( !idStr::Cmp( cue, "chatter" ) ) {
					for ( int i = 1; i <= 3; ++i ) {
						const idStr member = va( "sound/chars/mouse/misc/mousego%d.mp3", i );
						if ( !SmallDroidSound( assets, member, sounds ) ) {
							return false;
						}
					}
				} else {
					idStr member = va( "sound/chars/mouse/misc/%s.mp3", cue );
					if ( !idStr::Cmp( cue, "motor" ) ) {
						member = "sound/chars/mouse/misc/mouse_lp.wav";
						sounds += RavenLoopSound( true, false );
					} else if ( !idStr::Cmp( cue, "death" ) ) {
						member = "sound/chars/mouse/misc/death1.mp3";
					} else if ( !idStr::Cmp( cue, "shocked" ) ) {
						member = "sound/effects/energy_crackle.wav";
					}
					if ( !SmallDroidSound( assets, member, sounds ) ) {
						return false;
					}
				}
				sounds += "}\n";
			}
			out += "}\n";
		}
	}
	out += "entityDef academy_remote_bolt {\n\"inherit\" \"bryar_player_projectile\"\n\"velocity\" \"1000 0 0\"\n"
		   "\"speed\" \"1000\"\n\"fuse\" \"10\"\n\"mins\" \"0 0 0\"\n\"maxs\" \"0 0 0\"\n"
		   "\"death_only_player_impulse\" \"1\"\n\"def_damage\" \"probe_damage_hard\"\n}\n";
	return WriteAsset( "materials/jk3/small_droids.mtr", materials.c_str( ), materials.Length( ) ) &&
		   WriteAsset( "sound/jk3_small_droids.sndshd", sounds.c_str( ), sounds.Length( ) );
}

// Outcast keeps the practice droid in npcs.cfg as remote. Its lower
// model is distinct from Academy's multipart remote_sp profile.
static void ExportOutcastRemote( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idDict		  profile;
	idStr		  materials;
	idStr		  model;
	idStr		  fields;
	idList<idStr> owned;
	uint64_t	  work	   = bspSettings_t( ).maximumReferences;
	uint64_t	  budget   = 16u * 1024u * 1024u;
	const bool	  read	   = ReadOutcastNPCProfile( assets, "remote", profile );
	const int	  width	   = profile.GetInt( "width" );
	const int	  height   = profile.GetInt( "height" );
	const idStr	  stem	   = idStr( outputNamespace.assets ) + "/remote";
	const idStr	  material = "materials/" + stem + ".mtr";
	const idStr	  def	   = "def/" + idStr( outputNamespace.assets ) + "_remote.def";
	bool		  ok =
		read && !idStr::Icmp( profile.GetString( "legsmodel" ), "remote" ) &&
		!idStr::Icmp( profile.GetString( "class" ), "remote" ) && width > 0 && width <= 1024 && height > 0 &&
		height <= 2048 && SmallDroidModel( assets, "remote", "remote", materials, model, stem, &budget, &owned ) &&
		PublishSceneMedia( material, materials.c_str( ), materials.Length( ), budget, owned ) &&
		ArenaFlightMedia( assets, outputNamespace.Assets( "sound" ) + "remote", "remote", fields, work, budget, owned );
	assets.Close( );
	if ( ok ) {
		idStr decl = "entityDef remote {\n\"spawnclass\" \"jkxRemote\"\n\"title\" \"jk2\"\n\"npc_type\" "
					 "\"remote\"\n\"npc_class\" \"remote\"\n";
		decl += "\"model\" \"" + model + "\"\n";
		decl += va( "\"mins\" \"-%d -%d -24\"\n\"maxs\" \"%d %d %d\"\n\"eye_height\" \"%d\"\n\"chest_height\" \"%d\"\n",
					width, width, width, width, height - 24, height - 28, height / 2 - 24 );
		decl += "\"team\" \"1\"\n\"use_combat_bbox\" \"1\"\n\"use_aas\" \"aas48\"\n\"weapon_attack\" "
				"\"bot_laser\"\n\"flying\" \"1\"\n";
		decl += va( "\"health\" \"%d\"\n\"npc_default_health\" \"%d\"\n\"fly_speed\" \"%d\"\n\"turn_rate\" \"%d\"\n",
					profile.GetInt( "health", "100" ), !profile.FindKey( "health" ), profile.GetInt( "runSpeed" ),
					profile.GetInt( "yawSpeed" ) );
		decl += "\"fly_pitch_max\" \"0\"\n\"fly_roll_max\" \"0\"\n\"fly_offset\" \"0\"\n\"fly_bob_strength\" \"0\"\n";
		decl += "\"def_remote_bolt\" \"remote_droid_bolt\"\n\"fx_remote_death\" "
				"\"effects/jk2/small_explode\"\n\"fx_probe_muzzle\" \"effects/jk2/bryar_flash.fx\"\n";
		NPCProfileFields( profile, decl, false );
		decl += fields + "}\n";
		if ( PublishGeneratedFile( def, decl.c_str( ), decl.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported Outcast practice remote\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: Outcast practice remote export failed" );
}
