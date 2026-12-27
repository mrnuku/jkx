#include "Q3RunnerDeath.inl"

// Catalog only the graphs referenced by fx_runner entities. An
// unsupported declaration can still own targets or deal radius damage.
static bool ExportRunnerMedia( const char *base, const entityView_t &entities, assetSet_t &assets, const char *stem,
							   bool multiplayer, const idList<mapScriptRunner_t> &runners, idList<mapVolumeCue_t> &cues,
							   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	enum graph_t {
		PARTICLES,
		SMOKE,
		TRACE_BEAM,
		ELECTRICITY,
		DOME,
		TRACTOR,
		SHIELD,
		EXPLOSION,
		SPARK,
		ION,
		ION_EXPLOSION,
		SHOT_SPRAY,
		CAMPAIGN_EFFECT,
		PROBE_HEAD,
		PROBE_EXPLOSION,
		DROID_EXPLOSION
	};

	struct entry_t {
		const char *path;
		graph_t		graph;
		bool		outcast;
		bool		academy;
		bool		campaignOnly = false;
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
												{ "env/ion_cannon", ION, false, true },
												{ "env/fire_wall", CAMPAIGN_EFFECT, false, true, true },
												{ "env/waterfall_mist", CAMPAIGN_EFFECT, false, true, true },
												{ "env/waterfall_splash", CAMPAIGN_EFFECT, false, true, true },
												{ "env/ion_cannon_explosion", ION_EXPLOSION, true, true, true },
												{ "explosion2", EXPLOSION, true, false, true },
												{ "volumetric/large_steam", PARTICLES, false, true, true },
												{ "volumetric/pressurized_steam", PARTICLES, false, true, true },
												{ "volumetric/steam", PARTICLES, false, true, true },
												{ "volumetric/dust_cloud", PARTICLES, false, true, true },
												{ "volumetric/large_fast_steam2", PARTICLES, false, true, true },
												{ "env/fire", PARTICLES, true, true, true },
												{ "env/mini_flamejet", PARTICLES, true, true, true },
												{ "env/mini_flamejet2", PARTICLES, true, false, true },
												{ "bespin/flamejet", PARTICLES, true, true, true },
												{ "bespin/dust", PARTICLES, true, true, true },
												{ "bespin/small_dust", PARTICLES, true, false, true },
												{ "air_vent_dust", PARTICLES, true, false, true },
												{ "env/water_mist", PARTICLES, true, true, true },
												{ "env/coolant", PARTICLES, true, false, true },
												{ "env/green_shot_spray", SHOT_SPRAY, true, false, true },
												{ "env/red_shot_spray", SHOT_SPRAY, true, false, true },
												{ "env/electricity", ELECTRICITY, true, true },
												{ "smoke", SMOKE, true, false, true },
												{ "volumetric/droid_smoke", SMOKE, false, true, true },
												{ "black_smoke", SMOKE, true, false, true },
												{ "probehead", PROBE_HEAD, true, false },
												{ "chunks/probehead", PROBE_HEAD, false, true },
												{ "cinematics/tiny_tractor_beam", TRACTOR, false, true },
												{ "ships/tractor_beam", TRACTOR, false, true },
												{ "spark", SPARK, true, false },
												{ "sparks/spark", SPARK, false, true },
												{ "sparks/bluesparks_w_sound", SPARK, false, true },
												{ "env/impact_dust", PARTICLES, true, true },
												{ "large_fast_steam2", PARTICLES, true, false },
												{ "volumetric/byss_air", PARTICLES, false, true },
												{ "droidexplosion1", DROID_EXPLOSION, true, false },
												{ "explosions/probeexplosion1", PROBE_EXPLOSION, false, true },
												{ "explosions/droidexplosion1", DROID_EXPLOSION, false, true } };
	const int			 total				= sizeof( graphs ) / sizeof( graphs[ 0 ] );
	int					 published[ total ] = { };
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "fx_runner" ) ||
			 ScriptOwnsRunner( multiplayer, runners.Ptr( ), runners.Num( ), i ) ) {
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
			if ( multiplayer && candidate.campaignOnly ) {
				continue;
			}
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
		idStr		   root	   = idStr( outputNamespace.assets ) + "/" + stem + va( "_runner_%d", index );
		if ( entry.graph == CAMPAIGN_EFFECT ) {
			// ExportAcademyCampaign already owns these three declarations.
			root = idStr( outputNamespace.assets ) + "/" + ( entry.path + 4 );
		}
		int			  &choices = published[ index ];
		if ( !choices ) {
			choices = 1;
			bool ok = false;
			switch ( entry.graph ) {
				case PROBE_HEAD:
					ok = ExportRunnerHead( base, assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case CAMPAIGN_EFFECT:
					ok = true;
					break;
				case ION_EXPLOSION: {
					idStr materials;
					idStr sounds;
					ok = IonExplosionEffect( assets, root, sounds, materials, work, output, owned ) &&
						 PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ),
											output, owned ) &&
						 PublishSceneMedia( RunnerSoundBank( root ), sounds.c_str( ), sounds.Length( ), output, owned );
					break;
				}
				case PARTICLES:
				case SMOKE:
					ok = ExportRunnerParticles( assets, root, idStr( "effects/" ) + entry.path + ".efx", choices, work,
												output, owned, entry.graph == SMOKE, multiplayer );
					break;
				case SHOT_SPRAY:
					ok = ExportRunnerSpray( assets, root, entry.path, choices, work, output, owned );
					break;
				case ELECTRICITY:
					ok = ExportRunnerElectricity( assets, root, multiplayer, work, output, owned );
					break;
				case TRACE_BEAM:
					ok = ExportRunnerBeam( assets, root, work, output, owned );
					break;
				case TRACTOR:
					ok = ExportRunnerTractor( assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case DOME:
				case SHIELD:
					ok		= ExportRunnerSky( assets, root, entry.graph == DOME, work, output, owned );
					break;
				case DROID_EXPLOSION:
					ok = ExportDroidExplosion( assets, root, entry.path, multiplayer, work, output, owned );
					break;
				case PROBE_EXPLOSION:
					ok = ExportAcademyProbeExplosion( base, assets, root, multiplayer, work, output, owned );
					break;
				case SPARK:
				case EXPLOSION:
				case ION:
					ok = ExportRunnerExplosion( assets, root, entry.path, entry.graph == ION, multiplayer, work, output,
												owned );
					break;
			}
			if ( !ok ) {
				common->Warning( "jkxQ3Convert: %s runner %d failed to convert '%s'", stem, i, file );
				return false;
			}
		}
		mapVolumeCue_t cue	 = { };
		const idStr	   name	 = "effects/" + root + ( entry.graph == ION_EXPLOSION ? "_explode" : "" );
		const bool	   trace = entry.graph == TRACE_BEAM || entry.graph == ELECTRICITY;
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
