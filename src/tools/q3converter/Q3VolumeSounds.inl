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
