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
	if ( !RunnerText( entities, i, count ? "paintarget" : "noise", noise, sizeof( noise ) ) ) {
		return false;
	}
	if ( !*noise ) {
		common->Warning( "jkxQ3Convert: target_speaker %d lacks a sample", i );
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
		member.BackSlashesToSlashes( );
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

// Bind only real samples present in the selected title. Both retail SP
// defaults name sound/world/electro, which neither game's archives ship.
static bool ExportVolumeSounds( const entityView_t &entities, assetSet_t &assets, const char *stem, bool mp,
								idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const bool	academy = outputNamespace.academy;
	const idStr root	= idStr( outputNamespace.assets ) + "/" + stem + "_trigger_";
	idDict		published;
	idStr		sounds;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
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
	const idStr path = idStr( "sound/" ) + outputNamespace.assets + "_" + stem + "_triggers.sndshd";
	return sounds.IsEmpty( ) || PublishSceneMedia( path, sounds.c_str( ), sounds.Length( ), output, owned );
}
