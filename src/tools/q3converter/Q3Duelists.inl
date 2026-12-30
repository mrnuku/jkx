// Copyright (C) 2026 JKX
static void ResolveRebornSkin( assetSet_t &assets, const idStr &model, idStr &skin ) {
	// G_SetG2PlayerModel leaves the GLM materials active when skin registration fails.
	// Academy's legacy Reborn GLM embeds the same forc_* materials as model_default.
	if ( model.Icmp( "reborn" ) == 0 && ( skin.Icmp( "model_forceuser" ) == 0 || skin.Icmp( "model_fencer" ) == 0 ||
										  skin.Icmp( "model_acrobat" ) == 0 ) ) {
		assetReference_t overrideSkin;
		if ( !assets.Find( va( "models/players/reborn/%s.skin", skin.c_str( ) ), overrideSkin ) ) {
			skin = "model_default";
		}
	}
}

// Raven Academy NPC_stats.cpp. Keep repeated saberStyle and weapon entries.
static bool ReadActorProfile( assetSet_t &assets, const idList<assetReference_t> &sources, const char *role,
							  idDict &profile, bool vehicle = false, bool arena = false, bool lower = false ) {
	for ( int i = 0; i < sources.Num( ); ++i ) {
		idList<byte> bytes;
		if ( !Source( assets, sources[ i ].name, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, sources[ i ].name,
					 lexerFlags | LEXFL_ONLYSTRINGS );
		idToken token;
		while ( lex.ReadToken( &token ) ) {
			if ( token.Icmp( role ) || !lex.CheckTokenString( "{" ) ) {
				continue;
			}
			duelistScale_t scale;
			idVec3		   axes = vec3_origin;
			while ( lex.ReadToken( &token ) && token != "}" ) {
				// NPC_stats reads the complete customSkin value. Even with
				// LEXFL_ONLYSTRINGS, ReadName stops at the first '|' in
				// Academy's head|torso|lower combinations.
				if ( !token.Icmp( "customSkin" ) ) {
					idStr skin;
					lex.ReadRestOfLine( skin );
					const int comment = skin.Find( "//" );
					if ( comment >= 0 ) {
						skin.CapLength( comment );
					}
					skin.StripTrailingWhitespace( );
					skin.Strip( '"' );
					if ( skin.IsEmpty( ) || skin.Find( ' ' ) >= 0 || skin.Find( ".." ) >= 0 ) {
						return false;
					}
					skin.ToLower( );
					profile.Set( token, skin );
					continue;
				}
				idToken value;
				if ( !lex.ReadTokenOnLine( &value ) || value == "}" ) {
					return false;
				}
				if ( token.Icmp( "fullName" ) ) {
					value.ToLower( );
				}
				NPCScaleFieldSP( axes, token, value );
				const bool uniform = !token.Icmp( "scale" );
				if ( uniform || !token.Icmp( "scaleX" ) || !token.Icmp( "scaleY" ) ) {
					scale.Apply( uniform || !token.Icmp( "scaleX" ), uniform || !token.Icmp( "scaleY" ),
								 atoi( value ) );
				}

				if ( !vehicle && !NPCStatValid( token, value ) ) {
					lex.SkipRestOfLine( );
					continue;
				}
				if ( !token.Icmp( "saberStyle" ) ) {
					const int style = idMath::ClampInt( 1, 7, atoi( value ) );
					profile.SetInt( "saberStylesKnown", profile.GetInt( "saberStylesKnown" ) | ( 1 << style ) );
				} else if ( !arena && !token.Icmp( "weapon" ) && value == "wp_scepter" ) {
					profile.SetBool( "scepter", true );
				}
				if ( !vehicle && !token.Icmp( "weapon" ) ) {
					NPCWeaponField( profile, value, arena );
				} else {
					profile.Set( token, value );
				}
				lex.SkipRestOfLine( );
			}
			if ( !arena && !vehicle && axes.LengthSqr( ) > 0.0f ) {
				profile.SetVector( "profileAxes", axes );
			}
			if ( scale.LockOffset( ) != 0.0f ) {
				profile.SetFloat( "saberLockDistanceOffset", scale.LockOffset( ) );
			}
			return token == "}" && profile.FindKey( "class" ) &&
				   ( vehicle ? !idStr::Icmp( profile.GetString( "class" ), "class_vehicle" )
							 : profile.FindKey( lower ? "legsmodel" : "playerModel" ) != NULL );
		}
	}
	return false;
}

static void DuelistFields( const idDict &profile, idStr &out ) {
	const char *fields[][ 2 ] = { { "health", "health" },
								  { "hfov", "fov" },
								  { "yawSpeed", "turn_rate" },
								  { "snd", "voice_profile" },
								  { "scepter", "scepter" },
								  { "saber", "saber" },
								  { "saber2", "saber2" },
								  { "saberStyle", "saber_style" },
								  { "saberStylesKnown", "saberStylesKnown" },
								  { "forcePowerMax", "forcePowerMax" },
								  { "forceRegenRate", "forceRegenRate" },
								  { "forceRegenAmount", "forceRegenAmount" },
								  { "FP_LEVITATION", "force_jump_level" },
								  { "FP_SPEED", "force_speed_level" },
								  { "FP_HEAL", "force_heal_level" },
								  { "FP_PUSH", "force_push_level" },
								  { "FP_PULL", "force_pull_level" },
								  { "FP_GRIP", "force_grip_level" },
								  { "FP_LIGHTNING", "force_lightning_level" },
								  { "FP_RAGE", "force_rage_level" },
								  { "FP_DRAIN", "force_drain_level" },
								  { "FP_PROTECT", "force_protect_level" },
								  { "FP_ABSORB", "force_absorb_level" },
								  { "FP_SEE", "force_see_level" },
								  { "FP_TELEPATHY", "force_telepathy_level" },
								  { "FP_SABERTHROW", "force_saber_throw_level" },
								  { "FP_SABER_DEFENSE", "saber_defense" },
								  { "FP_SABER_OFFENSE", "saber_offense" },
								  { "dismemberProbHead", "dismemberProbHead" },
								  { "dismemberProbArms", "dismemberProbArms" },
								  { "dismemberProbHands", "dismemberProbHands" },
								  { "dismemberProbWaist", "dismemberProbWaist" },
								  { "dismemberProbLegs", "dismemberProbLegs" } };
	for ( const char *const( &field )[ 2 ] : fields ) {
		if ( profile.FindKey( field[ 0 ] ) ) {
			const char *value = profile.GetString( field[ 0 ] );
			out += va( "\"%s\" \"%s\"\n", field[ 1 ], value );
		}
	}
}

// Some Jedi banks (including Reborn and Tavion) have the same NPC
// directory as Outcast. Bind the Academy samples without redeclaring
// voice_<name> or borrowing an Outcast line for an absent Academy set.
static bool DeflectVoice( assetSet_t &assets, idDict &profile, idDict &speakers, idStr &shaders ) {
	const idStr speaker = profile.GetString( "sndjedi" );
	if ( speaker.IsEmpty( ) ) {
		return true;
	}
	if ( !idGameDirPolicy::IsPortableSegment( speaker ) ) {
		return false;
	}
	const idStr shader = "jk3/duelist/" + speaker + "/deflect";
	if ( !speakers.FindKey( speaker ) ) {
		idStr samples;
		idStr jobs;
		for ( int i = 1; i <= 3; ++i ) {
			assetReference_t ref;
			const idStr		 path = va( "sound/chars/%s/misc/deflect%d.mp3", speaker.c_str( ), i );
			if ( assets.Find( path, ref ) ) {
				const idStr stem = VoiceSampleStem( path );
				jobs += "sound " + path + " " + stem + "\n";
				samples += "sound/jk3/" + stem + ".wav\n";
			}
		}
		if ( samples.IsEmpty( ) ) {
			return true;
		}
		speakers.Set( speaker, jobs );
		shaders += shader + "\n{\nminDistance 80\nmaxDistance 1200\n" + samples + "}\n";
	}
	profile.Set( "snd_deflect", shader );
	return true;
}

static void DuelistDefinition( const char *role, const idStr &mesh, const idDict &profile, idStr &out,
							   const idStr *droidHand = NULL, const idStr *swordTag = NULL ) {
	out += va( "entityDef academy_%s\n{\n", role );
	StudentColorField( profile, out );
	if ( profile.FindKey( "saberLockDistanceOffset" ) ) {
		out += va( "\"saberLockDistanceOffset\" \"%s\"\n", profile.GetString( "saberLockDistanceOffset" ) );
	}
	out += R"def("inherit" "humanoid_death"
"spawnclass" "jkxJedi"
"title" "jk3"
"use_aas" "aas32"
"mins" "-16 -16 0"
"maxs" "16 16 64"
"melee_range" "76"
"attackRange" "0 76"
"tactical_rush" "1"
"eye_height" "54"
)def";
	if ( !droidHand ) {
		out += "\"terrain_foot_placement\" \"1\"\n";
	}
	out += "\"ik_numLegs\" \"0\"\n\"ragdoll\" \"\"\n";
	if ( !droidHand ) {
		out += "\"death_af\" \"jk3_humanoid\"\n\"bleed\" \"1\"\n";
	}
	out += R"def("snd_swing" "saber_swing"
"snd_saber_block" "saber_block"
"snd_saber_on" "saber_on"
)def";
	if ( droidHand ) {
		out += *droidHand;
	} else {
		out += R"def("saber_hand" "rhang_tag_bone"
"saber_hand_axis" "1 0 0 0 1 0 0 0 1"
)def";
	}
	out += "\"def_saber_damage\" \"damage_academy_saber\"\n";
	if ( !idStr::Icmp( profile.GetString( "class" ), "class_saboteur" ) ||
		 !idStr::Icmpn( role, "shadowtrooper", 13 ) ) {
		out += "\"snd_cloak\" \"duelist_cloak\"\n\"snd_decloak\" \"duelist_decloak\"\n";
	}
	if ( !idStr::Icmp( role, "tavion_scepter" ) ) {
		out += "\"fx_beamWarmup\" \"effects/jk3/scepter/beam_warmup\"\n\"fx_slamWarmup\" "
			   "\"effects/jk3/scepter/slam_warmup\"\n"
			   "\"fx_scepterImpact\" \"effects/jk3/scepter/impact\"\n\"fx_scepterSlam\" \"effects/jk3/scepter/slam\"\n";
	} else if ( !idStr::Icmp( role, "tavion_sith_sword" ) ) {
		out += "\"fx_sword\" \"effects/jk3/scepter/sword\"\n";
		out += "\"fx_swordRecharge\" \"effects/jk3/scepter/recharge\"\n\"fx_swordInvincibility\" "
			   "\"effects/jk3/scepter/invincibility\"\n";
	} else if ( !idStr::Icmp( role, "dkothos" ) || !idStr::Icmp( role, "vkothos" ) ||
				!idStr::Icmp( role, "rosh_dark" ) ) {
		out += "\"fx_kothosRecharge\" \"effects/jk3/force/kothos_recharge\"\n";
	}
	if ( swordTag ) {
		out += *swordTag;
	}
	idStr npcClass = profile.GetString( "class" );
	npcClass.StripLeading( "class_" );
	if ( !idStr::Icmp( role, "dkothos" ) || !idStr::Icmp( role, "vkothos" ) ) {
		out += "\"healRosh\" \"1\"\n\"no_ranged_fire\" \"1\"\n\"healRoshCount\" \"100\"\n";
		out += "\"fx_kothosLine\" \"effects/jk3/kothos_line\"\n\"fx_kothosBeam\" \"effects/jk3/kothos_beam\"\n";
	} else if ( !idStr::Icmp( role, "rosh_dark" ) ) {
		out += "\"darkRosh\" \"1\"\n";
	}
	if ( !idStr::Icmp( role, "kyle_boss" ) ) {
		out += "\"spawnflags\" \"1\"\n";
	}
	out += va( "\"npc_class\" \"%s\"\n\"npc_type\" \"%s\"\n\"model\" \"%s_model\"\n", npcClass.c_str( ), role,
			   mesh.c_str( ) );
	if ( !idStr::Icmp( role, "alora_dual" ) || !idStr::Icmp( role, "tavion_scepter" ) ) {
		out += "\"boss_character\" \"1\"\n";
	} else if ( !idStr::Icmp( role, "alora" ) || !idStr::Icmp( role, "rosh_dark" ) ) {
		out += "\"subboss_character\" \"1\"\n";
	}
	const bool hostile = !idStr::Icmp( profile.GetString( "playerTeam" ), "team_enemy" );
	out += va( "\"team\" \"%d\"\n\"saber_tint\" \"%s\"\n", hostile, hostile ? "1 0.25 0.2" : "0.2 0.4 1" );
	out += va( "\"saber_equipped\" \"%d\"\n", profile.FindKey( "saber" ) != NULL );
	NPCProfileFields( profile, out );
	AppendNPCScaleSP( profile.GetVector( "profileAxes" ), out );
	DuelistFields( profile, out );
	// saberColor2 belongs to blade two of the first hilt. The second
	// hilt has its own saber2Color namespace in NPC_ParseParms.
	const char *colors[] = { "saberColor", "saber2Color", "saberColor2", "saberColor3", "saberColor4" };
	for ( const char *key : colors ) {
		if ( profile.FindKey( key ) ) {
			out += va( "\"%s\" \"%s\"\n", key, profile.GetString( key ) );
		}
	}
	out += va( "\"snd_deflect\" \"%s\"\n", profile.GetString( "snd_deflect" ) );
	out += "}\n";
}

// The staff user and sniper have different retail teams. Preserve the
// retail relationship alongside the native hostile team used by AI perception.
// Ghoul2 bolt triangles can span multiple joints. Preserve all three
// authored points so a tag can turn with its model at runtime.
static bool JetAttachments( assetSet_t &assets, const idStr &model, const idStr &skeleton, bool boba,
							idDict &profile ) {
	idList<byte> glm;
	idList<byte> gla;
	glmView_t	 mesh;
	glaView_t	 rig;
	if ( !Source( assets, va( "models/players/%s/model.glm", model.c_str( ) ), glm ) ||
		 !Source( assets, skeleton, gla ) || !rig.Open( gla.Ptr( ), gla.Num( ) - 1 ) ||
		 !mesh.Open( glm.Ptr( ), glm.Num( ) - 1, rig ) ) {
		return false;
	}
	const char *tags[] = { "jet1", "jet2", "flamethrower" };
	for ( int i = 0; i < ( boba ? 3 : 2 ); ++i ) {
		const char	*tag	= tags[ i ];
		const char	*effect = i == 2 ? "boba/fthrw" : ( boba ? "boba/jetsp" : "rockettrooper/flamenew" );
		const idStr	 file	= va( "effects/%s.efx", effect );
		idList<byte> data;
		if ( !Source( assets, file, data ) ) {
			return false;
		}
		idLexer lex( ( const char * )data.Ptr( ), data.Num( ) - 1, file, lexerFlags );
		if ( !lex.ExpectTokenString( "repeatDelay" ) ) {
			return false;
		}
		const int interval = lex.ParseInt( );
		if ( interval <= 0 ) {
			return false;
		}
		profile.SetInt( va( "bolt_%s_interval", tag ), interval );
		profile.Set( va( "fx_%s", tag ), va( "effects/jk3/%s", effect ) );
		bool found = false;
		for ( int j = 0; j < mesh.SurfaceCount( ); ++j ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( j, surface ) ) {
				return false;
			}
			if ( surface.name[ 0 ] != '*' || idStr::Icmp( surface.name + 1, tag ) ) {
				continue;
			}
			found = true;
			for ( int v = 0; v < 3; ++v ) {
				ravenTagInfluence_t parts[ 4 ];
				const int			count = ReadRavenTagOrigin( mesh, rig, j, parts, v );
				if ( !count ) {
					return false;
				}
				for ( int k = 0; k < count; ++k ) {
					const idStr key = va( "bolt_%s_%d_%d", tag, v, k );
					profile.Set( key, parts[ k ].joint );
					profile.Set( key + "_offset", parts[ k ].offset.ToString( 7 ) );
					profile.SetFloat( key + "_weight", parts[ k ].weight );
				}
			}
			break;
		}
		if ( !found ) {
			common->Warning( "jkxQ3Convert: missing attachment %s on %s", tag, model.c_str( ) );
			return false;
		}
	}
	return true;
}

static void InfantryDefinition( const char *role, const idStr &binding, const idDict &profile, bool humanoid,
								idStr &out ) {
	const bool civilian = !idStr::Icmp( profile.GetString( "class" ), "class_jawa" ) ||
						  !idStr::Icmp( profile.GetString( "class" ), "class_ugnaught" ) ||
						  !idStr::Icmp( profile.GetString( "class" ), "class_prisoner" ) ||
						  !idStr::Icmp( profile.GetString( "class" ), "class_bartender" );
	const int  team		= !idStr::Icmp( profile.GetString( "playerTeam" ), "team_player" ) ? 0 : civilian ? 2 : 1;
	out += va( "entityDef academy_%s\n{\n", role );
	out += va( "\"spawnclass\" \"%s\"\n\"team\" \"%d\"\n", civilian ? "jkxNPC" : "jkxStormtrooper", team );
	out += R"def("inherit" "humanoid_death"
"title" "jk3"
"use_aas" "aas32"
"mins" "-16 -16 0"
"eye_height" "54"
"action_rangedAttack_anim" "ranged_attack"
"action_rangedAttack_overrideLegs" "0"
"ik_numLegs" "0"
"ragdoll" ""
)def";
	if ( humanoid ) {
		out += "\"death_af\" \"jk3_humanoid\"\n\"bleed\" \"1\"\n";
	}
	out += va( "\"npc_type\" \"%s\"\n\"model\" \"%s_model\"\n", role, binding.c_str( ) );
	out += va( "\"npc_class\" \"%s\"\n", profile.GetString( "class" ) + 6 );
	out += va( "\"maxs\" \"16 16 %d\"\n", profile.GetInt( "height", "64" ) );
	if ( !idStr::Icmp( profile.GetString( "class" ), "class_saboteur" ) ||
		 !idStr::Icmpn( role, "shadowtrooper", 13 ) ) {
		out += "\"snd_cloak\" \"duelist_cloak\"\n\"snd_decloak\" \"duelist_decloak\"\n";
	}
	// Saboteur and SaboteurCommando say WP_BLASTER_RIFLE, which is not
	// in Raven's weapon table. Leave npc_weapon absent for NPC_Begin's
	// team fallback rather than adding an alias to the weapon parser.
	const char *attack = profile.GetString( "weapon", "wp_blaster" ) + 3;
	if ( !idStr::Icmp( attack, "rocket_launcher" ) ) {
		attack = "rocket";
	} else if ( !idStr::Icmp( attack, "blaster" ) ) {
		attack = "e11";
	}
	if ( !idStr::Icmp( profile.GetString( "class" ), "class_bobafett" ) ||
		 !idStr::Icmp( profile.GetString( "class" ), "class_rockettrooper" ) ) {
		out += "\"force_jump_level\" \"3\"\n\"nav_can_jump\" \"1\"\n\"snd_takeoff\" \"duelist_takeoff\"\n"
			   "\"snd_jet\" \"duelist_jet\"\n\"snd_land\" \"duelist_land\"\n";
	}
	for ( int i = 0; i < profile.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = profile.GetKeyVal( i );
		if ( !entry->GetKey( ).Icmpn( "bolt_", 5 ) || !entry->GetKey( ).Icmpn( "fx_", 3 ) ) {
			out += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
		}
	}
	if ( !idStr::Icmp( role, "boba_fett" ) ) {
		out += "\"boba_undying\" \"1\"\n";
		out += "\"snd_weapon_change\" \"duelist_change\"\n";
		out += "\"snd_flame\" \"duelist_flame\"\n";
		const char *loadout[] = { "owns_blaster", "owns_rocket_launcher", "owns_disruptor", "owns_melee" };
		for ( const char *key : loadout ) {
			if ( profile.GetBool( key ) ) {
				out += va( "\"%s\" \"1\"\n", key );
			}
		}
	}
	if ( profile.GetBool( "owns_thermal" ) && profile.GetBool( "owns_melee" ) ) {
		attack = "thermal";
		out += "\"owns_thermal\" \"1\"\n\"owns_melee\" \"1\"\n";
	}
	out += va( "\"weapon_attack\" \"%s\"\n", attack );
	if ( !idStr::Icmp( attack, "none" ) ) {
		out += "\"weapon_none\" \"1\"\n\"action_rangedAttack\" \"0\"\n";
	} else {
		out += "\"action_rangedAttack\" \"1\"\n";
	}
	NPCProfileFields( profile, out );
	AppendNPCScaleSP( profile.GetVector( "profileAxes" ), out );
	if ( civilian || !idStr::Icmp( profile.GetString( "class" ), "class_reborn" ) ) {
		// The two ranged cultists retain Force levels without taking the saber AI path.
		DuelistFields( profile, out );
		if ( profile.FindKey( "altFire" ) ) {
			out += va( "\"alt_fire\" \"%d\"\n", profile.GetInt( "altFire" ) );
		}
	} else {
		const char *fields[][ 2 ] = { { "snd", "voice_profile" },
									  { "health", "health" },
									  { "yawspeed", "turn_rate" },
									  { "altFire", "alt_fire" } };
		for ( const char *( &field )[ 2 ] : fields ) {
			if ( profile.FindKey( field[ 0 ] ) ) {
				out += va( "\"%s\" \"%s\"\n", field[ 1 ], profile.GetString( field[ 0 ] ) );
			}
		}
	}
	out += "}\n";
}

#include "Q3Droids.inl"

static bool DuelistSounds( assetSet_t &assets, idStr &sounds ) {
	// Scepter attacks also address individual samples directly. Only the
	// sustained beam uses the looping shader in this bank.
	static const struct {
		const char *member;
		const char *shader;
		bool		loop;
	} cues[] = { { "sound/chars/shadowtrooper/cloak.wav", "duelist_cloak", false },
				 { "sound/chars/shadowtrooper/decloak.wav", "duelist_decloak", false },
				 { "sound/chars/boba/bf_blast-off.mp3", "duelist_takeoff", false },
				 { "sound/chars/boba/bf_jetpack_lp.wav", "duelist_jet", true },
				 { "sound/chars/boba/bf_land.mp3", "duelist_land", false },
				 { "sound/weapons/change.wav", "duelist_change", false },
				 { "sound/weapons/boba/bf_flame.mp3", "duelist_flame", false },
				 { "sound/movers/objects/green_beam_lp2.wav", "duelist_rage", true },
				 { "sound/weapons/scepter/beam_warmup.mp3", NULL, false },
				 { "sound/weapons/scepter/loop.wav", "duelist_beam_loop", true },
				 { "sound/weapons/scepter/slam_warmup.mp3", NULL, false },
				 { "sound/weapons/scepter/slam.mp3", NULL, false },
				 { "sound/weapons/scepter/recharge.mp3", NULL, false } };

	for ( int i = 0; i < int( sizeof( cues ) / sizeof( cues[ 0 ] ) ); ++i ) {
		idStr wave;
		if ( !BindCampaignSound( assets, cues[ i ].member, wave ) ) {
			return false;
		}
		if ( cues[ i ].shader ) {
			sounds += va( "%s\n{\n%s%s\n}\n", cues[ i ].shader, cues[ i ].loop ? "looping\n" : "", wave.c_str( ) );
		}
	}
	return true;
}

// AFFECT may select a different owner at runtime. Collect the requested skins
// independently of the current level and match the rig by its retail directory.
static bool ScriptAppearanceRequests( assetSet_t &assets, idDict &requests, idDict &rigs, idDict *props = NULL ) {
	idList<assetReference_t> scripts;
	if ( !assets.List( "scripts", ".ibi", scripts, bspSettings_t( ), true ) ) {
		return false;
	}
	int budget = 128 * 1024 * 1024;
	for ( int i = 0; i < scripts.Num( ); ++i ) {
		idList<byte> bytes;
		icarusView_t view;
		if ( !assets.Read( scripts[ i ], bytes, icarusView_t::MAX_BYTES ) || bytes.Num( ) > budget ||
			 !view.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), true ) ) {
			common->Warning( "jkxQ3Convert: invalid appearance dependency script %s", scripts[ i ].name );
			return false;
		}
		budget -= bytes.Num( );
		icarusInstruction_t op;
		int					offset = icarusView_t::FIRST_INSTRUCTION;
		while ( view.ReadInstruction( offset, op ) ) {
			offset = op.nextOffset;
			icarusMember_t field, value;
			if ( op.opcode != ravenIcarus::ID_SET || op.memberCount != 2 || !view.ReadMember( op, 0, field ) ||
				 !field.Text( ) || !view.ReadMember( op, 1, value ) || !value.Text( ) ) {
				continue;
			}
			char path[ 512 ];
			if ( props && ( !idStr::Icmp( field.Text( ), "SET_ADDLHANDBOLT_MODEL" ) ||
							!idStr::Icmp( field.Text( ), "SET_ADDRHANDBOLT_MODEL" ) ) ) {
				if ( archiveView_t::Normalize( value.Text( ), path ) && idStr::CheckExtension( path, ".glm" ) ) {
					props->SetBool( path, true );
				}
				continue;
			}
			if ( idStr::Icmp( field.Text( ), "SET_SKIN" ) ) {
				continue;
			}
			if ( !archiveView_t::Normalize( value.Text( ), path ) || idStr::Icmpn( path, "models/players/", 15 ) ||
				 !idStr::CheckExtension( path, ".skin" ) ) {
				common->Warning( "jkxQ3Convert: invalid script skin %s", value.Text( ) );
				return false;
			}
			idStr key = path + 15;
			key.StripFileExtension( );
			const int slash = key.Find( '/' );
			if ( slash <= 0 || !idGameDirPolicy::IsPortableSegment( key.Left( slash ) ) ||
				 !idGameDirPolicy::IsPortableSegment( key.c_str( ) + slash + 1 ) ) {
				return false;
			}
			requests.Set( key, key.Left( slash ) );
			rigs.SetBool( key.Left( slash ), true );
		}
	}
	return true;
}

static bool ActorSkinSlots( const idStr &mesh, idDict &slots ) {
	idStr text;
	if ( !ReadGenerated( "models/jk3/" + mesh + ".md5mesh", text ) ) {
		return false;
	}
	idLexer md5( text.c_str( ), text.Length( ), mesh, lexerFlags );
	while ( md5.SkipUntilString( "mesh" ) ) {
		idToken surface, shader;
		if ( !md5.ExpectTokenString( "{" ) || !md5.ExpectTokenString( "name" ) || !md5.ReadToken( &surface ) ||
			 !md5.ExpectTokenString( "shader" ) || !md5.ReadToken( &shader ) ) {
			return false;
		}
		slots.Set( surface, shader );
	}
	return slots.GetNumKeyVals( ) > 0;
}

static bool PublishScriptSkins( const idDict &requests, const idDict &models ) {
	idStr declarations;
	for ( int i = 0; i < requests.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = requests.GetKeyVal( i );
		const char		 *mesh	= models.GetString( entry->GetKey( ) );
		idDict			  target;
		if ( !*mesh || !ActorSkinSlots( mesh, target ) ) {
			common->Warning( "jkxQ3Convert: missing script skin models/players/%s.skin", entry->GetKey( ).c_str( ) );
			return false;
		}
		const idStr prefix = entry->GetValue( ) + "/";
		declarations += "skin jk3/models/players/" + entry->GetKey( ) + "\n{\n";
		idDict remaps;
		for ( int j = 0; j < models.GetNumKeyVals( ); ++j ) {
			const idKeyValue *model = models.GetKeyVal( j );
			if ( idStr::Icmpn( model->GetKey( ), prefix, prefix.Length( ) ) ) {
				continue;
			}
			idDict source;
			if ( !ActorSkinSlots( model->GetValue( ), source ) ) {
				return false;
			}
			// Ghoul2 addresses surfaces by name. Native skins address the
			// original material, even after an earlier scripted skin change.
			for ( int k = 0; k < source.GetNumKeyVals( ); ++k ) {
				const idKeyValue *slot	 = source.GetKeyVal( k );
				const char		 *shader = target.GetString( slot->GetKey( ) );
				if ( !*shader || idStr::Icmp( remaps.GetString( slot->GetValue( ), shader ), shader ) ) {
					common->Warning( "jkxQ3Convert: incompatible scripted surface %s on %s", slot->GetKey( ).c_str( ),
									 model->GetValue( ).c_str( ) );
					return false;
				}
				remaps.Set( slot->GetValue( ), shader );
			}
		}
		for ( int j = 0; j < remaps.GetNumKeyVals( ); ++j ) {
			const idKeyValue *mapping = remaps.GetKeyVal( j );
			declarations += "\t" + mapping->GetKey( ) + " " + mapping->GetValue( ) + "\n";
		}
		declarations += "}\n\n";
	}
	return declarations.IsEmpty( ) || WriteText( "skins/jk3/script_actors.skin", declarations );
}

static const char *const academyCombatRoles[] = { "reborn",
												  "reborn_new",
												  "reborn_new2",
												  "reborn_dual",
												  "reborn_dual2",
												  "reborn_staff",
												  "reborn_staff2",

												  "rebornboss",
												  "rebornforceuser",
												  "rebornfencer",
												  "rebornacrobat",
												  "shadowtrooper",
												  "shadowtrooper2",
												  "jedi2",
												  "jedimaster",
												  "jeditrainer",
												  "rebornmaster",
												  "rebornmasterdual",
												  "rebornmasterstaff",
												  "cultist_saber",
												  "cultist_saber_med",
												  "cultist_saber_strong",
												  "cultist_saber_all",
												  "cultist_saber_throw",
												  "cultist_saber_med_throw",
												  "cultist_saber_strong_throw",
												  "cultist_saber_all_throw",
												  "cultist_saber2",
												  "cultist_saber_med2",
												  "cultist_saber_strong2",
												  "cultist_saber_all2",
												  "cultist_saber_throw2",
												  "cultist_saber_med_throw2",
												  "cultist_saber_strong_throw2",
												  "cultist_saber_all_throw2",
												  "cultist_destroyer",
												  "cultist_drain",
												  "cultist_grip",
												  "cultist_lightning",
												  "cultist",
												  "cultistcommando",
												  "jawa",
												  "jawa_armed",
												  "ugnaught",
												  "ugnaught2",
												  "jedi",
												  "alora",
												  "alora_dual",
												  "tavion",
												  "tavion_new",
												  "tavion_scepter",
												  "tavion_sith_sword",
												  "kyle",
												  "kyle_boss",
												  "luke",
												  "desann",
												  "rosh_dark",
												  "rosh_penin",
												  "dkothos",
												  "vkothos",
												  "tusken",
												  "tuskensniper",
												  "noghri",
												  "stormtrooper2",
												  "stofficer",
												  "stofficeralt",
												  "stcommander",
												  "stormpilot",
												  "snowtrooper",
												  "swamptrooper",
												  "swamptrooper2",
												  "imperial",
												  "impofficer",
												  "impcommander",
												  "impworker",
												  "rockettrooper",
												  "saboteur",
												  "saboteurpistol",
												  "saboteurcommando",
												  "saboteursniper",
												  "gran",
												  "gran2",
												  "granboxer",
												  "granshooter",
												  "rodian",
												  "rodian2",
												  "weequay",
												  "weequay2",
												  "weequay3",
												  "weequay4",
												  "trandoshan",
												  "human_merc",
												  "human_merc_bow",
												  "human_merc_rep",
												  "human_merc_flc",
												  "human_merc_cnc",
												  "human_merc_key",
												  "lannik_racto",
												  "rax",
												  "prisoner",
												  "elder",
												  "elder2",
												  "merchant",
												  "bartender",
												  "chewie",
												  "hazardtrooper",
												  "hazardtrooperconcussion",
												  "hazardtrooperofficer",
												  "rockettrooper2",
												  "rockettrooper2officer",
												  "boba_fett" };

// Several NPC types share the same GLM and skin. Cinematic bindings need
// the same first appearance in the export order, even during a clean plan.
static idStr AcademyAppearanceMesh( idDict &models, const idStr &key, const char *role ) {
	if ( !models.FindKey( key ) ) {
		models.Set( key, !idStr::Icmp( role, "reborn" ) ? "academy_reborn" : va( "duelist_%s", role ) );
	}
	return models.GetString( key );
}

// A cinematic-only rig has no combat locomotion. A prop with only one
// scripted sequence stays in the bind pose until ICARUS requests it.
static bool CastRigProfiles( assetSet_t &assets, const idList<assetReference_t> &sources, bool plan, idStr &out ) {
	idDict seen;
	for ( const castRig_t &rig : castRigs ) {
		idDict profile;
		if ( !ReadActorProfile( assets, sources, rig.role, profile ) ) {
			return false;
		}
		const idStr model = profile.GetString( "playerModel" );
		const idStr skin  = profile.GetString( "customSkin", "default" );
		if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ||
			 idStr::Icmp( profile.GetString( "weapon" ), "wp_none" ) ) {
			return false;
		}
		const idStr root = "models/players/" + model + "/";
		const idStr mesh = idStr( "cin_rig_" ) + rig.role;
		if ( plan ) {
			out += "skeletal-skin " + root + "model.glm " + root + model + ".gla " + root + "model_" + skin + ".skin " +
				   mesh + "\n";
			continue;
		}
		out += "model " + mesh + "_model {\nmesh models/jk3/" + mesh + ".md5mesh\noffset ( 0 0 24 )\n";
		if ( rig.idle ) {
			out += "channel torso ( *upper_lumbar )\nchannel legs ( *model_root -*upper_lumbar )\n";
		} else {
			// SET_ANIM_BOTH uses the torso alone on unsplit rigs.
			out += "channel torso ( *model_root )\n";
		}
		if ( !BindRigAnimations( assets, model, mesh, rig.idle, false, seen, out, true ) ) {
			return false;
		}
		out += va( "}\nentityDef academy_%s\n{\n\"spawnclass\" \"jkxNPC\"\n\"title\" \"jk3\"\n"
				   "\"model\" \"%s_model\"\n\"npc_type\" \"%s\"\n\"playerModel\" \"%s\"\n\"team\" \"%d\"\n",
				   rig.role, mesh.c_str( ), rig.role, model.c_str( ),
				   !idStr::Icmp( profile.GetString( "playerTeam" ), "team_enemy" ) ? 1 : 0 );
		NPCProfileFields( profile, out );
		out += "\"cinematic\" \"1\"\n\"passive\" \"1\"\n\"ignore_enemies\" \"1\"\n\"behavior\" \"bs_cinematic\"\n"
			   "\"neverDormant\" \"1\"\n\"weapon_none\" \"1\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
			   "\"ik_numLegs\" \"0\"\n}\n";
	}
	return true;
}

static bool Duelists( assetSet_t &assets, const idStr &task ) {
	const bool				 plan = task == "duelists-plan";
	const bool				 base = task == "academy_reborn";
	idList<assetReference_t> sources;
	if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ) {
		return false;
	}
	idDict	  models;
	idStrList voices;
	idDict	  deflections;
	idStr	  deflectSounds;
	idDict	  clips;
	idDict	  bindingsBySpeed;
	idStr	  out;
	idStr	  droidSounds;
	idDict	  skinRequests, scriptedRigs;
	if ( !base && !ScriptAppearanceRequests( assets, skinRequests, scriptedRigs ) ) {
		return false;
	}
	if ( !base && ( !DroidProfiles( assets, sources, plan, out, droidSounds ) ||
					!CastRigProfiles( assets, sources, plan, out ) ) ) {
		return false;
	}
	for ( const char *role : academyCombatRoles ) {
		if ( !plan && base != ( idStr::Icmp( role, "reborn" ) == 0 ) ) {
			continue;
		}
		idDict profile;
		if ( !ReadActorProfile( assets, sources, role, profile ) ) {
			common->Warning( "jkxQ3Convert: missing Academy combat profile %s", role );
			return false;
		}
		const idStr npcClass = profile.GetString( "class" );
		const bool	armored	 = npcClass == "class_hazard_trooper" || npcClass == "class_rockettrooper";
		const bool	infantry =
			npcClass == "class_tusken" || npcClass == "class_noghri" || npcClass == "class_saboteur" ||
			npcClass == "class_gran" || armored || npcClass == "class_stormtrooper" || npcClass == "class_rodian" ||
			npcClass == "class_weequay" || npcClass == "class_trandoshan" || npcClass == "class_rebel" ||
			npcClass == "class_bartender" || npcClass == "class_prisoner" || npcClass == "class_swamptrooper" ||
			npcClass == "class_imperial" || npcClass == "class_impworker" || npcClass == "class_bobafett" ||
			npcClass == "class_jawa" || npcClass == "class_ugnaught" || !idStr::Icmp( role, "cultist" ) ||
			!idStr::Icmp( role, "cultistcommando" );
		if ( !infantry && !DeflectVoice( assets, profile, deflections, deflectSounds ) ) {
			return false;
		}
		if ( infantry && npcClass != "class_saboteur" && idStr::Icmpn( profile.GetString( "weapon" ), "wp_", 3 ) ) {
			return false;
		}
		if ( plan && ( infantry || !idStr::Icmp( role, "kyle" ) || !idStr::Icmp( role, "kyle_boss" ) ||
					   !idStr::Icmp( role, "cultist_saber" ) || !idStr::Icmp( role, "rosh_dark" ) ||
					   !idStr::Icmp( role, "dkothos" ) || !idStr::Icmp( role, "vkothos" ) ) ) {
			const idStr speaker = profile.GetString( "snd" );
			if ( !idGameDirPolicy::IsPortableSegment( speaker ) ) {
				return false;
			}
			// A retail profile may still name a voice directory shipped only
			// with Outcast. Check the winning inventory before scheduling a voice job.
			if ( voices.FindIndex( speaker ) < 0 ) {
				idList<assetReference_t> mp3;
				idList<assetReference_t> wav;
				const idStr				 directory = "sound/chars/" + speaker + "/misc";
				if ( !assets.List( directory, ".mp3", mp3 ) || !assets.List( directory, ".wav", wav ) ) {
					return false;
				}
				if ( mp3.Num( ) || wav.Num( ) ) {
					voices.Append( speaker );
					out += "voice " + speaker + "\n";
				} else {
					common->Printf( "jkxQ3Convert: no Academy voice samples for %s\n", speaker.c_str( ) );
				}
			}
		}
		const idStr model	 = profile.GetString( "playerModel" );
		const idStr skeleton = armored ? va( "models/players/%s/%s.gla", model.c_str( ), model.c_str( ) )
									   : "models/players/_humanoid/_humanoid.gla";
		idStr		skin	 = idStr( "model_" ) + profile.GetString( "customSkin", "default" );
		if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ) {
			return false;
		}
		ResolveRebornSkin( assets, model, skin );
		// NPC_stats.cpp sets defaults before applying the profile overrides.
		const int walk = profile.GetInt( "walkSpeed", "90" );
		const int run  = profile.GetInt( "runSpeed", "300" );
		idDict	  gaits;
		for ( int i = 0; i < 2; ++i ) {
			const char *alias = i ? "run" : "walk";
			const int	speed = i ? run : walk;
			if ( speed <= 0 || speed > 2000 ) {
				return false;
			}
			const idStr stem =
				armored ? va( "duelist_%s_%s_%d", model.c_str( ), alias, speed ) : va( "duelist_%s_%d", alias, speed );
			gaits.Set( alias, va( "models/jk3/%s.md5anim", stem.c_str( ) ) );
			if ( plan && !clips.FindKey( stem ) ) {
				out += va( "skeletal-clip models/players/%s/model.glm %s %s %s %d\n", model.c_str( ), skeleton.c_str( ),
						   stem.c_str( ), i ? "BOTH_RUN1" : "BOTH_WALK1", speed );
				clips.SetBool( stem, true );
			}
		}
		if ( plan && !idStr::Icmp( role, "reborn" ) ) {
			continue;
		}
		const idStr key		= model + "/" + skin;
		const bool	newMesh = !models.FindKey( key );
		const idStr mesh	= AcademyAppearanceMesh( models, key, role );
		if ( newMesh ) {
			if ( plan ) {
				out += va( "skeletal-skin models/players/%s/model.glm %s "
						   "models/players/%s/%s.skin %s %s\n",
						   model.c_str( ), skeleton.c_str( ), model.c_str( ), skin.c_str( ), mesh.c_str( ),
						   scriptedRigs.FindKey( model ) ? "actor-slots" : "actor-fill" );
			}
		}
		const char *eventModel = AnimationEventModel( role, model );
		const idStr bindingKey = va( "%s/%d/%d/%s/%d", mesh.c_str( ), walk, run, eventModel, int( infantry ) );
		idStr		binding	   = bindingsBySpeed.GetString( bindingKey );
		if ( binding.IsEmpty( ) ) {
			binding = base ? mesh : va( "duelist_%s", role );
			bindingsBySpeed.Set( bindingKey, binding );
			if ( !plan ) {
				idStr bindings;
				if ( !Actor( assets, binding, mesh, bindings, NULL, &gaits, infantry, armored, "BOTH_ATTACK1",
							 eventModel ) ) {
					return false;
				}
				if ( base ) {
					out += bindings;
				} else {
					const idStr path = "def/jk3_" + binding + ".def";
					// Animation commands belong to the declaration, but walk IK
					// is keyed by mesh and must only be published once.
					if ( newMesh ? !PublishWalkIKDefinition( "q3campaign/" + path, bindings )
								 : !WriteText( path, bindings ) ) {
						return false;
					}
					if ( newMesh ) {
						common->Printf( "jkxQ3Convert: campaign output %s\n", path.c_str( ) );
					}
				}
			}
		}
		if ( !plan && infantry ) {
			if ( ( npcClass == "class_bobafett" || npcClass == "class_rockettrooper" ) &&
				 !JetAttachments( assets, model, skeleton, npcClass == "class_bobafett", profile ) ) {
				return false;
			}
			InfantryDefinition( role, binding, profile, !armored, out );
		} else if ( !plan ) {
			idStr	   socket;
			const bool sword = !idStr::Icmp( role, "tavion_sith_sword" );
			if ( sword && !AcademySwordTag( assets, socket ) ) {
				return false;
			}
			DuelistDefinition( role, binding, profile, out, NULL, sword ? &socket : NULL );
		}
	}
	if ( !base ) {
		for ( const char *student : campaignStudentRoles ) {
			idDict profile;
			if ( !ReadActorProfile( assets, sources, student, profile ) ||
				 !DeflectVoice( assets, profile, deflections, deflectSounds ) ) {
				return false;
			}
		}
	}
	if ( plan ) {
		// Full voice jobs already transcode their numbered sounds.
		for ( int i = 0; i < deflections.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = deflections.GetKeyVal( i );
			if ( voices.FindIndex( entry->GetKey( ) ) < 0 ) {
				out += entry->GetValue( );
			}
		}
		return WriteText( "jobs/duelists.txt", out );
	}
	if ( !base ) {
		if ( !PublishScriptSkins( skinRequests, models ) || !ExportTargetBeamMedia( assets, true ) ||
			 !ExportBossEffects( assets, true, out ) ) {
			return false;
		}
		// In SP_NPC_Jedi draw zero means Jedi2. ShadowTrooper uses the opposite order.
		out += R"def(entityDef academy_jedi_pair
{
"title" "jk3"
"spawn_variants" "2"
}
entityDef academy_jedi_pair_1
{
"inherit" "academy_jedi2"
}
entityDef academy_jedi_pair_2
{
"inherit" "academy_jedi"
}
entityDef academy_shadow_pair
{
"title" "jk3"
"spawn_variants" "2"
}
entityDef academy_shadow_pair_1
{
"inherit" "academy_shadowtrooper"
}
entityDef academy_shadow_pair_2
{
"inherit" "academy_shadowtrooper2"
}
)def";

		for ( const academyAppearanceGroup_t &choice : academyAppearanceGroups ) {
			if ( !idStr::Cmp( choice.group, "storm_pair" ) ) {
				continue; // The regular stormtrooper's voice is overridden below.
			}
			const int count = choice.members[ 2 ] ? 4 : 2;
			out +=
				va( "entityDef academy_%s\n{\n\"title\" \"jk3\"\n\"spawn_variants\" \"%d\"\n}\n", choice.group, count );
			for ( int i = 0; i < count; ++i ) {
				out += va( "entityDef academy_%s_%d\n{\n\"inherit\" \"academy_%s\"\n}\n", choice.group, i + 1,
						   choice.members[ i ] );
			}
		}
		// SP_NPC_Ugnaught selects the tool-carrying second profile on draw zero.
		out += "entityDef academy_ugnaught_pair\n{\n\"title\" \"jk3\"\n\"spawn_variants\" \"2\"\n}\n"
			   "entityDef academy_ugnaught_pair_1\n{\n\"inherit\" \"academy_ugnaught2\"\n}\n"
			   "entityDef academy_ugnaught_pair_2\n{\n\"inherit\" \"academy_ugnaught\"\n}\n";
		// SP_NPC_Stormtrooper selects StormTrooper2 on draw zero. The
		// spawner keeps the selected classname across retries and saves.
		out +=
			"entityDef academy_storm_pair\n{\n\"title\" \"jk3\"\n\"spawn_variants\" \"2\"\n}\n"
			"entityDef academy_storm_pair_1\n{\n\"inherit\" \"academy_stormtrooper2\"\n}\n"
			"entityDef academy_storm_pair_2\n{\n\"inherit\" \"academy_stormtrooper\"\n\"voice_profile\" \"st1\"\n}\n";
		idList<byte>  gla;
		glaView_t	  rig;
		idFile_Memory figure( "Academy humanoid AF" );
		if ( !Source( assets, "models/players/_humanoid/_humanoid.gla", gla ) ||
			 !rig.Open( gla.Ptr( ), gla.Num( ) - 1 ) || !WriteRavenHumanoidAF( figure, rig, "jk3_humanoid" ) ||
			 !WriteAsset( "af/jk3_humanoid.af", figure.GetDataPtr( ), figure.Length( ) ) ) {
			return false;
		}

		out += "entityDef academy_scepter_held\n{\n\"spawnclass\" \"idAnimatedEntity\"\n\"model\" "
			   "\"cin_scepter_model\"\n\"fx_scepterBeam\" \"effects/jk3/scepter/beam\"\n";
		if ( !AcademyScepterTags( assets, out ) ) {
			return false;
		}
		out += "}\nentityDef damage_boba_flame\n{\n\"damage\" \"1\"\n\"noArmor\" \"1\"\n\"knockback\" "
			   "\"0\"\n\"noDifficultyScale\" \"1\"\n}\n"
			   "entityDef damage_cultist_destroyer\n{\n\"damage\" \"1000\"\n\"radius\" "
			   "\"384\"\n\"noDifficultyScale\" \"1\"\n}\n";
		idStr sounds = deflectSounds + droidSounds;
		return DuelistSounds( assets, sounds ) && WriteText( "sound/jk3_duelists.sndshd", sounds ) &&
			   WriteText( "def/jk3_duelists.def", out );
	}
	out += "entityDef damage_academy_saber\n{\n\"damage\" \"30\"\n\"saber_melee\" \"1\"\n}\n";
	const idStr path = "def/jk3_academy_reborn.def";
	if ( !PublishWalkIKDefinition( "q3campaign/" + path, out ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output %s\n", path.c_str( ) );
	return true;
}
