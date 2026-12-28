// Copyright (C) 2026 JKX
static bool LinkCampaignRunner( campaignRunContext_t &context, campaignRunners_t &campaign, const char *scene,
								const mapScriptRunner_t &runner, const char *role );

static bool ReadStationSounds( campaignSoundContext_t &sounds, mapScriptRunner_t &runner, bool multiplayer,
							   bool floor ) {
	const bool	shield	= runner.floorStation == MAP_FLOOR_STATION_SHIELD;
	const bool	health	= runner.floorStation == MAP_FLOOR_STATION_HEALTH;
	const bool	academy = outputNamespace.academy;
	const char *run		= shield ? "sound/interface/shieldcon_run" : "sound/interface/ammocon_run";
	const char *done	= shield ? "sound/interface/shieldcon_done" : "sound/interface/ammocon_done";
	const char *empty	= shield ? "sound/interface/shieldcon_empty" : "sound/interface/ammocon_empty";
	if ( multiplayer ) {
		if ( !floor && !shield ) {
			// The original ammo model loops the shield pickup, unlike the floor unit.
			run	  = health ? "sound/player/pickuphealth" : "sound/player/pickupshield";
			done  = health && academy ? "sound/interface/shieldcon_done" : NULL;
			empty = NULL;
		} else if ( !academy ) {
			// Outcast plays shieldcon_done on depletion.
			empty = NULL;
		} else if ( !floor ) {
			// Academy's shield model does not initialize genericValue7.
			done = NULL;
		}
	}
	// Reuse the runner's three cue slots for run, done and empty. Only
	// the run shader must loop until the server stops the charging sound.
	return CollectCampaignAudio( sounds, run, ICARUS_SOUND_ATTENUATED, false, runner.doorSounds[ 0 ], true ) &&
		   ( !done || CollectCampaignSound( done, 0, ICARUS_SOUND_ATTENUATED, runner.doorSounds[ 1 ], &sounds ) ) &&
		   ( !empty || CollectCampaignSound( empty, 0, ICARUS_SOUND_ATTENUATED, runner.doorSounds[ 2 ], &sounds ) );
}

static bool ReadStations( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool multiplayer,
						  campaignRunners_t &campaign, uint64_t &work ) {
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<int> assigned;
	assigned.SetNum( entities.Count( ) );
	for ( int i = 0; i < assigned.Num( ); ++i ) {
		assigned[ i ] = 0;
	}
	for ( int j = 0; j < campaign.entries.Num( ); ++j ) {
		const int i = campaign.entries[ j ].sourceEntity;
		if ( i > 0 && i < assigned.Num( ) ) {
			assigned[ i ] = 1;
		}
	}
	campaignSoundContext_t sounds  = { assets, scene, campaign.sounds };
	const bool			   academy = outputNamespace.academy;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		// PrepareCampaignRunners already owns the original Outcast floor stations.
		if ( !type || assigned[ i ] ) {
			continue;
		}
		const bool shieldFloor = entities.Equal( *type, "misc_shield_floor_unit" );
		const bool ammoFloor   = ( !multiplayer || academy ) && entities.Equal( *type, "misc_ammo_floor_unit" );
		const bool shield	   = shieldFloor || entities.Equal( *type, "misc_model_shield_power_converter" );
		const bool ammo		   = ammoFloor || entities.Equal( *type, "misc_model_ammo_power_converter" );
		const bool health	   = multiplayer && entities.Equal( *type, "misc_model_health_power_converter" );
		if ( !shield && !ammo && !health ) {
			continue;
		}
		const bool		  floor	 = shieldFloor || ammoFloor;
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = i;
		runner.floorStation		 = shield ? MAP_FLOOR_STATION_SHIELD
								   : ammo ? MAP_FLOOR_STATION_AMMO
										  : MAP_FLOOR_STATION_HEALTH;
		char model[ 512 ];
		bool found;
		if ( campaign.entries.Num( ) >= 4096 ||
			 !entities.CopyString( *type, runner.sourceModelClass, sizeof( runner.sourceModelClass ) ) ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ||
			 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
			 !ArenaBrushInt( entities, i, "spawnflags", runner.floorStationFlags ) ||
			 !RunnerText( entities, i, "model", model, sizeof( model ) ) ||
			 !entities.Vector( i, "origin", runner.origin, found ) || !found ) {
			return false;
		}
		const char *preset = model[ 0 ] == '/' ? model + 1 : model;
		if ( !multiplayer || ( floor && !preset[ 0 ] ) ) {
			preset = shieldFloor ? "models/items/a_shield_converter.md3"
					 : ammoFloor ? "models/items/a_pwr_converter.md3"
					 : shield	 ? "models/items/psd_big.md3"
								 : "models/items/power_converter.md3";
		}
		if ( preset[ 0 ] ) {
			assetReference_t ref;
			if ( !ReadPlacedModel( entities, i, false, 1, runner, preset ) ||
				 !assets.Find( runner.placedSource, ref ) ) {
				common->Warning( "jkxQ3Convert: invalid station model %s on entity %d", preset, i );
				return false;
			}
			runner.placedScenery = academy;
		} else if ( !entities.Vector( i, "angles", runner.placedAngles, found ) ||
					( !found && !entities.Scalar( i, "angle", runner.placedAngles[ 1 ], found ) ) ) {
			return false;
		}
		if ( floor || multiplayer ) {
			for ( int end = 0; end < 2; ++end ) {
				float *bounds = runner.placedBounds[ end ];
				bounds[ 0 ]	  = end ? 16 : -16;
				bounds[ 1 ]	  = bounds[ 0 ];
				bounds[ 2 ]	  = floor ? ( end ? ( multiplayer ? 40 : 32 ) : 0 ) : bounds[ 0 ];
			}
		}
		if ( !ReadStationSounds( sounds, runner, multiplayer, floor ) ) {
			common->Warning( "jkxQ3Convert: missing station audio for entity %d", i );
			return false;
		}
		if ( !multiplayer ) {
			runner.excludedSkills = ( runner.floorStationFlags >> 8 ) & 7;
			if ( entities.Find( i, "usescript" ) ) {
				char callback[ 512 ];
				if ( !RunnerText( entities, i, "usescript", callback, sizeof( callback ) ) ) {
					return false;
				}
				if ( academy && CanonicalIcarusPath( callback, runner.sourceScript ) ) {
					campaignRunContext_t context = { assets, work, NULL };
					if ( LinkCampaignRunner( context, campaign, scene, runner, NULL ) ) {
						continue;
					}
				}
				runner.sourceScript[ 0 ] = '\0';
				common->Warning( "jkxQ3Convert: unresolved station callback %s on entity %d", callback, i );
			}
		}
		campaign.entries.Append( runner );
	}
	return true;
}
