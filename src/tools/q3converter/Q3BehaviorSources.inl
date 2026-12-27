// ICARUS can set a callback from a different runner's variable or from
// initial entity parms. Probe only the effective PK3 entry. A reused slot
// can also carry dialogue or target names with no corresponding program.
static bool LinkMapBehaviors( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool arena,
							  campaignRunners_t &campaign, uint64_t &work ) {
	icarusBehaviorSources_t &sources = campaign.behaviorSources;
	if ( !sources.getters.Num( ) ) {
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
			return true;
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
