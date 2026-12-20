// AS_PlayAmbientSet uses a single name table, even when a trigger picks
// a localSet or bmodelSet. The listener is the source, so no local radius
// or moving object attenuation applies to these sound shaders.
static bool AddAmbientKey( idList<mapVolumeCue_t> &cues, const idStr &key, const char *value ) {
	mapVolumeCue_t cue = { };
	if ( cues.Num( ) >= 16384 || strlen( value ) >= sizeof( cue.shader ) ) {
		return false;
	}
	cue.sourceEntity = 0;
	cue.key			 = key;
	idStr::Copynz( cue.shader, value, sizeof( cue.shader ) );
	cues.Append( cue );
	return true;
}

static bool ExportAmbientSet( const localSoundSet_t &set, assetSet_t &assets, const idStr &root, int index,
							  idStr &sounds, idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	idStr prefix = "ambient_" + set.name + "_";
	prefix.ToLower( );
	if ( set.minimumWait < 0 || set.maximumWait > 600 || set.minimumVolume < 0 || set.maximumVolume > 255 ||
		 !AddAmbientKey( cues, prefix + "count", va( "%d", set.oneShots.Num( ) ) ) ||
		 !AddAmbientKey( cues, prefix + "timeStart", va( "%d", set.minimumWait ) ) ||
		 !AddAmbientKey( cues, prefix + "timeEnd", va( "%d", set.maximumWait ) ) ||
		 !AddAmbientKey( cues, prefix + "volumeStart", va( "%d", set.minimumVolume ) ) ||
		 !AddAmbientKey( cues, prefix + "volumeEnd", va( "%d", set.maximumVolume ) ) ) {
		return false;
	}
	for ( int i = -1; i < set.oneShots.Num( ); ++i ) {
		const bool	 loop	= i < 0;
		const idStr &sample = loop ? set.loop : set.oneShots[ i ];
		if ( sample.IsEmpty( ) ) {
			continue;
		}
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, sample, source ) ) {
			// AS_GetSubWaves counts even silent slots. Dropping one would
			// change the selection odds of every other wave in the bank.
			if ( sample.Right( 5 ).Icmp( "/null" ) ) {
				common->Warning( "jkxQ3Convert: ambient set '%s' lacks '%s'", set.name.c_str( ), sample.c_str( ) );
			}
			continue;
		}
		const idStr suffix = loop ? "loop" : va( "wave%d", i );
		const idStr shader = "sound/" + root + va( "ambient_%d_", index ) + suffix;
		const idStr path   = shader + ".wav";
		if ( !AddAmbientKey( cues, prefix + suffix, shader ) ||
			 !ExportResolvedSound( assets, source, path, 16u * 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		owned.Append( path );
		sounds += shader + "\n{\nglobal\n";
		if ( loop ) {
			sounds += "looping\n";
		}
		sounds += path + "\n}\n";
	}
	return true;
}

static bool ExportAmbientSounds( const entityView_t &entities, assetSet_t &assets, const idStr &root, idStr &sounds,
								 idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
								 idList<idStr> &owned ) {
	idList<localSoundSet_t> sets;
	idDict					requested;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		if ( !HasAmbientSet( entities, i ) ) {
			continue;
		}
		const entityString_t *type = entities.Find( i, "classname" );
		if ( i && ( !type ||
					( !entities.Equal( *type, "trigger_multiple" ) && !entities.Equal( *type, "trigger_once" ) ) ) ) {
			continue;
		}
		char name[ 64 ];
		if ( !RunnerText( entities, i, "soundSet", name, sizeof( name ) ) ||
			 !idGameDirPolicy::IsPortableSegment( name ) ) {
			return false;
		}
		if ( !i && !AddAmbientKey( cues, "ambient_default", name ) ) {
			return false;
		}
		if ( requested.FindKey( name ) ) {
			continue;
		}
		if ( !requested.GetNumKeyVals( ) && !ReadAmbientSoundSets( assets, sets, false, work ) ) {
			common->Warning( "jkxQ3Convert: cannot read ambient sets for '%s'", name );
			return false;
		}
		if ( requested.GetNumKeyVals( ) >= 512 || uint64_t( sets.Num( ) ) > work ) {
			return false;
		}
		work -= uint64_t( sets.Num( ) );
		requested.SetBool( name, true );
		int match = -1;
		for ( int j = 0; j < sets.Num( ); ++j ) {
			// AS_ParseFile visits general, local, then bmodel. AddSet replaces
			// the previous pointer for each later definition of the same name.
			if ( !sets[ j ].name.Icmp( name ) && ( match < 0 || sets[ j ].bank >= sets[ match ].bank ) ) {
				match = j;
			}
		}
		if ( match < 0 ) {
			common->Warning( "jkxQ3Convert: unresolved ambient set '%s' on entity %d", name, i );
			continue;
		}
		if ( !ExportAmbientSet( sets[ match ], assets, root, match, sounds, cues, work, output, owned ) ) {
			return false;
		}
	}
	return true;
}
