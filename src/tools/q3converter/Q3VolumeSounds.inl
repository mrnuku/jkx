// Copyright (C) 2026 JKX
// Sound sets belong to the ambient mixer. Direct speakers own individual
// samples even when their first playback starts as a continuous loop.
static bool ExportSpeakerNoise( const entityView_t &entities, int i, assetSet_t &assets, bool mp, const idStr &root,
								idDict &published, idStr &sounds, idList<mapVolumeCue_t> &cues, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	const entityString_t *set = entities.Find( i, "soundSet" );
	if ( set && ( !mp || outputNamespace.academy ) && set->length ) {
		return true;
	}
	char  noise[ 512 ];
	float count = 0;
	bool  found;
	if ( !mp &&
		 ( !entities.Scalar( i, "sounds", count, found ) || count < 0 || count > 256 || int( count ) != count ) ) {
		return false;
	}
	if ( !entities.CopyAssetPath( i, count ? "paintarget" : "noise", noise, sizeof( noise ) ) ) {
		return false;
	}
	if ( !*noise ) {
		common->Warning( "jkxQ3Convert: target_speaker %d lacks a sample", i );
		return true;
	}
	if ( mp && *noise == '*' ) {
		mapVolumeCue_t cue = { };
		const bool receiver = BindSpeakerVoice( noise, outputNamespace.academy, i, cue );
		if ( !cue.shader[ 0 ] ) {
			common->Warning( "jkxQ3Convert: unsupported custom speaker %d '%s'", i, noise );
		}
		if ( !receiver ) {
			return true;
		}
		if ( cues.Num( ) >= 16384 ) {
			return false;
		}
		cues.Append( cue );
		return true;
	}
	// The paintarget template comes from a map. Substitute one decimal
	// placeholder without passing the authored text to a printf function.
	const char *slot = strstr( noise, "%d" );
	if ( count && ( !slot || strchr( noise, '%' ) != slot || strchr( slot + 2, '%' ) ) ) {
		common->Warning( "jkxQ3Convert: invalid numbered speaker %d '%s'", i, noise );
		return true;
	}
	const int start = cues.Num( );
	for ( int j = 1; j <= ( count ? int( count ) : 1 ); ++j ) {
		idStr member = noise;
		if ( count ) {
			member.Replace( "%d", va( "%d", j ) );
		}
		if ( !published.FindKey( member ) ) {
			assetReference_t source;
			if ( !ResolveIcarusSound( assets, member, source ) ) {
				common->Warning( "jkxQ3Convert: unresolved speaker %d '%s'", i, member.c_str( ) );
				cues.SetNum( start );
				return true;
			}
			const idStr shader = "sound/" + root + va( "speaker_%d", published.GetNumKeyVals( ) );
			idStr		sample;
			if ( !BindRetailSound( assets, source, sample, owned, 16u * 1024u * 1024u, &output, &work ) ) {
				return false;
			}
			sounds += shader + "\n{\n" + sample + "\n}\n";
			published.Set( member, shader );
		}
		mapVolumeCue_t cue	  = { };
		const char	  *shader = published.GetString( member );
		if ( cues.Num( ) >= 16384 || strlen( shader ) >= sizeof( cue.shader ) ) {
			return false;
		}
		cue.sourceEntity = i;
		cue.key			 = "snd_noise";
		idStr::Copynz( cue.shader, shader, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

struct sceneScore_t {
	idList<unsigned char> metadata;
	idDict				  durations;
	idDict				  bindings;
	idStr				  definitions;
};

static bool ExportScoreCue( assetSet_t &assets, const idStr &member, const idStr &cue, bool loop, idDict &durations,
							idStr &declarations, idList<idStr> &owned, uint64_t &outputBudget, uint64_t &workBudget );
static bool ExportScoreMap( assetSet_t &assets, const idList<unsigned char> &metadata, const char *map,
							const scoreProfile_t &profile, const idStr &prefix, bool academy, const char *death,
							idDict &durations, idStr &declarations, idStr &defs, idList<idStr> &owned,
							uint64_t &outputBudget, uint64_t &workBudget );

static bool ResolveSceneScore( assetSet_t &assets, sceneScore_t &score, const idStr &name, scoreProfile_t &profile,
							   uint64_t &work ) {
	if ( score.metadata.Num( ) == 0 ) {
		assetReference_t source;
		if ( !assets.Find( "ext_data/dms.dat", source ) || !assets.Read( source, score.metadata, 64u * 1024u ) ) {
			score.metadata.Clear( );
			return false;
		}
		score.metadata.Append( 0 );
	}
	if ( work < uint64_t( score.metadata.Num( ) ) ) {
		return false;
	}
	work -= score.metadata.Num( );
	return ReadScoreMap( score.metadata, name, profile );
}

// CG_StartMusic passes empty tokens through to the sound system. Both
// SP clients then look up the server level name in levelmusic. The map
// owns its declarations, while uses and useboss select the original PCM.
static bool ExportLevelScore( assetSet_t &assets, const idStr &name, idStrList &owned, uint64_t &output, uint64_t &work ) {
	sceneScore_t score;
	scoreProfile_t profile;
	if ( !ResolveSceneScore( assets, score, name, profile, work ) ) {
		if ( score.metadata.Num( ) && !HasScoreMap( score.metadata, name ) ) {
			return true;
		}
		scoreGroup_t group;
		if ( ReadScoreLevel( score.metadata, name, group ) && group.uses.IsEmpty( ) &&
			 ( group.explore.IsEmpty( ) || group.action.IsEmpty( ) ) ) {
			// Placeholder sets have no playable dynamic pair.
			return true;
		}
		common->Warning( "jkxQ3Convert: invalid dynamic music for %s", name.c_str( ) );
		return false;
	}
	const idStr bank = idStr( outputNamespace.assets ) + "_" + name + "_level_music";
	const idStr prefix = idStr( "jkx/" ) + outputNamespace.assets + "/music/" + name + "/";
	const idStr death = prefix + "death";
	idStr sounds;
	return ExportScoreCue( assets, "music/death_music", death, false, score.durations, sounds, owned, output, work ) &&
		   ExportScoreMap( assets, score.metadata, name, profile, prefix, outputNamespace.academy, death,
						   score.durations, sounds, score.definitions, owned, output, work ) &&
		   PublishSceneMedia( "sound/" + bank + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "def/" + bank + ".def", score.definitions.c_str( ), score.definitions.Length( ), output, owned );
}

static bool FindTargetMusic( assetSet_t &assets, const char *member, assetReference_t &source ) {
	char path[ 512 ];
	if ( !archiveView_t::Normalize( member, path ) || idStr::Cmpn( path, "music/", 6 ) ) {
		return false;
	}
	const idStr track = path;
	if ( idStr::CheckExtension( path, ".wav" ) || idStr::CheckExtension( path, ".mp3" ) ) {
		return assets.Find( track, source );
	}
	// S_StartBackgroundTrack defaults extensionless names to MP3, even
	// when the archive also contains a WAV with the same basename.
	return assets.Find( track + ".mp3", source );
}

static bool ArenaScoreTrack( assetSet_t &assets, const assetReference_t &source, uint64_t &work ) {
	// S_StartBackgroundTrack_Actual asks MP3_IsValid for stereo music.
	// Check the source header without producing a second PCM track.
	idList<unsigned char> bytes;
	if ( !assets.Read( source, bytes, 16u * 1024u * 1024u ) || !bytes.Num( ) ) {
		return false;
	}
	const uint64_t cost = assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	if ( work < cost ) {
		return false;
	}
	work -= cost;
	mp3dec_t decoder;
	mp3dec_init( &decoder );
	mp3dec_frame_info_t frame  = { };
	const int			frames = mp3dec_decode_frame( &decoder, bytes.Ptr( ), bytes.Num( ), NULL, &frame );
	return ArenaScoreFormat( frames, frame.layer, frame.channels, frame.hz );
}

static bool ExportTargetMusic( sceneScore_t &score, const char *stem, const entityView_t &entities, int i, bool mp,
							   assetSet_t &assets, const idStr &root, idDict &published, idStr &sounds,
							   idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	char music[ 512 ] = { };
	if ( entities.Find( i, "music" ) && !RunnerText( entities, i, "music", music, sizeof( music ) ) ) {
		return false;
	}
	const targetMusicTracks_t tracks = ParseTargetMusic( music );
	const bool				  implicit = !tracks.intro[ 0 ];
	if ( implicit && ( i || mp ) ) {
		return true;
	}
	idStr track = implicit ? stem : tracks.intro;
	track.BackSlashesToSlashes( );
	track.ToLower( );
	// S_StartBackgroundTrack tries the literal file first. A slash in a
	// missing file name does not prevent lookup of its final component.
	assetReference_t literal = { };
	const bool dynamic = implicit || !FindTargetMusic( assets, track, literal );
	idStr	   name	   = track;
	name.StripPath( );
	const bool academy = outputNamespace.academy;
	if ( dynamic && mp && !academy ) {
		// Outcast MP only streams explicit files, even when the shared
		// archives contain a campaign profile with this name.
		common->Warning( "jkxQ3Convert: unsupported Outcast MP music profile '%s' at %d", music, i );
		return true;
	}
	if ( implicit ) {
		return ExportLevelScore( assets, name, owned, output, work );
	}
	idStr profileName = tracks.intro;
	const bool localProfile = dynamic && !mp;
	if ( localProfile ) {
		profileName = root + "dms_" + name;
		profileName.Replace( "/", "_" );
		if ( !score.bindings.FindKey( name ) ) {
			scoreProfile_t profile;
			if ( !ResolveSceneScore( assets, score, name, profile, work ) ) {
				if ( !HasScoreMap( score.metadata, name ) ) {
					common->Warning( "jkxQ3Convert: no track or dynamic profile for '%s' at %d", music, i );
					return true;
				}
				common->Warning( "jkxQ3Convert: unresolved score profile '%s' at %d", name.c_str( ), i );
				return false;
			}
			const idStr prefix = root + "dms_" + profile.folder + "_";
			const idStr death  = root + "dms_death";
			if ( !ExportScoreCue( assets, "music/death_music", death, false, score.durations, sounds, owned, output,
								  work ) ||
				 !ExportScoreMap( assets, score.metadata, profileName, profile, prefix, academy, death, score.durations,
								  sounds, score.definitions, owned, output, work ) ) {
				return false;
			}
			score.bindings.Set( name, prefix + profile.tracks[ 0 ] );
		}
	}
	const idStr key		= idStr( "score:" ) + music;
	if ( localProfile ) {
		published.Set( key, score.bindings.GetString( name ) );
	} else if ( !published.FindKey( key ) ) {
		scoreProfile_t profile;
		if ( dynamic && !ResolveSceneScore( assets, score, name, profile, work ) ) {
			common->Warning( "jkxQ3Convert: unresolved music profile '%s' at %d", music, i );
			return true;
		}
		assetReference_t source = literal;
		if ( dynamic ) {
			const idStr member = idStr( "music/" ) + profile.folder + "/" + profile.tracks[ 0 ];
			if ( !FindTargetMusic( assets, member, source ) ) {
				common->Warning( "jkxQ3Convert: missing target music '%s' at %d", music, i );
				return true;
			}
		}
		if ( dynamic && mp ) {
			// Academy's default dynamic mode requires both tracks to start.
			// S_Music_GetRequestedState always returns NULL in MP, so the
			// game never requests a transition out of the initial explore cue.
			assetReference_t action;
			const idStr		 actionName = idStr( "music/" ) + profile.folder + "/" + profile.tracks[ 1 ];
			if ( !FindTargetMusic( assets, actionName, action ) || !ArenaScoreTrack( assets, action, work ) ||
				 !ArenaScoreTrack( assets, source, work ) ) {
				common->Warning( "jkxQ3Convert: incomplete Academy MP music profile '%s' at %d", music, i );
				return true;
			}
		}
		const idStr shader = "sound/" + root + va( "music_%d", published.GetNumKeyVals( ) );
		idStr		leadin;
		// Original Outcast SP passed the intro twice. OpenJK uses Academy's
		// second file when present and repeats the intro for a missing loop.
		// A dynamic set owns its own transitions and ignores the second token.
		if ( !dynamic && tracks.loop[ 0 ] ) {
			assetReference_t loop;
			if ( FindTargetMusic( assets, tracks.loop, loop ) && idStr::Icmp( source.name, loop.name ) ) {
				idStr intro;
				if ( !BindRetailSound( assets, source, intro, owned, 16u * 1024u * 1024u, &output, &work ) ) {
					return false;
				}
				leadin = "leadin " + intro + "\n";
				source = loop;
			}
		}
		idStr sample;
		if ( !BindRetailSound( assets, source, sample, owned, 16u * 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		sounds += shader + "\n{\nglobal\nlooping\nnoRandomStart\nsoundClass 3\n" + leadin + sample + "\n}\n";
		published.Set( key, shader );
	}
	mapVolumeCue_t cue	  = { };
	const char	  *shader = published.GetString( key );
	if ( cues.Num( ) >= 16384 || strlen( shader ) >= sizeof( cue.shader ) ) {
		return false;
	}
	cue.sourceEntity = i;
	const targetMusicBinding_t binding = TargetMusicBinding( i, mp, dynamic, idStr::Cmp( tracks.intro, music ) != 0 );
	cue.key							   = binding.key;
	idStr::Copynz( cue.shader, shader, sizeof( cue.shader ) );
	cues.Append( cue );
	if ( binding.dynamicFlag ) {
		if ( cues.Num( ) >= 16384 ) {
			return false;
		}
		cue.key = "music_dynamic";
		idStr::Copynz( cue.shader, "1", sizeof( cue.shader ) );
		cues.Append( cue );
	}
	if ( binding.profile || localProfile ) {
		if ( cues.Num( ) >= 16384 || profileName.Length( ) >= int( sizeof( cue.shader ) ) ) {
			return false;
		}
		cue.key = "music_profile";
		idStr::Copynz( cue.shader, profileName, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

// Both campaigns and Academy MP play a bmodelSet. A null channel is deliberate:
// the stock torches supply only BMS_MID and never make a start/stop sound.
static bool ExportRunnerSoundSet( const entityView_t &entities, int i, assetSet_t &assets, const idStr &root,
								  doorSoundLibrary_t &library, bool &loaded, idDict &published, idStr &sounds,
								  idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
								  idList<idStr> &owned ) {
	char name[ 128 ];
	if ( !RunnerText( entities, i, "soundSet", name, sizeof( name ) ) ) {
		return false;
	}
	if ( !name[ 0 ] ) {
		return true;
	}
	if ( !loaded ) {
		assetReference_t	  source;
		idList<unsigned char> bytes;
		if ( !assets.Find( "sound/sound.txt", source ) || !assets.Read( source, bytes, MAX_DOOR_SOUND_FILE_BYTES ) ||
			 uint64_t( bytes.Num( ) ) > work ||
			 !library.Open( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ), true ) ) {
			common->Warning( "jkxQ3Convert: invalid fx_runner sound library" );
			return false;
		}
		work -= uint64_t( bytes.Num( ) );
		loaded = true;
	}
	const doorSoundSet_t *set = library.Find( name );
	if ( !set ) {
		common->Warning( "jkxQ3Convert: unresolved fx_runner sound set '%s' on entity %d", name, i );
		return true;
	}
	static const char *const keys[] = { "snd_start", "snd_mid", "snd_end" };
	for ( int j = 0; j < DOOR_SOUND_CUE_COUNT; ++j ) {
		const idStr &sample = set->samples[ j ];
		if ( sample.IsEmpty( ) ) {
			continue;
		}
		// A looping shader cannot also serve a one-shot speaker or edge cue.
		const bool	loop = j == 1;
		const idStr key	 = idStr( loop ? "runner_loop:" : "runner_edge:" ) + sample;
		if ( !published.FindKey( key ) ) {
			assetReference_t source;
			if ( !ResolveIcarusSound( assets, sample, source ) ) {
				common->Warning( "jkxQ3Convert: unavailable fx_runner sound '%s' on entity %d", sample.c_str( ), i );
				published.Set( key, "" );
				continue;
			}
			const idStr shader = root + va( "runner_%d", published.GetNumKeyVals( ) );
			if ( !TurretSound( assets, shader, sample, loop, sounds, work, output, owned ) ) {
				return false;
			}
			published.Set( key, "sound/" + shader );
		}
		const char *shader = published.GetString( key );
		if ( !*shader ) {
			continue;
		}
		mapVolumeCue_t cue = { };
		if ( cues.Num( ) >= 16384 || strlen( shader ) >= sizeof( cue.shader ) ) {
			return false;
		}
		cue.sourceEntity = i;
		cue.key			 = keys[ j ];
		idStr::Copynz( cue.shader, shader, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

#include "Q3AmbientSounds.inl"

#include "Q3Teleport.inl"

// G_InitGame registers both client supply loops independently of map entities.
static bool ExportSiegeSupport( assetSet_t &assets, const idStr &root, idStr &sounds, idList<mapVolumeCue_t> &cues,
								uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const char *const names[] = { "healed", "supplied" };
	for ( const char *name : names ) {
		const idStr		 source = idStr( "sound/player/supp_" ) + name + ".wav";
		assetReference_t sample;
		if ( !ResolveIcarusSound( assets, source, sample ) ) {
			common->Warning( "jkxQ3Convert: unavailable Siege support sound %s", source.c_str( ) );
			continue;
		}
		const idStr	   shader = root + "med_" + name;
		const idStr	   path	  = "sound/" + shader;
		mapVolumeCue_t cue	  = { };
		if ( cues.Num( ) >= 16384 || path.Length( ) >= int( sizeof( cue.shader ) ) ||
			 !TurretSound( assets, shader, source, true, sounds, work, output, owned ) ) {
			return false;
		}
		cue.key = idStr( "snd_med_" ) + name;
		idStr::Copynz( cue.shader, path, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

static bool StormTemplates( assetSet_t &assets, uint64_t &work );
static bool ExportLightningGraph( assetSet_t &assets, const idStr &root, idStr *names, idStr &materials, uint64_t &work,
								  uint64_t &output, idList<idStr> &owned, bool multiplayer );

static bool ExportLightningTrigger( const entityView_t &entities, int i, assetSet_t &assets, const idStr &root,
									idStr *names, idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
									idList<idStr> &owned ) {
	char effect[ 256 ];
	if ( !RunnerText( entities, i, "lightningfx", effect, sizeof( effect ) ) || !effect[ 0 ] ) {
		common->Warning( "jkxQ3Convert: trigger_lightningstrike %d missing or invalid lightningfx", i );
		return false;
	}
	idStr graph = effect;
	if ( graph.CheckExtension( ".efx" ) ) {
		graph.StripFileExtension( );
	}
	if ( graph.Icmp( "env/huge_lightning" ) && graph.Icmp( "effects/env/huge_lightning" ) ) {
		common->Warning( "jkxQ3Convert: trigger_lightningstrike %d requires an authored lightningfx binding for '%s'",
						 i, effect );
		return true;
	}
	// The arena trigger shares the traced bolt and impact with campaign storms,
	// but has no rain, thunder or other weather dependencies.
	if ( names[ WEATHER_LIGHTNING ].IsEmpty( ) ) {
		if ( !StormTemplates( assets, work ) ) {
			return true;
		}
		idStr materials;
		if ( !ExportLightningGraph( assets, root, names, materials, work, output, owned, true ) ||
			 !PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output,
								 owned ) ) {
			return false;
		}
	}
	for ( int j = 0; j < 2; ++j ) {
		const idStr	  &shader = names[ j ? WEATHER_IMPACT : WEATHER_LIGHTNING ];
		mapVolumeCue_t cue	  = { };
		if ( cues.Num( ) >= 16384 || shader.Length( ) >= int( sizeof( cue.shader ) ) ) {
			return false;
		}
		cue.sourceEntity = i;
		cue.key			 = j ? "fx_impact" : "fx_strike";
		idStr::Copynz( cue.shader, shader, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

// Bind only real samples present in the selected title. Both retail SP
// defaults name sound/world/electro, which neither game's archives ship.
static bool ExportVolumeSounds( const entityView_t &entities, assetSet_t &assets, const char *stem, bool mp,
								idList<mapVolumeCue_t> &cues, const idList<mapScriptRunner_t> &runners, uint64_t &work,
								uint64_t &output, idList<idStr> &owned, bool levelOnly = false ) {
	const bool	academy = outputNamespace.academy;
	const idStr root	= idStr( outputNamespace.assets ) + "/" + stem + "_trigger_";
	idDict		published;
	idStr		sounds;
	sceneScore_t	   score;
	doorSoundLibrary_t runnerSounds;
	bool			   runnerSoundsLoaded = false;
	idStr			   lightning[ WEATHER_BINDINGS ];
	for ( int i = 1; !levelOnly && i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		if ( ( !mp || academy ) && entities.Equal( *type, "fx_runner" ) ) {
			if ( !ExportRunnerSoundSet( entities, i, assets, root, runnerSounds, runnerSoundsLoaded, published, sounds,
										cues, work, output, owned ) ) {
				return false;
			}
			continue;
		}
		if ( entities.Equal( *type, "target_play_music" ) || entities.Equal( *type, "target_speaker" ) ) {
			bool bound = false;
			for ( int j = 0; j < runners.Num( ); ++j ) {
				if ( runners[ j ].sourceEntity == i && runners[ j ].cockpitSound[ 0 ] ) {
					bound = true;
					break;
				}
			}
			if ( bound ) {
				continue;
			}
		}
		if ( ( !mp || academy ) && entities.Equal( *type, "target_play_music" ) ) {
			if ( !ExportTargetMusic( score, stem, entities, i, mp, assets, root, published, sounds, cues, work, output,
									 owned ) ) {
				return false;
			}
			continue;
		}
		if ( entities.Equal( *type, "target_speaker" ) ) {
			if ( !ExportSpeakerNoise( entities, i, assets, mp, root, published, sounds, cues, work, output, owned ) ) {
				return false;
			}
			continue;
		}
		const bool teleport =
			mp && ( entities.Equal( *type, "trigger_teleport" ) || entities.Equal( *type, "target_teleporter" ) );
		const bool push = mp && entities.Equal( *type, "target_push" );
		const bool hurt = entities.Equal( *type, "trigger_hurt" );
		const entityString_t *healing = mp && academy ? entities.Find( i, "healingclass" ) : NULL;
		const bool repair = healing && healing->length &&
							( entities.Equal( *type, "NPC_Vehicle" ) || entities.Equal( *type, "misc_siege_item" ) ||
							  entities.Equal( *type, "func_breakable" ) || entities.Equal( *type, "emplaced_gun" ) ||
							  entities.Equal( *type, "misc_turret" ) || entities.Equal( *type, "misc_turretG2" ) );
		if ( mp && academy && entities.Equal( *type, "trigger_lightningstrike" ) ) {
			if ( !ExportLightningTrigger( entities, i, assets, root + "strike", lightning, cues, work, output,
										  owned ) ) {
				return false;
			}
			continue;
		}
		if ( !teleport && !push && !hurt && !repair ) {
			continue;
		}
		float flagsValue = 0;
		float damage	 = 0;
		bool  found;
		if ( !repair &&
			 ( !entities.Scalar( i, "spawnflags", flagsValue, found ) || flagsValue < 0 ||
			   flagsValue >= 2147483648.0f || flagsValue != int( flagsValue ) ||
			   !entities.Scalar( i, "dmg", damage, found ) || damage < -2147483648.0f || damage >= 2147483648.0f ) ) {
			return false;
		}
		const int	flags		 = int( flagsValue );
		const char *keys[ 3 ]	 = { };
		const char *samples[ 3 ] = { };
		char		noise[ 512 ];
		if ( repair ) {
			if ( !entities.CopyAssetPath( i, "healingsound", noise, sizeof( noise ) ) ) {
				return false;
			}
			if ( !*noise ) {
				continue;
			}
			keys[ 0 ]	 = "snd_healing";
			samples[ 0 ] = noise;
		} else if ( teleport ) {
			keys[ 0 ]	 = "snd_telein";
			samples[ 0 ] = "sound/player/telein.wav";
			keys[ 1 ]	 = "snd_teleout";
			samples[ 1 ] = "sound/player/teleout.wav";
		} else if ( push && ( flags & 1 ) ) {
			keys[ 0 ]	 = "snd_push";
			samples[ 0 ] = "sound/weapons/force/jump.wav";
		} else if ( hurt ) {
			if ( !( flags & 4 ) && ( !mp || ( !academy && int( damage ) != -1 ) ) ) {
				if ( !mp && !RunnerText( entities, i, "noise", noise, sizeof( noise ) ) ) {
					return false;
				}
				keys[ 0 ]	 = "snd_hurt";
				samples[ 0 ] = mp ? "sound/weapons/force/speed.wav" : *noise ? noise : "sound/world/electro";
			}
			if ( !mp && ( flags & 32 ) ) {
				keys[ 1 ] = "snd_falling";
				samples[ 1 ] =
					academy ? "sound/chars/jaden_male/misc/falling1.mp3" : "sound/chars/kyle/misc/falling1.mp3";
				if ( academy ) {
					keys[ 2 ]	 = "snd_falling_female";
					samples[ 2 ] = "sound/chars/jaden_fmle/misc/falling1.mp3";
				}
			}
		}
		for ( int j = 0; j < 3; ++j ) {
			if ( !samples[ j ] ) {
				continue;
			}
			if ( !published.FindKey( samples[ j ] ) ) {
				assetReference_t source;
				if ( !ResolveIcarusSound( assets, samples[ j ], source ) ) {
					common->Warning( "jkxQ3Convert: unavailable trigger sound '%s' in %s", samples[ j ], stem );
					published.Set( samples[ j ], "" );
					continue;
				}
				const idStr name = root + va( "%d", published.GetNumKeyVals( ) );
				if ( !TurretSound( assets, name, samples[ j ], false, sounds, work, output, owned ) ) {
					return false;
				}
				published.Set( samples[ j ], "sound/" + name );
			}
			const char *shader = published.GetString( samples[ j ] );
			if ( !*shader ) {
				continue;
			}
			mapVolumeCue_t cue = { };
			if ( cues.Num( ) >= 16384 || strlen( shader ) >= sizeof( cue.shader ) ) {
				return false;
			}
			cue.sourceEntity = i;
			cue.key			 = keys[ j ];
			idStr::Copynz( cue.shader, shader, sizeof( cue.shader ) );
			cues.Append( cue );
		}
	}
	// Append worldspawn last so existing trigger sample numbers stay stable.
	if ( mp && !ExportTeleportMedia( assets, stem, published, sounds, cues, work, output, owned ) ) {
		return false;
	}
	if ( mp && academy && !ExportSiegeSupport( assets, root, sounds, cues, work, output, owned ) ) {
		return false;
	}
	if ( entities.Count( ) && !ExportTargetMusic( score, stem, entities, 0, mp, assets, root, published, sounds, cues,
												  work, output, owned ) ) {
		return false;
	}
	if ( !levelOnly && ( !mp || academy ) && !ExportAmbientSounds( entities, assets, root, sounds, cues, work, output, owned ) ) {
		return false;
	}
	if ( !score.definitions.IsEmpty( ) &&
		 !PublishSceneMedia( idStr( "def/" ) + outputNamespace.assets + "_" + stem + "_score.def",
							 score.definitions.c_str( ), score.definitions.Length( ), output, owned ) ) {
		return false;
	}
	const idStr path = idStr( "sound/" ) + outputNamespace.assets + "_" + stem + "_triggers.sndshd";
	return sounds.IsEmpty( ) || PublishSceneMedia( path, sounds.c_str( ), sounds.Length( ), output, owned );
}
