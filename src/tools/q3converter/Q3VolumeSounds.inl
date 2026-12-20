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
		const char *voice = SpeakerVoice( noise, outputNamespace.academy );
		if ( !voice ) {
			common->Warning( "jkxQ3Convert: unsupported custom speaker %d '%s'", i, noise );
			return true;
		}
		if ( cues.Num( ) >= 16384 ) {
			return false;
		}
		mapVolumeCue_t cue = { };
		cue.sourceEntity   = i;
		cue.key			   = "speaker_voice";
		idStr::Copynz( cue.shader, voice, sizeof( cue.shader ) );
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
			const idStr sample = shader + ".wav";
			if ( !ExportResolvedSound( assets, source, sample, 16u * 1024u * 1024u, &output, &work ) ) {
				return false;
			}
			owned.Append( sample );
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

static bool TargetScoreMember( assetSet_t &assets, const char *profile, idStr &member, uint64_t &work );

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

static bool ExportTargetMusic( const entityView_t &entities, int i, bool mp, assetSet_t &assets, const idStr &root,
							   idDict &published, idStr &sounds, idList<mapVolumeCue_t> &cues, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	char music[ 512 ];
	if ( !RunnerText( entities, i, "music", music, sizeof( music ) ) ) {
		return false;
	}
	const targetMusicTracks_t tracks = ParseTargetMusic( music );
	if ( !tracks.intro[ 0 ] ) {
		return true;
	}
	idStr					  track	 = tracks.intro;
	track.BackSlashesToSlashes( );
	track.ToLower( );
	const bool	dynamic = track.Icmpn( "music/", 6 ) != 0;
	const idStr key		= idStr( "score:" ) + music;
	if ( !published.FindKey( key ) ) {
		idStr member = track;
		if ( dynamic && !TargetScoreMember( assets, tracks.intro, member, work ) ) {
			common->Warning( "jkxQ3Convert: unresolved music profile '%s' at %d", music, i );
			return true;
		}
		assetReference_t source;
		if ( !FindTargetMusic( assets, member, source ) ) {
			common->Warning( "jkxQ3Convert: missing target music '%s' at %d", music, i );
			return true;
		}
		const idStr shader = "sound/" + root + va( "music_%d", published.GetNumKeyVals( ) );
		idStr		leadin;
		// Original Outcast SP passed the intro twice. OpenJK uses Academy's
		// second file when present and repeats the intro for a missing loop.
		// A dynamic set owns its own transitions and ignores the second token.
		if ( !dynamic && tracks.loop[ 0 ] ) {
			assetReference_t loop;
			if ( FindTargetMusic( assets, tracks.loop, loop ) && idStr::Icmp( source.name, loop.name ) ) {
				const idStr intro = shader + "_intro.wav";
				if ( !ExportResolvedSound( assets, source, intro, 16u * 1024u * 1024u, &output, &work ) ) {
					return false;
				}
				owned.Append( intro );
				leadin = "leadin " + intro + "\n";
				source = loop;
			}
		}
		const idStr sample = shader + ".wav";
		if ( !ExportResolvedSound( assets, source, sample, 16u * 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		owned.Append( sample );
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
	if ( binding.profile ) {
		if ( cues.Num( ) >= 16384 ) {
			return false;
		}
		cue.key = "music_profile";
		idStr::Copynz( cue.shader, tracks.intro, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}

// Both campaigns and Academy MP play a bmodelSet. A null channel is deliberate:
// the stock torches supply only BMS_MID and never make a start/stop sound.
static bool ExportRunnerSoundSet( const entityView_t &entities, int i, assetSet_t &assets, const idStr &root, bool mp,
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
			 !library.Open( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ), !mp ) ) {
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

// Bind only real samples present in the selected title. Both retail SP
// defaults name sound/world/electro, which neither game's archives ship.
static bool ExportVolumeSounds( const entityView_t &entities, assetSet_t &assets, const char *stem, bool mp,
								idList<mapVolumeCue_t> &cues, const idList<mapScriptRunner_t> &runners, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	const bool	academy = outputNamespace.academy;
	const idStr root	= idStr( outputNamespace.assets ) + "/" + stem + "_trigger_";
	idDict		published;
	idStr		sounds;
	doorSoundLibrary_t runnerSounds;
	bool			   runnerSoundsLoaded = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		if ( ( !mp || academy ) && entities.Equal( *type, "fx_runner" ) ) {
			if ( !ExportRunnerSoundSet( entities, i, assets, root, mp, runnerSounds, runnerSoundsLoaded, published,
										sounds, cues, work, output, owned ) ) {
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
			if ( !ExportTargetMusic( entities, i, mp, assets, root, published, sounds, cues, work, output, owned ) ) {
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
		if ( mp && academy && entities.Equal( *type, "trigger_lightningstrike" ) ) {
			common->Warning( "jkxQ3Convert: trigger_lightningstrike %d requires an authored lightningfx binding", i );
		}
		if ( !teleport && !push && !hurt ) {
			continue;
		}
		float flagsValue = 0;
		float damage	 = 0;
		bool  found;
		if ( !entities.Scalar( i, "spawnflags", flagsValue, found ) || flagsValue < 0 || flagsValue >= 2147483648.0f ||
			 flagsValue != int( flagsValue ) || !entities.Scalar( i, "dmg", damage, found ) ||
			 damage < -2147483648.0f || damage >= 2147483648.0f ) {
			return false;
		}
		const int	flags		 = int( flagsValue );
		const char *keys[ 3 ]	 = { };
		const char *samples[ 3 ] = { };
		char		noise[ 512 ];
		if ( teleport ) {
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
	if ( entities.Count( ) && entities.Find( 0, "music" ) &&
		 !ExportTargetMusic( entities, 0, mp, assets, root, published, sounds, cues, work, output, owned ) ) {
		return false;
	}
	if ( ( !mp || academy ) && !ExportAmbientSounds( entities, assets, root, sounds, cues, work, output, owned ) ) {
		return false;
	}
	const idStr path = idStr( "sound/" ) + outputNamespace.assets + "_" + stem + "_triggers.sndshd";
	return sounds.IsEmpty( ) || PublishSceneMedia( path, sounds.c_str( ), sounds.Length( ), output, owned );
}
