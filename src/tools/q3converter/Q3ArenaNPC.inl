// Copyright (C) 2026 JKX
// Sound declarations are not scanned recursively. Keep the shader names
// scene-specific, but publish the bank beside the other declarations so
// the server can transmit an explicit declaration index.
static idStr ActorSoundBank( const idStr &root ) {
	idStr name = root;
	name.StripPath( );
	return idStr( "sound/" ) + outputNamespace.assets + "_" + name + ".sndshd";
}

// Imperial and neutral droids share cues. Publish one bank per model
// per scene so removing a map cannot invalidate another arena.
static bool ExportArenaDroidSounds( assetSet_t &assets, const char *scene, const idDict *seen, bool multiplayer,
									uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	for ( const arenaDroid_t &droid : arenaDroids ) {
		if ( seen && !seen->FindKey( droid.model ) && !( droid.imperial && seen->FindKey( droid.imperial ) ) ) {
			continue;
		}
		const idStr root   = outputNamespace.Assets( "sound" ) + scene + "_" + droid.model;
		const idStr folder = idStr( "sound/chars/" ) + droid.model + "/misc/";
		idStr		shaders;
		// DeathFX uses Mark II's explosion cue for astromechs and protocol
		// droids. Only Gonk selects a death variant from its own bank.
		const bool mouse = !idStr::Icmp( droid.model, "mouse" );
		const bool gonk = !idStr::Icmp( droid.model, "gonk" );
		shaders += root + "_explode\n{\n";
		for ( int i = 1; i <= ( gonk ? 3 : 1 ); ++i ) {
			const idStr		 member = mouse	 ? "sound/chars/mouse/misc/death1.mp3"
									  : gonk ? va( "sound/chars/gonk/misc/death%d.mp3", i )
											 : "sound/chars/mark2/misc/mark2_explo.mp3";
			idStr			 path;
			assetReference_t sample;
			if ( !assets.Find( member, sample ) ||
				 !BindRetailSound( assets, sample, path, owned, 16u * 1024u * 1024u, &output, &work ) ) {
				return false;
			}
			shaders += path + "\n";
		}
		shaders += "}\n";
		const bool	r5 = !idStr::Icmp( droid.model, "r5d2" );
		if ( mouse || r5 || !idStr::Icmp( droid.model, "r2d2" ) ) {
			const char		*member = mouse ? "sound/chars/mouse/misc/mouse_lp.wav"
									  : r5	? "sound/chars/r2d2/misc/r2_move_lp2.wav"
											: "sound/chars/r2d2/misc/r2_move_lp.wav";
			idStr			 path;
			assetReference_t sample;
			if ( !assets.Find( member, sample ) ||
				 !BindRetailSound( assets, sample, path, owned, 16u * 1024u * 1024u, &output, &work ) ) {
				common->Warning( "jkxQ3Convert: arena droid motor failed: %s", member );
				return false;
			}
			// Outcast SP also uses this bank for its ground droids.
			shaders += root + "_motor\n{\n" + RavenLoopSound( outputNamespace.academy, multiplayer ) + path + "\n}\n";
		}
		// Academy ships no Gonk pain clips. R2's four bands are actual WAVs.
		const int bands = droid.painExtension ? 4 : 0;
		for ( int i = 1; i <= bands + droid.count; ++i ) {
			const idStr		 cue	= i <= bands ? va( "pain%d", i * 25 ) : va( "%s%d", droid.chatter, i - bands );
			idStr			 path;
			const idStr		 member = folder + cue + ( i <= bands ? droid.painExtension : ".mp3" );
			assetReference_t sample;
			if ( !assets.Find( member, sample ) ||
				 !BindRetailSound( assets, sample, path, owned, 16u * 1024u * 1024u, &output, &work ) ) {
				common->Warning( "jkxQ3Convert: arena droid cue failed: %s", member.c_str( ) );
				return false;
			}
			shaders += root + "_" + cue + "\n{\n" + path + "\n}\n";
		}
		if ( !shaders.IsEmpty( ) &&
			 !PublishSceneMedia( ActorSoundBank( root ), shaders.c_str( ), shaders.Length( ), output, owned ) ) {
			return false;
		}
	}
	return true;
}

// Bind deliberate AI sounds to the same samples as the animation events.
static void BeastCues( const idStr &model, const idStr &root, idDict &samples, idStr &shaders, idStr &fields ) {
	const bool		  sand		 = model == "sand_creature";
	const bool		  rancor	 = model == "rancor" || model == "mutant_rancor";
	const char *const common[]	 = { "death1",	"death2", "death3", "pain25", "pain50", "pain75",
									 "pain100", "anger1", "anger2", "anger3", "chase1" };
	const char *const direct[]	 = { "swipehit.mp3", "chomp.mp3",	"snort_1.wav",		"snort_2.wav",
									 "snort_3.wav",	 "snort_4.wav", "breath_start.mp3", "breath_loop.wav" };
	const char *const sandCues[] = { "voice1.mp3", "voice2.mp3", "voice3.mp3", "slither.wav" };
	const int		  misc		 = sand ? 7 : 11;
	const int		  extra		 = sand ? 4 : rancor ? 8 : model == "wampa" ? 1 : 0;
	for ( int i = 0; i < misc + extra; ++i ) {
		const idStr file   = i < misc ? idStr( "misc/" ) + common[ i ] + ".mp3"
									  : idStr( sand ? sandCues[ i - misc ] : direct[ i - misc ] );
		const idStr member = idStr( "sound/chars/" ) +
							 ( rancor || ( i >= misc && model == "wampa" ) ? "rancor" : model.c_str( ) ) + "/" + file;
		if ( !samples.FindKey( member ) ) {
			samples.Set( member, va( "%s_%d.wav", root.c_str( ), samples.GetNumKeyVals( ) ) );
		}
		idStr key = file;
		key.StripPath( );
		key.StripFileExtension( );
		key.Replace( "snort_", "snort" );
		const idStr shader = root + "_" + key;
		shaders += shader + "\n{\n";
		if ( key == "slither" || key == "breath_loop" ) {
			shaders += "looping\n";
		}
		shaders += idStr( samples.GetString( member ) ) + "\n}\n";
		fields += va( "\"snd_%s\" \"%s\"\n", key.c_str( ), shader.c_str( ) );
		if ( key == "swipehit" ) {
			fields += va( "\"snd_swipe\" \"%s\"\n", shader.c_str( ) );
		}
		if ( key == "death1" ) {
			fields += va( "\"snd_death\" \"%s\"\n", shader.c_str( ) );
		}
	}
}

struct arenaMedia_t {
	idStr key;
	idStr model;
	idStr fields;
};

// G_SetG2PlayerModel accepts a single model suffix or a three-part
// head|torso|lower skin. Keep each part under the NPC's own model folder.
static bool ArenaSkinPath( const idStr &model, const idStr &skin, idStr &path ) {
	const idStr folder = "models/players/" + model + "/";
	if ( skin.Find( '|' ) < 0 ) {
		if ( !idGameDirPolicy::IsPortableSegment( skin ) ) {
			return false;
		}
		path = model == "sentry" ? idStr( "-" ) : folder + "model_" + skin + ".skin";
		return true;
	}
	path.Clear( );
	int offset = 0;
	for ( int i = 0; i < 3; ++i ) {
		const int split = skin.Find( '|', offset );
		if ( ( split >= 0 ) != ( i < 2 ) ) {
			return false;
		}
		const idStr part = skin.Mid( offset, ( split >= 0 ? split : skin.Length( ) ) - offset );
		if ( !idGameDirPolicy::IsPortableSegment( part ) ) {
			return false;
		}
		if ( i ) {
			path += "|";
		}
		path += folder + part + ".skin";
		offset = split + 1;
	}
	return true;
}

// R5-D2 shares R2-D2's animation bank. Infantry uses the Academy MP player
// skeleton and channels with the skin and scale from the selected NPC profile.
static bool ExportArenaMedia( const char *base, const char *scene, const char *role, assetSet_t &assets, idStr &decl,
							  uint64_t &work, uint64_t &output, idList<idStr> &owned, bool campaign,
							  const idDict &profile, arenaMedia_t &media ) {
	const idStr model	 = profile.GetString( "playerModel" );
	const idStr skin	 = profile.GetString( "customSkin", "default" );
	const idStr name	 = idStr( outputNamespace.assets ) + "_" + scene + "_npc_" + role;
	const idStr stem	 = idStr( scene ) + "_npc_" + role;
	const idStr path	 = outputNamespace.Assets( "models" ) + stem;
	const bool	boba	  = model == "boba_fett";
	const bool	saber	  = !campaign && profile.FindKey( "saber" );
	const bool	sand	 = model == "sand_creature";
	const bool	mutant	 = model == "mutant_rancor";
	const bool	beast	 = sand || mutant || model == "rancor" || model == "wampa";
	const bool	astromech = model == "r5d2" || model == "r2d2";
	const bool	flightRig = model == "interrogator" || model == "sentry";
	const bool	humanoid  = !flightRig && !beast && !astromech && model != "probe" && model != "gonk" &&
							model != "protocol" && model != "howler" && model != "atst";
	const idStr rig		 = humanoid ? "_humanoid" : mutant ? "rancor" : model == "r5d2" ? "r2d2" : model.c_str( );
	const idStr mesh	 = "models/players/" + model + "/model.glm";
	const idStr gla		 = "models/players/" + rig + "/" + rig + ".gla";
	idStr		material;
	const float scale	 = profile.GetFloat( "scale", "100" ) / 100.0f;
	idStr		kind	 = profile.GetString( "class" );
	kind.StripLeading( "class_" );
	if ( !idGameDirPolicy::IsPortableSegment( model ) || !ArenaSkinPath( model, skin, material ) ||
		 !idGameDirPolicy::IsPortableSegment( kind ) || !( scale > 0 && scale <= 10 ) ) {
		return false;
	}
	skeletalAttachment_t tags[ 4 ] = { };
	const char *const	 names[]   = { "*r_hand", "*l_hand", "*head_eyes", "*head_mouth" };
	// Wampa attacks use both hands. Its *head_eyes triangle blends two
	// bones and belongs to the optional sight export, not a rigid combat bolt.
	const int tagCount = boba || saber || model == "cultist" || model == "wampa" ? 2 : !beast ? 0 : sand ? 1 : 4;
	for ( int i = 0; i < tagCount; ++i ) {
		tags[ i ].tagName = sand ? "*mouth" : names[ i ];
	}
	const int before = owned.Num( );
	ExportSkeletal( base, mesh, gla, stem, NULL, NULL, material, 0.0f, humanoid, &owned, tagCount ? tags : NULL, NULL,
					NULL, tagCount, false, NULL, humanoid, false, false, false, false, false, scale );
	if ( owned.Num( ) <= before ) {
		return false;
	}
	// The hashed skeleton/clip banks are shared. Only scene-local files
	// are reclaimed with this map.
	owned.Append( path + ".q3anims" );
	owned.Append( va( "def/%s_sight_%s.def", outputNamespace.assets, stem.c_str( ) ) );
	for ( int i = before; i < owned.Num( ); ++i ) {
		const int length = fileSystem->ReadFile( owned[ i ], NULL );
		if ( length <= 0 || uint64_t( length ) > output ) {
			return false;
		}
		output -= uint64_t( length );
	}
	idDict clips;
	idDict counts;
	idDict first;
	idDict commands;
	if ( !ReadGameplayClipLibrary( path + ".q3anims", clips, &counts, &first ) ) {
		return false;
	}
	idStr	   &fields	  = media.fields;
	if ( scale != 1.0f ) {
		fields += va( "\"baked_model_scale\" \"%.9g\"\n", double( scale ) );
	}
	const bool	jedi	  = saber || model == "cultist";
	if ( beast || model == "howler" || model == "protocol" || humanoid ) {
		const idStr root = outputNamespace.Assets( "sound" ) + stem;
		idStr		shaders;
		idDict		samples;
		if ( humanoid ) {
			// NPC_stats.c keeps the directory segment before a slash. MP
			// registers extensionless tokens, so the dot-based retry of
			// variant one in CG_RegisterCustomSounds never fires here.
			idStr deaths;
			for ( const arenaVoiceSet_t &bank : arenaVoiceSets ) {
				idStr voice = profile.GetString( bank.field );
				if ( voice.IsEmpty( ) ) {
					continue;
				}
				const int slash = voice.Find( '/' );
				if ( slash >= 0 ) {
					voice.CapLength( slash );
				}
				if ( !idGameDirPolicy::IsPortableSegment( voice ) ) {
					return false;
				}
				const idStr folder = idStr( "sound/chars/" ) + voice + "/misc/";
				const int	before = samples.GetNumKeyVals( );
				for ( const char *key : bank.keys ) {
					if ( !key ) {
						break;
					}
					const char		*token	= key + 4;
					idStr			 member = folder + token + ".wav";
					assetReference_t sample;
					if ( !assets.Find( member, sample ) ) {
						member = folder + token + ".mp3";
						if ( !assets.Find( member, sample ) ) {
							continue;
						}
					}
					const idStr shader = root + "_" + token;
					const idStr path   = shader + ".wav";
					samples.Set( member, path );
					shaders += shader + "\n{\n" + path + "\n}\n";
					fields += va( "\"%s\" \"%s\"\n", key, shader.c_str( ) );
					if ( !idStr::Cmpn( token, "death", 5 ) ) {
						deaths += path + "\n";
					}
				}
				if ( samples.GetNumKeyVals( ) == before ) {
					common->Warning( "jkxQ3Convert: arena voice absent: %s has no %s cues in %s", role, bank.field,
									 voice.c_str( ) );
				}
			}
			if ( !deaths.IsEmpty( ) ) {
				shaders += root + "_death\n{\n" + deaths + "}\n";
				fields += va( "\"snd_death\" \"%s_death\"\n", root.c_str( ) );
			}
		} else if ( !ReadArenaSounds( assets, model, root, counts, first, commands, samples, shaders ) ) {
			return false;
		}
		if ( beast ) {
			BeastCues( model, root, samples, shaders, fields );
		}
		if ( rig == "rancor" ) {
			// The mutant includes the same cinematic footsteps. Keep one
			// declaration for both profiles in this scene's export.
			const idStr quake = outputNamespace.Assets( "effects" ) + scene + "_quake_smaller";
			const idStr file  = quake + ".fx";
			if ( owned.FindIndex( file ) < 0 ) {
				idStr graph = "effect " + quake + "\n{\n";
				if ( !ReadExplosionShake( assets, "effects/env/quake_smaller.efx", graph ) ) {
					return false;
				}
				graph += "}\n";
				if ( !PublishSceneMedia( file, graph.c_str( ), graph.Length( ), output, owned ) ) {
					return false;
				}
			}
			fields += "\"fx_quake_smaller\" \"" + quake + "\"\n";
		}
		for ( int i = 0; i < samples.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = samples.GetKeyVal( i );
			assetReference_t  sample;
			if ( !assets.Find( entry->GetKey( ), sample ) ||
				 !ExportResolvedSound( assets, sample, entry->GetValue( ), 16u * 1024u * 1024u, &output, &work,
									   false ) ) {
				return false;
			}
			owned.Append( entry->GetValue( ) );
		}
		if ( !shaders.IsEmpty( ) &&
			 !PublishSceneMedia( ActorSoundBank( root ), shaders.c_str( ), shaders.Length( ), output, owned ) ) {
			return false;
		}
	}
	const int modelStart = decl.Length( );
	decl += "model " + name + "_model {\nmesh " + path + ".md5mesh\n";
	if ( model == "sentry" ) {
		if ( !DroidMuzzles( assets, mesh, gla, 3, fields ) ) {
			return false;
		}
		const char *const phases[][ 2 ] = { { "sleep", "BOTH_SLEEP1" },
											{ "attack", "BOTH_ATTACK1" },
											{ "shield", "BOTH_FLY_SHIELDED" },
											{ "powerup", "BOTH_POWERUP1" } };
		for ( const char *const( &phase )[ 2 ] : phases ) {
			const char *clip = clips.GetString( phase[ 1 ] );
			if ( !*clip ) {
				return false;
			}
			decl += va( "anim %s \"%s\"\n", phase[ 0 ], clip );
		}
	}
	if ( model == "probe" ) {
		if ( !DroidMuzzles( assets, mesh, gla, 1, fields ) || !*clips.GetString( "BOTH_RUN1" ) ) {
			return false;
		}
		decl += va( "anim BOTH_RUN1 \"%s\"\n", clips.GetString( "BOTH_RUN1" ) );
	}
	if ( astromech ) {
		const char *const turns[] = { "BOTH_TURN_LEFT1", "BOTH_TURN_RIGHT1", "BOTH_RUN1", "BOTH_STAND2" };
		for ( const char *turn : turns ) {
			const char *animation = clips.GetString( turn );
			if ( !*animation ) {
				return false;
			}
			decl += va( "anim %s \"%s\"\n", turn, animation );
		}
	}
	if ( humanoid || model == "howler" || model == "atst" || campaign ) {
		// NPCSpawner converts the Q3 actor origin to a feet-based Q4 hull.
		decl += "offset ( 0 0 24 )\n";
	}
	if ( beast ) {
		for ( int i = 0; i < clips.GetNumKeyVals( ); ++i ) {
			const idKeyValue *clip = clips.GetKeyVal( i );
			if ( clip->GetKey( ).Icmpn( "BOTH_", 5 ) ) {
				continue;
			}
			decl += va( "anim %s \"%s\"\n", clip->GetKey( ).c_str( ), clip->GetValue( ).c_str( ) );
			decl += commands.GetString( clip->GetKey( ) );
		}
	}
	if ( kind == "howler" ) {
		// Academy MP uses one forward bite. The other attacks belong to
		// the campaign controller and never run in NPC_BSHowler_Default.
		const char *attack = clips.GetString( "BOTH_ATTACK1" );
		if ( !*attack || !*clips.GetString( "BOTH_PAIN1" ) ) {
			return false;
		}
		decl += va( "anim BOTH_ATTACK1 \"%s\"\n", attack );
		decl += commands.GetString( "BOTH_ATTACK1" );
	}
	if ( boba ) {
		const char *const poses[] = { "BOTH_FORCEJUMP1", "BOTH_FORCELIGHTNING_HOLD" };
		for ( const char *pose : poses ) {
			const char *animation = clips.GetString( pose );
			if ( !*animation ) {
				return false;
			}
			decl += va( "anim %s \"%s\"\n", pose, animation );
		}
		const idStr		 root = outputNamespace.Assets( "sound" ) + stem + "_change";
		const idStr		 file = root + ".wav";
		assetReference_t sample;
		if ( !assets.Find( "sound/weapons/change.wav", sample ) ||
			 !ExportResolvedSound( assets, sample, file, 16u * 1024u * 1024u, &output, &work, false ) ) {
			return false;
		}
		owned.Append( file );
		const idStr shader = root + "\n{\n" + file + "\n}\n";
		if ( !PublishSceneMedia( ActorSoundBank( root ), shader.c_str( ), shader.Length( ), output, owned ) ) {
			return false;
		}
		fields += "\"fx_fthrw\" \"effects/jk3/boba/fthrw\"\n";
		fields += va( "\"snd_change\" \"%s\"\n", root.c_str( ) );
	}
	if ( jedi ) {
		// Jedi_TryJump chooses the pose by rank. Preserve the equipped
		// hilt names so the server can query blade zero in the saber decl.
		const char *const jumpPoses[] = { "BOTH_FORCEJUMP1",	"BOTH_FLIP_F",		   "BOTH_FORCEPUSH",
										  "BOTH_FORCEPULL",		"BOTH_FORCEGRIP_HOLD", "BOTH_FORCELIGHTNING_HOLD",
										  "BOTH_CEILING_CLING", "BOTH_CEILING_DROP",   "BOTH_SABERPULL",
										  "BOTH_MELEE1",		"BOTH_MELEE2" };
		for ( const char *pose : jumpPoses ) {
			const char *clip = clips.GetString( pose );
			if ( !*clip ) {
				return false;
			}
			decl += va( "anim %s \"%s\"\n", pose, clip );
		}
	}
	if ( humanoid ) {
		decl += playerChannels;
		// Academy MP drives the same head channel on NPCs and players.
		// Unlike the campaign, a silent syllable does not select FACE_TALK0.
		const char *const faces[] = { "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4",
									  "FACE_ALERT", "FACE_FROWN", "FACE_DEAD" };
		for ( const char *face : faces ) {
			const char *file = clips.GetString( face );
			if ( !*file || fileSystem->ReadFile( file, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s on %s", face, role );
				return false;
			}
			decl += va( "anim %s \"%s\"\n", face, file );
		}
		// bg_misc.c WeaponAttackAnim distinguishes pistols and long guns.
		// G_SpecialRollGetup also needs all four recoveries on unarmed humanoids.
		const char *const poses[] = {
			"BOTH_ATTACK2",		   "BOTH_ATTACK3",		 "BOTH_KNOCKDOWN1",	   "BOTH_GETUP1",
			"BOTH_FORCE_GETUP_B1", "BOTH_GETUP_BROLL_F", "BOTH_GETUP_BROLL_B", "BOTH_GETUP_BROLL_L",
			"BOTH_GETUP_BROLL_R",  "BOTH_SWIM_IDLE1",	 "BOTH_FALLDEATH1",	   "BOTH_DEATHBACKWARD2",
			"BOTH_GRABBED",		   "BOTH_HANG_IDLE",	 "BOTH_HANG_ATTACK",   "BOTH_HANG_PAIN" };
		for ( const char *pose : poses ) {
			const char *clip = clips.GetString( pose );
			if ( !*clip ) {
				common->Warning( "jkxQ3Convert: missing %s on %s", pose, role );
				return false;
			}
			decl += va( "anim %s \"%s\"\n", pose, clip );
		}
		// PainJK3MP samples the full Academy range by authored name.
		for ( int pose = 3; pose <= 18; ++pose ) {
			const idStr reaction  = va( "BOTH_PAIN%d", pose );
			const char *animation = clips.GetString( reaction );
			if ( !*animation ) {
				return false;
			}
			decl += va( "anim %s \"%s\"\n", reaction.c_str( ), animation );
		}
	}
	const char *const aliases[][ 2 ] = {
		{ "idle", "BOTH_STAND1" }, { "walk", "BOTH_WALK1" }, { "run", "BOTH_RUN1" }, { "death", "BOTH_DEATH1" } };
	for ( const char *const( &alias )[ 2 ] : aliases ) {
		const char *animation =
			clips.GetString( model == "probe" && !idStr::Cmp( alias[ 0 ], "walk" ) ? "BOTH_RUN1" : alias[ 1 ] );
		if ( !*animation ) {
			if ( ( flightRig && idStr::Cmp( alias[ 0 ], "idle" ) ) || ( sand && !idStr::Cmp( alias[ 0 ], "run" ) ) ||
				 ( ( astromech || model == "gonk" || model == "probe" ) && !idStr::Cmp( alias[ 0 ], "death" ) ) ) {
				continue;
			}
			return false;
		}
		// Non-looping clips encode -1 in the filename. Keep the minus inside the path token.
		decl += va( "anim %s \"%s\"\n", alias[ 0 ], animation );
		decl += commands.GetString( alias[ 1 ] );
	}
	const char *const reactions[] = { "BOTH_PAIN1", "BOTH_PAIN2", "BOTH_GESTURE1", "BOTH_GESTURE2", "BOTH_STAND1TO2" };
	for ( const char *reaction : reactions ) {
		if ( beast ) {
			break;
		}
		const char *animation = clips.GetString( reaction );
		if ( *animation ) {
			decl += va( "anim %s \"%s\"\n", reaction, animation );
			decl += commands.GetString( reaction );
		}
	}
	// Append after the established arena poses so existing modelDef
	// animation numbers remain stable for the native AI snapshot.
	if ( !campaign && humanoid && ( jedi || boba ) ) {
		const char *const dodges[] = { "BOTH_DODGE_FL", "BOTH_DODGE_FR", "BOTH_DODGE_L",
									   "BOTH_DODGE_R",	"BOTH_DODGE_BL", "BOTH_DODGE_BR" };
		for ( const char *pose : dodges ) {
			const char *clip = clips.GetString( pose );
			if ( !*clip ) {
				common->Warning( "jkxQ3Convert: missing %s on %s", pose, role );
				return false;
			}
			decl += va( "anim %s \"%s\"\n", pose, clip );
		}
	}
	if ( !campaign && humanoid ) {
		// Keep the existing AI snapshot indices stable. G_GrabSomeMofos uses
		// the same two victim poses on ordinary NPCs as on players.
		const char *const grabs[] = { "BOTH_PLAYER_PA_1", "BOTH_PLAYER_PA_2", "BOTH_KYLE_MISS", "BOTH_DEADFLOP1" };
		for ( const char *grab : grabs ) {
			const char *file = clips.GetString( grab );
			if ( !*file || fileSystem->ReadFile( file, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s on %s", grab, role );
				return false;
			}
			decl += va( "anim %s \"%s\"\n", grab, file );
		}
	}
	// Add previously unbound event clips only after the established
	// network poses. Existing aliases receive their own frame commands.
	if ( model == "protocol" ) {
		for ( int i = 0; i < commands.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = commands.GetKeyVal( i );
			const char		 *clip	= entry->GetKey( );
			decl += va( "anim %s \"%s\"\n", clip, clips.GetString( clip ) );
			decl += entry->GetValue( );
		}
	}
	if ( !campaign && humanoid ) {
		// NPC_BSJump holds the legs through crouch, then both channels
		// in flight and on landing. Append after all existing snapshot poses.
		// A scripted weapon change can arm any humanoid. Keep the two
		// thermal phases independent of the initial weapon in the profile.
		const char *const poses[] = { "BOTH_CROUCH1",
									  "BOTH_INAIR1",
									  "BOTH_LAND1",
									  "BOTH_THERMAL_READY",
									  "BOTH_THERMAL_THROW",
									  "BOTH_WALL_RUN_LEFT_STOP",
									  "BOTH_WALL_RUN_RIGHT_STOP",
									  "BOTH_WALL_RUN_LEFT_FLIP",
									  "BOTH_WALL_RUN_RIGHT_FLIP",
									  "BOTH_ATTACK4" };
		idStrList		  arenaPoses;
		for ( const char *pose : poses ) {
			const char *clip = clips.GetString( pose );
			if ( !*clip || fileSystem->ReadFile( clip, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s on %s", pose, role );
				return false;
			}
			arenaPoses.Append( pose );
		}
		if ( !BindArenaHumanoidEvents( assets, stem, decl, modelStart, model, arenaPoses ) ) {
			return false;
		}
	}
	if ( tagCount ) {

		if ( beast ) {
			fields += va( "\"beast_scale\" \"%g\"\n", scale );
		}
		for ( int i = 0; i < tagCount; ++i ) {
			const skeletalAttachment_t &tag = tags[ i ];
			const char				   *key = tag.tagName + 1;
			if ( tag.joint.IsEmpty( ) || tag.joint.Find( '"' ) >= 0 ) {
				return false;
			}
			fields += va( "\"%s_joint\" \"%s\"\n\"%s_offset\" \"%s\"\n\"%s_angles\" \"%s\"\n", key, tag.joint.c_str( ),
						  key, tag.offset.ToString( 8 ), key, tag.angles.ToString( 8 ) );
		}
	}
	decl += "}\n";
	media.model = name + "_model";
	return true;
}

static bool ArenaFlightMedia( assetSet_t &assets, const idStr &root, const idStr &model, idStr &fields, uint64_t &work,
							  uint64_t &output, idList<idStr> &owned ) {
	static const struct {
		const char *model;
		const char *key;
		const char *file;
		bool		loop;
	} cues[] = {

#include "Q3FlightCues.inl"
		{ "seeker", "hiss", "hiss.wav", false },
		{ "remote", "remote_hiss", "hiss.wav", false },
		{ "probe", "probe_hover", "probedroidloop.wav", true },
		{ "probe", "probe_fire", "fire.mp3", false },
		{ "probe", "anger", "anger1.wav", false },
		{ "probe", "talk1", "probetalk1.mp3", false },
		{ "probe", "talk2", "probetalk2.mp3", false },
		{ "probe", "talk3", "probetalk3.mp3", false } };
	idStr shaders;
	for ( int i = 0; i < int( sizeof( cues ) / sizeof( cues[ 0 ] ) ); ++i ) {
		if ( model != cues[ i ].model ) {
			continue;
		}
		const idStr		 member = "sound/chars/" + model + "/misc/" + cues[ i ].file;
		const idStr		 shader = root + "_" + cues[ i ].key;
		idStr			 path;
		assetReference_t sample;
		if ( !assets.Find( member, sample ) ||
			 !BindRetailSound( assets, sample, path, owned, 16u * 1024u * 1024u, &output, &work ) ) {
			common->Warning( "jkxQ3Convert: flying droid cue failed: %s", member.c_str( ) );
			return false;
		}
		shaders += shader + "\n{\n";
		if ( cues[ i ].loop ) {
			shaders += RavenLoopSound( true, true );
		}
		shaders += path + "\n}\n";
		fields += va( "\"snd_%s\" \"%s\"\n", cues[ i ].key, shader.c_str( ) );
	}
	return PublishSceneMedia( ActorSoundBank( root ), shaders.c_str( ), shaders.Length( ), output, owned );
}

static bool SmallDroidModel( assetSet_t &assets, const char *role, const char *skin, idStr &materials, idStr &path,
							 const idStr &stem, uint64_t *budget, idList<idStr> *owned );

// Academy includes both NPC profiles, but the skeletons and animation
// sets ship with Outcast. A general cast can omit missing optional roles.
// A scene explicitly referencing one must fail before emitting its spawner.
static bool OutcastCreatureMedia( const char *role, bool required ) {
	const bool mine = !idStr::Icmp( role, "minemonster" );
	if ( !mine && idStr::Icmp( role, "glider" ) ) {
		return true;
	}
	const char *const paths[] = {
		"def/minemonster.def", mine ? "models/jk2/minemonster.md5mesh" : "models/jk2/glider.md5mesh",
		mine ? "models/jk2/minemonster_both_attack4.md5anim" : "models/jk2/glider_fly.md5anim",
		mine ? "sound/minemonster.sndshd" : NULL };
	for ( const char *path : paths ) {
		if ( path && fileSystem->ReadFile( path, NULL ) <= 0 ) {
			const char *message = "jkxQ3Convert: %s Academy %s requires jk2-mine-media (%s missing)\n";
			if ( required ) {
				common->Warning( message, "requested", role, path );
			} else {
				common->Printf( message, "optional", role, path );
			}
			return false;
		}
	}
	return true;
}

static bool ArenaJediSound( assetSet_t &assets, const idStr &actor, const char *cue, const char *source, bool loop,
							idStr &fields, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr		 root = outputNamespace.Assets( "sound" ) + actor + "_" + cue;
	const idStr		 file = root + ".wav";
	assetReference_t sample;
	if ( !assets.Find( source, sample ) ||
		 !ExportResolvedSound( assets, sample, file, 16u * 1024u * 1024u, &output, &work, false ) ) {
		return false;
	}
	owned.Append( file );
	const idStr shader = root + ( loop ? "\n{\nlooping\n" : "\n{\n" ) + file + "\n}\n";
	fields += va( "\"snd_%s\" \"%s\"\n", cue, root.c_str( ) );
	return PublishSceneMedia( ActorSoundBank( root ), shader.c_str( ), shader.Length( ), output, owned );
}

static bool ExportArenaNPC( const char *base, const char *scene, const char *role, assetSet_t &assets, idStr &decl,
							uint64_t &work, uint64_t &output, idList<idStr> &owned, bool campaign = false,
							idList<arenaMedia_t> *cache = NULL ) {
	if ( !OutcastCreatureMedia( role, true ) ) {
		return false;
	}
	idDict	   profile;
	const bool mouse = !campaign && !idStr::Icmp( role, "mouse" );
	const bool remote = !campaign && !idStr::Icmp( role, "remote_sp" );
	const bool seeker = !campaign && ( !idStr::Icmp( role, "remote" ) || !idStr::Icmp( role, "seeker" ) );
	if ( seeker ) {
		const bool lower = !idStr::Icmp( role, "seeker" );
		if ( !( lower ? ReadSmallDroidProfile( assets, role, profile )
					  : ReadArenaNPCProfile( assets, role, profile, false ) ) ||
			 idStr::Icmp( profile.GetString( lower ? "legsmodel" : "playerModel" ), "remote" ) ||
			 idStr::Icmp( profile.GetString( "class" ), "class_seeker" ) ) {
			return false;
		}
		profile.Delete( "weapon" );
		profile.Delete( "npc_weapons_list" );
	} else if ( mouse || remote ) {
		if ( !ReadSmallDroidProfile( assets, role, profile ) || idStr::Icmp( profile.GetString( "legsmodel" ), role ) ||
			 idStr::Icmp( profile.GetString( "class" ), remote ? "class_remote" : "class_mouse" ) ) {
			return false;
		}
		// WP_BOT_LASER is not an arena inventory slot. These NPCs fire directly.
		profile.Delete( "weapon" );
		profile.Delete( "npc_weapons_list" );
	} else if ( !ReadArenaNPCProfile( assets, role, profile, campaign ) ) {
		return false;
	}
	const idStr model = seeker ? "remote" : profile.GetString( mouse || remote ? "legsmodel" : "playerModel" );
	const idStr skin  = profile.GetString( "customSkin", "default" );
	const idStr name  = idStr( outputNamespace.assets ) + "_" + scene + "_npc_" + role;
	const bool	boba  = model == "boba_fett";
	const bool	saber = !campaign && profile.FindKey( "saber" );
	const float scale = profile.GetFloat( "scale", "100" ) / 100.0f;
	idStr		kind  = profile.GetString( "class" );
	kind.StripLeading( "class_" );
	if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( kind ) ||
		 !( scale > 0 && scale <= 10 ) ) {
		return false;
	}
	const bool mine	  = !idStr::Icmp( role, "minemonster" );
	const bool glider = !idStr::Icmp( role, "glider" );
	if ( ( mine || glider ) && ( model.Icmp( role ) || kind.Icmp( role ) || scale != 1.0f ) ) {
		return false;
	}
	// One mesh, clip set and voice bank can serve many combat profiles.
	// Keep every hilt, style, rank and equipment decision on the actor.
	// The scepter profile uses CLASS_REBORN on Tavion's ordinary rig.
	const char *mediaClass = model == "tavion_new" && kind == "reborn" ? "tavion" : kind.c_str( );
	const idStr key =
		va( "%s/%s/%s/%s/%s/%s/%s/%s/%d", model.c_str( ), skin.c_str( ), mediaClass,
			profile.GetString( "scale", "100" ), profile.GetString( "sndjedi" ), profile.GetString( "sndcombat" ),
			profile.GetString( "snd" ), profile.GetString( "sndextra" ), int( saber ) );
	arenaMedia_t		local;
	const arenaMedia_t *media = NULL;
	if ( cache ) {
		for ( int i = 0; i < cache->Num( ); ++i ) {
			if ( ( *cache )[ i ].key == key ) {
				media = &( *cache )[ i ];
				break;
			}
		}
	}
	if ( !media ) {
		local.key = key;
		// Use the same lower.md3 as the campaign inventory seeker. The retail
		// remote profile has no standalone GLM in Academy's archives.
		if ( mouse || remote || seeker ) {
			idStr		materials;
			const idStr stem = idStr( outputNamespace.assets ) + "/" + scene + "_npc_" + role;
			if ( !SmallDroidModel( assets, seeker ? "remote_sp" : role, remote || seeker ? "remote" : role, materials,
								   local.model, stem, &output, &owned ) ||
				 !PublishSceneMedia( "materials/" + stem + ".mtr", materials.c_str( ), materials.Length( ), output,
									 owned ) ) {
				return false;
			}
			if ( mouse ) {
				local.fields = "\"team\" \"2\"\n\"use_combat_bbox\" \"1\"\n\"offsetModel\" \"0 0 24\"\n"
							   "\"can_pickup_weapons\" \"0\"\n\"weapon_none\" \"1\"\n\"use_aas\" \"aas32\"\n";
			}
		} else if ( mine || glider ) {
			// Inherit the converted clip, sound and collision bindings. Title,
			// spawn class, hull, health and NPC stats belong to Academy below.
			local.model	 = model + "_model";
			local.fields = "\"inherit\" \"" + model + "\"\n";
		} else if ( !ExportArenaMedia( base, scene, role, assets, decl, work, output, owned, campaign, profile,
									   local ) ) {
			return false;
		}
		if ( cache ) {
			cache->Append( local );
		}
		media = &local;
	}
	idStr fields = media->fields;
	if ( !campaign && boba ) {
		// Academy requests this Outcast sample but omits it from the shipped
		// archives. Resolve it only from the active Academy search path.
		const char		*source = "sound/effects/combustfire.mp3";
		assetReference_t sample;
		if ( assets.Find( source, sample ) ) {
			if ( !ArenaJediSound( assets, idStr( scene ) + "_npc_" + role, "combustfire", source, false, fields, work,
								  output, owned ) ) {
				return false;
			}
		} else {
			common->Warning( "jkxQ3Convert: %s has no Academy ignition sample %s", role, source );
		}
	}
	// The destroyer can share the drain cultist's mesh. Keep its terminal
	// attack and looping sound on the profile, outside the media cache.
	if ( !campaign && !idStr::Icmp( role, "cultist_destroyer" ) ) {
		if ( !ArenaJediSound( assets, idStr( scene ) + "_npc_" + role, "destroyer_loop",
							  "sound/movers/objects/green_beam_lp2.wav", true, fields, work, output, owned ) ) {
			return false;
		}
		fields += va( "\"def_destroyer_damage\" \"%s_explosion\"\n", name.c_str( ) );
		decl += va( "entityDef %s_explosion {\n\"damage\" \"200\"\n\"radius\" \"512\"\n\"arenaSplash\" \"1\"\n}\n",
					name.c_str( ) );
	}
	if ( !campaign && !idStr::Icmpn( role, "shadowtrooper", 13 ) &&
		 ( !ArenaJediSound( assets, idStr( scene ) + "_npc_" + role, "cloak", "sound/chars/shadowtrooper/cloak.wav",
							false, fields, work, output, owned ) ||
		   !ArenaJediSound( assets, idStr( scene ) + "_npc_" + role, "decloak", "sound/chars/shadowtrooper/decloak.wav",
							false, fields, work, output, owned ) ) ) {
		return false;
	}
	const bool airborne = remote || seeker || model == "probe" || model == "interrogator" || model == "sentry";
	if ( airborne ) {
		const idStr root = outputNamespace.Assets( "sound" ) + scene + "_npc_" + role;
		if ( !ArenaFlightMedia( assets, root, remote ? idStr( "remote" ) : kind, fields, work, output, owned ) ) {
			return false;
		}
		fields += seeker ? "\"team\" \"0\"\n" : "\"team\" \"1\"\n";
		fields += "\"flying\" \"1\"\n\"use_combat_bbox\" \"1\"\n\"weapon_none\" \"1\"\n\"can_pickup_weapons\" \"0\"\n";
		fields += "\"fly_pitch_max\" \"0\"\n\"fly_roll_max\" \"0\"\n\"fly_offset\" \"0\"\n\"fly_bob_strength\" \"0\"\n";
		fields += va( "\"fly_speed\" \"%d\"\n", profile.GetInt( "runSpeed" ) );
		fields += "\"fx_probe_muzzle\" \"effects/jk2/bryar_flash.fx\"\n";
		if ( seeker ) {
			fields += "\"use_aas\" \"aas_probe\"\n\"def_seeker_bolt\" \"academy_seeker_projectile\"\n\"fx_muzzle\" "
					  "\"effects/jk2/bryar_flash.fx\"\n\"fx_seeker_death\" \"effects/jk2/small_explode\"\n";
		} else if ( model == "sentry" ) {
			fields +=
				"\"use_aas\" \"aas48\"\n\"offsetModel\" \"0 0 24\"\n\"fx_sentry_death\" \"effects/jk2/med_explode\"\n";
		} else if ( model == "interrogator" ) {
			// DeathFX plays the droid graph and the interrogator's own
			// explosion sample. Keep the latter on the actor channel.
			const idStr death = idStr( outputNamespace.assets ) + "/" + scene + "_npc_" + role + "_death";
			if ( !ExportDroidExplosion( assets, death, "explosions/droidexplosion1", true, work, output, owned ) ) {
				return false;
			}
			fields += "\"use_aas\" \"aas_probe\"\n\"fx_interrogator_death\" \"effects/" + death + "\"\n";
		} else if ( remote ) {
			fields += "\"use_aas\" \"aas_probe\"\n\"def_remote_bolt\" \"remote_droid_bolt\"\n\"fx_droid_death\" "
					  "\"effects/jk2/small_explode\"\n";
		} else {
			const idStr death = idStr( outputNamespace.assets ) + "/" + scene + "_npc_" + role + "_death";
			if ( !ExportAcademyProbeExplosion( base, assets, death, true, work, output, owned ) ) {
				return false;
			}
			fields += "\"use_aas\" \"aas_probe\"\n\"fx_droid_death\" \"effects/" + death + "\"\n";
		}
	}
	if ( !campaign && !idStr::Icmp( profile.GetString( "weapon" ), "WP_MELEE" ) ) {
		for ( int i = 1; i <= 4; ++i ) {
			fields += va( "\"snd_kick%d\" \"jkx/jk3/melee/punch%d\"\n", i, i );
		}
	}
	if ( saber ) {
		// NPC_ParseParms packs one override per hand into boltToPlayer.
		// saberColor2 is blade two of the first hilt, not the second hand.
		const char *const hilts[] = { "saber", "saber2", "saberColor", "saber2Color" };
		for ( const char *key : hilts ) {
			const char *value = profile.GetString( key );
			if ( *value ) {
				if ( !idGameDirPolicy::IsPortableSegment( value ) ) {
					return false;
				}
				fields += va( "\"%s\" \"%s\"\n", key, value );
			}
		}
	}
	if ( !campaign && ( saber || boba || model == "cultist" ) ) {
		// Academy MP NPC_ParseParms caps both the Force ranks and the last
		// saberStyle at five, even for the dual and staff profiles (6 and 7).
		static const struct powerField_t {
			const char *source;
			const char *key;
		} powers[] = {
			{ "FP_LEVITATION", "force_jump_level" },	 { "FP_PUSH", "force_push_level" },
			{ "FP_PULL", "force_pull_level" },			 { "FP_GRIP", "force_grip_level" },
			{ "FP_DRAIN", "force_drain_level" },		 { "FP_LIGHTNING", "force_lightning_level" },
			{ "FP_HEAL", "force_heal_level" },			 { "FP_SPEED", "force_speed_level" },
			{ "FP_RAGE", "force_rage_level" },			 { "FP_ABSORB", "force_absorb_level" },
			{ "FP_PROTECT", "force_protect_level" },	 { "FP_SEE", "force_sight_level" },
			{ "FP_TELEPATHY", "force_mindtrick_level" }, { "FP_SABERTHROW", "force_saberthrow_level" },
		};

		for ( const powerField_t &power : powers ) {
			fields += va( "\"%s\" \"%d\"\n", power.key, idMath::ClampInt( 0, 5, profile.GetInt( power.source ) ) );
		}
		fields += va( "\"saber_defense\" \"%d\"\n", idMath::ClampInt( 0, 5, profile.GetInt( "FP_SABER_DEFENSE" ) ) );
		fields += va( "\"saber_offense\" \"%d\"\n", idMath::ClampInt( 0, 5, profile.GetInt( "FP_SABER_OFFENSE" ) ) );
		fields += va( "\"saberAnimLevel\" \"%d\"\n", idMath::ClampInt( 0, 5, profile.GetInt( "saberStyle" ) ) );
	}
	// Glider inherits playerMins when its profile omits width.
	const int width	 = profile.GetInt( "width", campaign && glider ? "16" : "15" );
	const int height = profile.GetInt( "height", "64" );
	if ( width < 1 || height < 1 || width > 1024 || height > 2048 ) {
		return false;
	}
	decl += "entityDef " + name + " {\n";
	if ( campaign && ( mine || glider ) ) {
		decl += va( "\"spawnclass\" \"%s\"\n\"title\" \"jk3\"\n", mine ? "jkxMineMonster" : "jkxNPC" );
	} else if ( campaign ) {
		decl += va( "\"spawnclass\" \"%s\"\n\"title\" \"jk3\"\n\"team\" \"1\"\n\"use_combat_bbox\" \"1\"\n",
					model == "sand_creature" ? "jkxSandCreature" : "jkxBeast" );
		if ( model == "mutant_rancor" ) {
			decl += "\"spawnflags\" \"1\"\n\"fx_breath\" \"effects/jk3/mrancor/breath.fx\"\n";
		}
	} else {
		decl += va( "\"spawnclass\" \"%s\"\n\"title\" \"jk3\"\n\"networkSync\" \"1\"\n",
					mouse					  ? "jkxMouseDroid"
					: model == "sentry"		  ? "jkxSentry"
					: model == "interrogator" ? "jkxInterrogator"
											  : "jkxNPC" );
	}
	if ( campaign && model == "sand_creature" ) {
		decl += "\"fx_sand_move\" \"effects/jk3/sand/sand_move.fx\"\n"
				"\"fx_sand_move_breach\" \"effects/jk3/sand/sand_move_breach.fx\"\n"
				"\"fx_sand_spray\" \"effects/jk3/sand/sand_spray.fx\"\n"
				"\"fx_sand_dive\" \"effects/jk3/sand/sand_dive.fx\"\n";
	}
	decl += fields;
	decl += "\"model\" \"" + media->model + "\"\n\"npc_type\" \"" + role + "\"\n\"npc_class\" \"" + kind + "\"\n";
	const int bottom = airborne && model != "sentry" ? -24 : 0;
	decl +=
		va( "\"mins\" \"-%d -%d %d\"\n\"maxs\" \"%d %d %d\"\n", width, width, bottom, width, width, height + bottom );
	decl += va( "\"eye_height\" \"%d\"\n\"npc_profile_health\" \"%d\"\n\"health\" \"%d\"\n", height + bottom - 4,
				profile.GetInt( "health" ), profile.GetInt( "health", "100" ) );
	if ( kind == "rancor" || kind == "wampa" ) {
		decl += va( "\"mass\" \"%d\"\n", kind == "rancor" ? 1000 : 300 );
	}
	for ( const arenaDroid_t &droid : arenaDroids ) {
		if ( model != droid.model ) {
			continue;
		}
		const idStr root = outputNamespace.Assets( "sound" ) + scene + "_" + droid.model;
		decl += mouse ? "\"fx_droid_death\" \"effects/jk2/small_explode\"\n"
					  : "\"fx_droid_death\" \"effects/jk2/med_explode\"\n";
		decl += "\"snd_droid_death\" \"" + root + "_explode\"\n";
		if ( mouse || model == "r2d2" || model == "r5d2" ) {
			decl += va( "\"snd_motor\" \"%s_motor\"\n", root.c_str( ) );
		}
		for ( int i = 1; i <= droid.count; ++i ) {
			decl += va( "\"snd_chatter%d\" \"%s_%s%d\"\n", i, root.c_str( ), droid.chatter, i );
		}
		if ( droid.painExtension ) {
			for ( int i = 25; i <= 100; i += 25 ) {
				decl += va( "\"snd_pain%d\" \"%s_pain%d\"\n", i, root.c_str( ), i );
			}
		}
		break;
	}
	// NPC_Spawn_Do resets script flags after NPC_ParseParms. The Tusken
	// sniper's authored altFire does not survive NPC_DefaultScriptFlags.
	NPCProfileFields( profile, decl, true, !campaign );
	decl += va( "\"turn_rate\" \"%g\"\n", profile.GetFloat( "yawSpeed", "90" ) );
	if ( campaign ) {
		decl += "}\n";
		return true;
	}
	decl += "}\nentityDef " + name + "_spawner {\n\"spawnclass\" \"jkxNPCSpawner\"\n\"networkSync\" \"0\"\n";
	decl += "\"noclipmodel\" \"1\"\n\"def_npc\" \"" + name + "\"\n}\n";
	return true;
}

static bool ExportArenaNPCs( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idDict seen;
	idStr  decl;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const arenaNPC_t  npc	  = ArenaNPCRole( entities, i );
		const int		  slots	  = npc.randomStudent ? arenaStudentCount : npc.randomSaber ? 6 : 2;
		for ( int slot = 0; slot < slots; ++slot ) {
			const char *role = npc.randomStudent ? campaignStudentRoles[ slot ]
							   : npc.randomSaber
								   ? jkx::CultistSaberProfile( jkx::CultistFlags( slot / 2, slot % 2 ), false )
								   : ( slot ? npc.alternate : npc.role );
			if ( !role || seen.FindKey( role ) ) {
				continue;
			}
			if ( !work || !ExportArenaNPC( base, scene, role, assets, decl, work, output, owned ) ) {
				common->Warning( "jkxQ3Convert: could not export arena NPC %s", role );
				return false;
			}
			--work;
			seen.SetBool( role, true );
		}
	}
	if ( !ExportArenaDroidSounds( assets, scene, &seen, true, work, output, owned ) ) {
		return false;
	}
	return decl.IsEmpty( ) || PublishSceneMedia( idStr( "def/" ) + outputNamespace.assets + "_" + scene + "_npcs.def",
												 decl.c_str( ), decl.Length( ), output, owned );
}

// The same cast can be staged before its owning Siege map is converted.
// Keep the profile definitions separate from map-local spawners and media.
static void ExportArenaCast( const char *base ) {
	assetSet_t	  assets;
	idList<idStr> owned;
	idStr		  decl;
	// The full standalone cast includes every multipart student, unlike
	// a map export. Allow for their cut meshes and decoded voice banks
	// without increasing any individual file or map conversion limit.
	const uint64_t castLimit = ( 512ull + 16ull * arenaStudentCount ) * 1024ull * 1024ull;
	uint64_t	   work		 = castLimit;
	uint64_t	   output	 = castLimit;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<arenaMedia_t> cache;
	bool				 success = true;
	const int			 regular = int( sizeof( arenaRoles ) / sizeof( arenaRoles[ 0 ] ) );
	for ( int i = 0; i < regular + arenaStudentCount; ++i ) {
		const char *role = i < regular ? arenaRoles[ i ] : campaignStudentRoles[ i - regular ];
		if ( !OutcastCreatureMedia( role, false ) ) {
			continue;
		}
		if ( !ExportArenaNPC( base, "arena", role, assets, decl, work, output, owned, false, &cache ) ) {
			common->Warning( "jkxQ3Convert: arena profile failed: %s (%u work bytes and %u output bytes remaining)",
							 role, unsigned( work ), unsigned( output ) );
			success = false;
			break;
		}
	}
	if ( success && ExportArenaDroidSounds( assets, "arena", NULL, true, work, output, owned ) &&
		 PublishSceneMedia( idStr( "def/" ) + outputNamespace.assets + "_arena_npcs.def", decl.c_str( ), decl.Length( ),
							output, owned ) ) {
		common->Printf( "jkxQ3Convert: exported arena cast\n" );
		common->Printf( "jkxQ3Convert: arena cast used %u work bytes and %u output bytes\n",
						unsigned( castLimit - work ), unsigned( castLimit - output ) );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: arena cast failed" );
}

#include "Q3SandEffects.inl"

static bool ExportMutantBreath( assetSet_t &assets, uint64_t &output, idList<idStr> &owned ) {
	idStr  effect;
	idStr  materials;
	idDict imagesByShader;
	if ( !BuildMutantBreath( assets, effect, imagesByShader ) ) {
		return false;
	}
	for ( int i = 0; i < imagesByShader.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = imagesByShader.GetKeyVal( i );
		assetReference_t  ref;
		idList<byte>	  bytes;
		idStr			  leaf = entry->GetValue( );
		leaf.StripPath( );
		const idStr path = "textures/jk3/mrancor/" + leaf;
		if ( !assets.Find( entry->GetValue( ), ref ) || !assets.Read( ref, bytes ) ||
			 !PublishSceneMedia( path, bytes.Ptr( ), bytes.Num( ), output, owned ) ) {
			return false;
		}
		materials +=
			va( "jk3/mrancor/%s\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend %s\nmap %s\nvertexColor\n}\n}\n",
				entry->GetKey( ).c_str( ), entry->GetKey( ) == "puffdark" ? "blend" : "add", path.c_str( ) );
	}
	return PublishSceneMedia( "materials/jk3/mrancor.mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/jk3/mrancor/breath.fx", effect.c_str( ), effect.Length( ), output, owned );
}

static bool ExportMarkAmmo( const char *base, assetSet_t &assets, idStr &out, idList<idStr> &owned, uint64_t &output,
							uint64_t &work );

static bool ExportCampaignBeasts( const char *base, assetSet_t &assets ) {
	idList<idStr> owned;
	idStr		  decl;
	uint64_t	  work	  = 512u * 1024u * 1024u;
	uint64_t	  output  = 512u * 1024u * 1024u;
	const char	 *roles[] = { "wampa",		 "rancor", "mutant_rancor", "sand_creature", "sand_creature_fast",
							  "minemonster", "glider" };
	bool		  ok	  = ExportSandEffects( assets, output, owned ) && ExportMutantBreath( assets, output, owned ) &&
							ExportMarkAmmo( base, assets, decl, owned, output, work );
	if ( !ok ) {
		common->Warning( "jkxQ3Convert: could not export campaign beast effects or ammunition" );
	}
	for ( const char *role : roles ) {
		if ( !ok ) {
			break;
		}
		if ( !OutcastCreatureMedia( role, false ) ) {
			continue;
		}
		if ( !ExportArenaNPC( base, "campaign", role, assets, decl, work, output, owned, true ) ) {
			common->Warning( "jkxQ3Convert: campaign beast profile failed: %s", role );
			ok = false;
			break;
		}
	}
	if ( ok && PublishSceneMedia( idStr( "def/" ) + outputNamespace.assets + "_campaign_beasts.def", decl.c_str( ),
								  decl.Length( ), output, owned ) ) {
		common->Printf( "jkxQ3Convert: exported campaign beasts\n" );
		return true;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	return false;
}

static void ExportCampaignBeasts( const char *base ) {
	assetSet_t assets;
	if ( OpenSources( base, assets ) ) {
		ExportCampaignBeasts( base, assets );
	}
}
