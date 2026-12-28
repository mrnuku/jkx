// Copyright (C) 2026 JKX
static bool LinkMapLoops( assetSet_t &assets, const char *scene, campaignRunners_t &campaign, uint64_t &work ) {
	idList<idStr> samples;
	if ( !CollectIcarusLoops( campaign.behaviorSources, samples, work ) ) {
		return false;
	}
	campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
	for ( int i = 0; i < samples.Num( ); ++i ) {
		char			 sample[ 512 ], cue[ 128 ];
		assetReference_t reference;
		if ( !archiveView_t::Normalize( samples[ i ], sample ) || campaign.behaviorPrograms.FindKey( sample ) ||
			 !ResolveIcarusSound( assets, sample, reference ) ) {
			// A reused parm may hold an unrelated name. Q3_SetLoopSound
			// warns and preserves the current loop only if that value runs.
			continue;
		}
		if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_LOOP, false, cue, true ) ) {
			return false;
		}
		campaign.behaviorPrograms.Set( sample, cue );
	}
	return true;
}

// ICARUS can set a callback from a different runner's variable or from
// initial entity parms. Probe only the effective PK3 entry. A reused slot
// can also carry dialogue or target names with no corresponding program.
static bool LinkMapBehaviors( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool arena,
							  campaignRunners_t &campaign, uint64_t &work ) {
	icarusBehaviorSources_t &sources = campaign.behaviorSources;
	if ( !sources.Dynamic( ) ) {
		return true;
	}
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) || entities.Diagnostic( ).references > work ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	if ( !CollectBehaviorParameters( entities, sources.values, work ) ) {
		return false;
	}
	campaignRunContext_t context = { assets, work, NULL, arena };
	idDict				 visited;
	char				 path[ 512 ];
	int					 index = 0;
	while ( NextBehaviorProgram( sources, path, work ) ) {
		if ( !*path ) {
			return LinkMapLoops( assets, scene, campaign, work );
		}
		if ( campaign.behaviorPrograms.FindKey( path ) || visited.FindKey( path ) ) {
			continue;
		}
		visited.Set( path, "1" );
		assetReference_t reference;
		if ( !assets.Find( path, reference ) ) {
			continue;
		}
		// A real program must pass the same strict translation and arena
		// checks as an authored callback. No synthetic map entity is needed.
		if ( index >= RUNNER_LIMIT ) {
			return false;
		}
		mapScriptRunner_t callback = { };
		callback.sourceEntity	   = index++;
		idStr::Copynz( callback.sourceScript, path, sizeof( callback.sourceScript ) );
		if ( !LinkCampaignRunner( context, campaign, scene, callback, "behavior" ) ||
			 !LinkCampaignSkips( assets, work, campaign, scene ) ) {
			return false;
		}
	}
	return false;
}
