// Copyright (C) 2026 JKX
// Both mechanical fighters use their own animation libraries. The saber
// droid has a wrist socket and no humanoid hand or lower lumbar joint.
static bool MechanicalActors( assetSet_t &assets, const idList<assetReference_t> &sources, bool plan, idStr &out ) {
	const char *roles[] = { "assassin_droid", "saber_droid", "saber_droid_training" };
	idDict		seen;
	for ( const char *role : roles ) {
		idDict profile;
		if ( !ReadActorProfile( assets, sources, role, profile ) ) {
			return false;
		}
		const idStr model = profile.GetString( "playerModel" );
		const idStr skin  = profile.GetString( "customSkin", "default" );
		const bool	saber = model == "saber_droid";
		if ( ( !saber && model != "assassin_droid" ) || !idGameDirPolicy::IsPortableSegment( skin ) ||
			 idStr::Icmp( profile.GetString( "class" ), saber ? "class_saber_droid" : "class_assassin_droid" ) ) {
			return false;
		}
		const idStr mesh  = "duelist_droid_" + model + "_" + skin;
		const idStr root  = "models/players/" + model + "/";
		const bool	first = !seen.FindKey( mesh );
		seen.Set( mesh, role );
		if ( plan ) {
			if ( first ) {
				out += "skeletal-skin " + root + "model.glm " + root + "model.gla " + root + "model_" + skin +
					   ".skin " + mesh + "\n";
			}
			continue;
		}
		if ( first ) {
			idDict clips;
			idDict counts;
			idDict starts;
			idDict commands;
			out += "model " + mesh + "_model {\nmesh models/jk3/" + mesh + ".md5mesh\noffset ( 0 0 24 )\n";
			out += saber ? "channel torso ( *thoracic )\nchannel legs ( *Model_root -*thoracic )\n"
						 : "channel torso ( *lower_lumbar )\nchannel legs ( *Model_root -*lower_lumbar )\n";
			if ( !ReadLibrary( mesh, clips, "models/jk3/", &counts, &starts ) ||
				 !MechanicalCues( assets, model, counts, starts, commands ) ) {
				return false;
			}
			const char *const aliases[][ 2 ] = {
				{ "idle", "BOTH_STAND1" }, { "walk", "BOTH_WALK1" }, { "run", "BOTH_RUN1" } };
			for ( const char *const( &alias )[ 2 ] : aliases ) {
				if ( !BindClip( out, alias[ 0 ], clips.GetString( alias[ 1 ] ) ) ) {
					return false;
				}
				out += commands.GetString( alias[ 1 ] );
			}
			if ( !saber ) {
				if ( !BindClip( out, "ranged_attack", clips.GetString( "BOTH_ATTACK1" ) ) ) {
					return false;
				}
				out += "{\nframe 2 ai_attack weapon rhand\n}\n";
			}
			for ( int i = 0; i < clips.GetNumKeyVals( ); ++i ) {
				const idKeyValue *clip = clips.GetKeyVal( i );
				if ( !BindClip( out, clip->GetKey( ), clip->GetValue( ) ) ) {
					return false;
				}
				out += commands.GetString( clip->GetKey( ) );
			}
			out += "}\n";
		}
		if ( saber ) {
			idStr hand;
			if ( !DroidHand( assets, root + "model.glm", root + "model.gla", hand ) ) {
				return false;
			}
			DuelistDefinition( role, mesh, profile, out, &hand );
		} else {
			InfantryDefinition( role, mesh, profile, false, out );
		}
	}
	return true;
}

// Raven NPC_stats.cpp resolves skin independently of the animation set.
// The Imperial R5 entry deliberately omits its unshipped skin.
static bool DroidProfiles( assetSet_t &assets, const idList<assetReference_t> &sources, bool plan, idStr &out,
						   idStr &sounds ) {
	static const struct {
		const char *role;
		const char *actor;
		int			flashes;
	} roles[] = { { "r2d2", "jkxGroundDroid", 0 },
				  { "r2d2_imp", "jkxGroundDroid", 0 },
				  { "r5d2", "jkxGroundDroid", 0 },
				  { "r5d2_imp", "jkxGroundDroid", 0 },
				  // TEAM_NEUTRAL protocol units use NPC_BehaviorSet_Default, not astromech patrols.
				  { "protocol", "jkxNPC", 0 },
				  { "protocol_imp", "jkxNPC", 0 },
				  { "gonk", "jkxGonk", 0 },
				  { "probe", "jkxImperialProbe", 1 },
				  { "sentry", "jkxSentry", 3 },
				  { "interrogator", "jkxInterrogator", 0 } };

	static const struct {
		const char *model;
		const char *key;
		const char *file;
		bool		loop;
	} cues[] = {
		{ "gonk", "chatter1", "gonktalk1.mp3", false },
		{ "gonk", "chatter2", "gonktalk2.mp3", false },
		{ "probe", "probe_hover", "probedroidloop.wav", true },
		{ "probe", "probe_anger", "anger1.wav", false },
		{ "probe", "probe_fire", "fire.mp3", false },
		{ "probe", "probe_talk1", "probetalk1.mp3", false },
		{ "probe", "probe_talk2", "probetalk2.mp3", false },
		{ "probe", "probe_talk3", "probetalk3.mp3", false },

#include "Q3FlightCues.inl"
		{ "r2d2", "chatter1", "r2d2talk01.mp3", false },
		{ "r2d2", "chatter2", "r2d2talk02.mp3", false },
		{ "r2d2", "chatter3", "r2d2talk03.mp3", false },
		{ "r2d2", "pain25", "pain25.wav", false },
		{ "r2d2", "pain50", "pain50.wav", false },
		{ "r2d2", "pain75", "pain75.wav", false },
		{ "r2d2", "pain100", "pain100.wav", false },
		{ "r5d2", "motor", "r2_move_lp2.wav", true },
		{ "r5d2", "chatter1", "r5talk1.mp3", false },
		{ "r5d2", "chatter2", "r5talk2.mp3", false },
		{ "r5d2", "chatter3", "r5talk3.mp3", false },
		{ "r5d2", "chatter4", "r5talk4.mp3", false },
		{ "r5d2", "pain25", "pain25.mp3", false },
		{ "r5d2", "pain50", "pain50.mp3", false },
		{ "r5d2", "pain75", "pain75.mp3", false },
		{ "r5d2", "pain100", "pain100.mp3", false },
	};

	if ( !plan ) {
		// Both games' DeathFX use the Mark II explosion for astromechs,
		// even in Academy, which no longer ships the Mark II player model.
		idStr explosion;
		idStr charge;
		if ( !BindCampaignSound( assets, "sound/chars/mark2/misc/mark2_explo.mp3", explosion ) ||
			 !BindCampaignSound( assets, "sound/interface/pickup_battery.mp3", charge ) ) {
			return false;
		}
		sounds += "duelist_droid_astromech_death\n{\n" + explosion + "\n}\n";
		sounds += "duelist_droid_gonk_charge\n{\n" + charge + "\n}\n";
		sounds += "duelist_droid_gonk_gonk_death\n{\n";
		for ( int i = 1; i <= 3; ++i ) {
			idStr sample;
			if ( !BindCampaignSound( assets, va( "sound/chars/gonk/misc/death%d.mp3", i ), sample ) ) {
				return false;
			}
			sounds += sample + "\n";
		}
		sounds += "}\n";
	}
	if ( !MechanicalActors( assets, sources, plan, out ) || ( !plan && !SmallDroids( assets, out ) ) ) {
		return false;
	}
	idDict seen;
	for ( int i = 0; i < int( sizeof( roles ) / sizeof( roles[ 0 ] ) ); ++i ) {
		const char *role = roles[ i ].role;
		idDict		fields;
		if ( !ReadActorProfile( assets, sources, role, fields ) ) {
			return false;
		}
		const idStr model = fields.GetString( "playerModel" );
		const idStr skin  = fields.GetString( "customSkin", "default" );
		if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ) {
			return false;
		}
		const idStr root	 = "models/players/" + model + "/";
		const idStr rig		 = model == "r5d2" ? "r2d2" : model.c_str( );
		const idStr skeleton = "models/players/" + rig + "/" + rig + ".gla";
		const idStr mesh	 = "duelist_droid_" + model + "_" + skin;
		const bool	first	 = !seen.FindKey( mesh );
		seen.Set( mesh, role );
		if ( first && plan ) {
			const idStr binding = model == "sentry" ? idStr( "-" ) : root + "model_" + skin + ".skin";
			out += "skeletal-skin " + root + "model.glm " + skeleton + " " + binding + " " + mesh + "\n";
		}
		if ( first && !plan && model == "protocol" ) {
			out += "model " + mesh + " {\nmesh models/jk3/" + mesh + ".md5mesh\n";
			if ( !BindProtocolRig( assets, mesh, false, seen, out ) ) {
				return false;
			}
			out += "}\n";
		} else if ( first && !plan ) {
			idDict clips;
			out += "model " + mesh + " {\nmesh models/jk3/" + mesh + ".md5mesh\n";
			if ( rig == "r2d2" ) {
				// Both astromechs play ICARUS body requests on a single channel.
				out += "channel torso ( *origin )\n";
			}
			if ( !ReadLibrary( mesh, clips ) || !BindClip( out, "idle", clips.GetString( "BOTH_STAND1" ) ) ) {
				return false;
			}

			static const struct {
				const char *alias;
				const char *name;
			} aliases[] = { { "walk", "BOTH_WALK1" },		   { "run", "BOTH_RUN1" },
							{ "flight", "BOTH_RUN1" },		   { "pain", "BOTH_PAIN1" },
							{ "powerup", "BOTH_POWERUP1" },	   { "sleep", "BOTH_SLEEP1" },
							{ "shield", "BOTH_FLY_SHIELDED" }, { "attack", "BOTH_ATTACK1" } };

			for ( int j = 0; j < int( sizeof( aliases ) / sizeof( aliases[ 0 ] ) ); ++j ) {
				const char *clip = aliases[ j ].name;
				if ( model == "probe" && !idStr::Cmp( aliases[ j ].alias, "walk" ) ) {
					clip = "BOTH_RUN1";
				}
				if ( clips.FindKey( clip ) && !BindClip( out, aliases[ j ].alias, clips.GetString( clip ) ) ) {
					return false;
				}
			}
			for ( int j = 0; j < clips.GetNumKeyVals( ); ++j ) {
				const idKeyValue *clip = clips.GetKeyVal( j );
				if ( !BindClip( out, clip->GetKey( ), clip->GetValue( ) ) ) {
					return false;
				}
			}
			out += "}\n";
		}
		const bool fly = roles[ i ].flashes || model == "interrogator";
		if ( !plan ) {
			const int width	 = fields.GetInt( "width" );
			const int height = fields.GetInt( "height" );
			if ( width <= 0 || height <= 0 ) {
				return false;
			}
			const int bottom = fly && model != "sentry" ? -24 : 0;
			out += va( "entityDef academy_%s {\n\"spawnclass\" \"%s\"\n\"title\" \"jk3\"\n\"npc_type\" "
					   "\"%s\"\n\"npc_class\" \"%s\"\n\"model\" \"%s\"\n",
					   role, roles[ i ].actor, role, model.c_str( ), mesh.c_str( ) );
			// NPC_ParseParms supplies the same ratings and team data before
			// dispatching ground and airborne droids to their own behaviors.
			NPCProfileFields( fields, out );
			AppendNPCScaleSP( fields.GetVector( "profileAxes" ), out );
			out += va( "\"mins\" \"-%d -%d %d\"\n\"maxs\" \"%d %d %d\"\n\"offsetModel\" \"0 0 %d\"\n\"eye_height\" "
					   "\"%d\"\n\"use_combat_bbox\" \"1\"\n",
					   width, width, bottom, width, width, bottom + height, bottom + 24, bottom + height - 6 );
			out += va( "\"health\" \"%d\"\n\"team\" \"%d\"\n\"turn_rate\" \"%d\"\n", fields.GetInt( "health", "100" ),
					   fly ? 1 : 2, fields.GetInt( "yawSpeed", "90" ) );
			if ( fly ) {
				if ( model == "probe" ) {
					out += "\"fx_probe_death\" \"effects/jk3/explosions/probeexplosion1\"\n";
				} else if ( model == "interrogator" ) {
					out += "\"fx_interrogator_death\" \"effects/jk3/explosions/droidexplosion1\"\n";
				} else if ( model == "sentry" ) {
					out += "\"fx_sentry_death\" \"effects/jk2/med_explode\"\n";
				}
				out += va( "\"flying\" \"1\"\n\"fly_pitch_max\" \"0\"\n\"fly_roll_max\" \"0\"\n\"fly_speed\" "
						   "\"%d\"\n\"fly_offset\" \"0\"\n\"fly_bob_strength\" \"0\"\n\"use_aas\" \"%s\"\n",
						   fields.GetInt( "runSpeed" ), bottom < 0 ? "aas_probe" : "aas48" );
				if ( roles[ i ].flashes &&
					 !DroidMuzzles( assets, root + "model.glm", skeleton, roles[ i ].flashes, out ) ) {
					return false;
				}
				if ( model == "probe" ) {
					out += "\"weapon_attack\" \"bot_laser\"\n";
				}
			} else {
				out += "\"use_aas\" \"aas32\"\n\"can_pickup_weapons\" \"0\"\n";
				if ( model == "protocol" ) {
					out += "\"snd_droid_death\" \"duelist_droid_astromech_death\"\n\"fx_droid_death\" "
						   "\"effects/jk2/med_explode\"\n";
					out += "\"weapon_none\" \"1\"\n";
					out += va( "\"fov\" \"%d\"\n\"voice_profile\" \"protocol\"\n", fields.GetInt( "hfov" ) );
					if ( !fields.FindKey( "health" ) ) {
						out += "\"npc_default_health\" \"1\"\n";
					}
				} else if ( model == "gonk" ) {
					out += "\"snd_charge\" \"duelist_droid_gonk_charge\"\n\"snd_gonk_death\" "
						   "\"duelist_droid_gonk_gonk_death\"\n";
					out += "\"fx_gonk_death\" \"effects/jk2/med_explode\"\n";
					out += "\"actor_player_usable\" \"1\"\n\"actor_native_use\" \"1\"\n";
				} else {
					out += "\"snd_death\" \"duelist_droid_astromech_death\"\n";
					out += "\"fx_death\" \"effects/jk2/med_explode\"\n";
				}
			}
		}
		for ( int j = 0; j < int( sizeof( cues ) / sizeof( cues[ 0 ] ) ); ++j ) {
			if ( plan || model != cues[ j ].model ) {
				continue;
			}
			const idStr stem = "duelist_droid_" + model + "_" + cues[ j ].key;
			out += va( "\"snd_%s\" \"%s\"\n", cues[ j ].key, stem.c_str( ) );
			if ( seen.FindKey( stem ) ) {
				continue;
			}
			seen.Set( stem, role );
			// R5's second motor loop ships in R2's sound bank.
			const idStr bank   = model == "r5d2" && cues[ j ].loop ? "r2d2" : model.c_str( );
			const idStr member = "sound/chars/" + bank + "/misc/" + cues[ j ].file;
			idStr		wave;
			if ( !BindCampaignSound( assets, member, wave ) ) {
				return false;
			}
			sounds += stem + "\n{\n";
			if ( cues[ j ].loop ) {
				sounds += RavenLoopSound( true, false );
			}
			sounds += wave + "\n}\n";
		}
		if ( !plan ) {
			out += "}\n";
		}
	}
	return true;
}
