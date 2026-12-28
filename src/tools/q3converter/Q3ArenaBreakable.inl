// Copyright (C) 2026 JKX
static bool ArenaBrushInt( const entityView_t &entities, int i, const char *key, int &value ) {
	float scalar = 0;
	bool found;
	if ( !entities.Scalar( i, key, scalar, found ) || ( found && ( scalar < 0 || scalar > 65535 ) ) ) {
		return false;
	}
	value = found ? int( scalar ) : 0;
	return true;
}

static bool LinkBreakableCallbacks( const entityView_t &entities, campaignRunContext_t &context, const char *scene,
									campaignRunners_t &campaign, mapScriptRunner_t &runner );

static bool ReadArenaBreakables( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool multiplayer,
								  campaignRunners_t &campaign, uint64_t &work ) {
	if ( !multiplayer ) {
		return true;
	}
	entityView_t entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
	const bool academy = outputNamespace.academy;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "func_breakable" ) ) {
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity = i;
		runner.breakable = true;
		runner.siegeBrush = true;
		int flags;
		char model[ 32 ];
		bool found;
		if ( campaign.entries.Num( ) >= 4096 || !RunnerText( entities, i, "model", model, sizeof( model ) ) ||
			 model[ 0 ] != '*' || !ModelIndex( model + 1, bsp.RecordCount( LUMP_MODELS ), runner.usableModel ) ||
			 runner.usableModel <= 0 ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ||
			 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
			 !entities.Vector( i, "origin", runner.origin, found ) ||
			 !ArenaBrushInt( entities, i, "spawnflags", flags ) ||
			 !ArenaBrushInt( entities, i, "teamnodmg", runner.teamNoDamage ) ||
			 !ArenaBrushInt( entities, i, "health", runner.breakableHealth ) ||
			 !ArenaBrushInt( entities, i, academy ? "splashDamage" : "dmg", runner.breakableSplashDamage ) ||
			 !ArenaBrushInt( entities, i, academy ? "splashRadius" : "dmgrad", runner.breakableSplashRadius ) ||
			 !entities.Scalar( i, "wait", runner.wait, found ) || runner.wait < -1 || runner.wait > 3600000 ) {
			return false;
		}
		if ( academy ) {
			int showHealth;
			char team[ 128 ];
			float forceVisible = 0;
			if ( !ArenaBrushInt( entities, i, "teamowner", runner.teamOwner ) ||
				 !RunnerText( entities, i, "team", team, sizeof( team ) ) ||
				 !ArenaBrushInt( entities, i, "showhealth", showHealth ) ||
				 !entities.Scalar( i, "delay", runner.delay, found ) || runner.delay < 0 || runner.delay > 3600 ||
				 !RunnerText( entities, i, "paintarget", runner.painTarget, sizeof( runner.painTarget ) ) ||
				 !entities.Scalar( i, "forcevisible", forceVisible, found ) ) {
				return false;
			}
			runner.forceVisible = found && forceVisible != 0;
			// SP_func_breakable uses the old numeric "team" key when no
			// explicit teamnodmg is supplied. G_Damage gates it by Siege.
			if ( !runner.teamNoDamage && team[ 0 ] ) {
				runner.teamNoDamage = atoi( team );
			}
			runner.showHealth = showHealth != 0;
			if ( !runner.breakableHealth && !( flags & 1 ) ) {
				runner.breakableHealth = 10;
			}
			runner.breakableSaberOnly = ( flags & 16 ) != 0;
			runner.breakableHeavy = !runner.breakableSaberOnly && ( flags & 32 ) != 0;
			runner.useNotBreak = ( flags & 64 ) != 0;
			runner.breakableNoExplosion = ( flags & 2048 ) != 0;
			// funcBBrushUse and funcBBrushPain execute on the brush, even
			// without a separate target. Keep the arena command restrictions.
			campaignRunContext_t context = { assets, work, NULL, true };
			if ( !LinkBreakableCallbacks( entities, context, scene, campaign, runner ) ) {
				return false;
			}
		} else {
			if ( !runner.breakableHealth ) {
				runner.breakableHealth = 1;
			}
			char sound[ 256 ];
			if ( !RunnerText( entities, i, "breaksound", sound, sizeof( sound ) ) ) {
				return false;
			}
			const char *sample = entities.Find( i, "breaksound" ) ? sound : "sound/movers/objects/objectBreak.wav";
			if ( sample[ 0 ] && !CollectCampaignSound( sample, 0, ICARUS_SOUND_ATTENUATED, runner.breakableSound, &sounds ) ) {
				return false;
			}
			if ( !runner.breakableSplashRadius ) {
				runner.breakableSplashRadius = 128;
			}
		}
		if ( runner.breakableSplashDamage && runner.breakableSplashRadius &&
			 !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_ATTENUATED,
									runner.triggerSound, &sounds ) ) {
			return false;
		}
		campaign.entries.Append( runner );
	}
	return true;
}
