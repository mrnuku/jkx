// Catalog only the graphs referenced by arena fx_runner entities. An
// unsupported declaration can still own targets or deal radius damage.
static bool ExportRunnerMedia( const entityView_t &entities, assetSet_t &assets, const char *stem,
							   idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	enum graph_t {
		PARTICLES,
		TRACE_BEAM,
		DOME,
		SHIELD,
		EXPLOSION,
		ION
	};

	struct entry_t {
		const char *path;
		graph_t		graph;
		bool		outcast;
		bool		academy;
	};

	static const entry_t graphs[]			= { { "env/small_fire", PARTICLES, true, true },
												{ "large_steam", PARTICLES, true, false },
												{ "pressurized_steam", PARTICLES, true, false },
												{ "mp/laser", TRACE_BEAM, true, false },
												{ "env/small_fire_LOD", PARTICLES, false, true },
												{ "env/small_fire_red", PARTICLES, false, true },
												{ "env/small_fire_green", PARTICLES, false, true },
												{ "env/small_fire_blue", PARTICLES, false, true },
												{ "chunks/dustFall", PARTICLES, false, true },
												{ "mp/crystalbeamred", TRACE_BEAM, false, true },
												{ "env/dome", DOME, false, true },
												{ "env/red_cyc", SHIELD, false, true },
												{ "explosions/explosion2", EXPLOSION, false, true },
												{ "env/ion_cannon", ION, false, true } };
	const int			 total				= sizeof( graphs ) / sizeof( graphs[ 0 ] );
	int					 published[ total ] = { };
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "fx_runner" ) ) {
			continue;
		}
		char file[ 512 ];
		if ( !entities.CopyAssetPath( i, "fxFile", file, sizeof( file ) ) ) {
			return false;
		}
		idStr path = file + ( idStr::Icmpn( file, "effects/", 8 ) == 0 ? 8 : 0 );
		if ( path.Length( ) >= 4 && !path.Right( 4 ).Icmp( ".efx" ) ) {
			path.StripFileExtension( );
		}
		int index = 0;
		for ( ; index < total; ++index ) {
			const entry_t &candidate = graphs[ index ];
			if ( ( outputNamespace.academy ? candidate.academy : candidate.outcast ) && !path.Icmp( candidate.path ) ) {
				break;
			}
		}
		if ( index == total ) {
			common->Warning( "jkxQ3Convert: %s runner %d has %s fxFile '%s'", stem, i,
							 *file ? "unsupported" : "missing", file );
			continue;
		}
		const entry_t &entry   = graphs[ index ];
		const idStr	   root	   = idStr( outputNamespace.assets ) + "/" + stem + va( "_runner_%d", index );
		int			  &choices = published[ index ];
		if ( !choices ) {
			choices = 1;
			bool ok = false;
			switch ( entry.graph ) {
				case PARTICLES:
					ok = ExportRunnerParticles( assets, root, idStr( "effects/" ) + entry.path + ".efx", choices, work,
												output, owned );
					break;
				case TRACE_BEAM:
					ok = ExportRunnerBeam( assets, root, work, output, owned );
					break;
				case DOME:
				case SHIELD:
					choices = entry.graph == SHIELD ? 4 : 1;
					ok		= ExportRunnerSky( assets, root, entry.graph == DOME, work, output, owned );
					break;
				case EXPLOSION:
				case ION:
					ok = ExportRunnerExplosion( assets, root, entry.graph == ION, work, output, owned );
					break;
			}
			if ( !ok ) {
				common->Warning( "jkxQ3Convert: %s runner %d failed to convert '%s'", stem, i, file );
				return false;
			}
		}
		mapVolumeCue_t cue	 = { };
		const idStr	   name	 = "effects/" + root;
		const bool	   trace = entry.graph == TRACE_BEAM;
		if ( cues.Num( ) + 1 + ( choices > 1 ) + trace > 16384 || name.Length( ) >= int( sizeof( cue.shader ) ) ) {
			return false;
		}
		cue.sourceEntity = i;
		cue.key			 = "fx_runner";
		idStr::Copynz( cue.shader, name, sizeof( cue.shader ) );
		cues.Append( cue );
		if ( choices > 1 || trace ) {
			cue.key = trace ? "fx_trace" : "fx_choices";
			idStr::snPrintf( cue.shader, sizeof( cue.shader ), "%d", choices );
			cues.Append( cue );
		}
	}
	return true;
}
