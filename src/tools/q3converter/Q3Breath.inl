// Copyright (C) 2026 JKX
static const char campaignBreathRoot[] = "jk3/misc";

static const char *BreathSuffix( bool bubbles, bool campaign ) {
	if ( campaign ) {
		return bubbles ? "/waterbreath" : "/breath";
	}
	return bubbles ? "_waterbreath" : "_breath";
}

// CG_BreathPuffs attaches both effects to the face. The emission point
// follows the joint, but each released particle travels in world space.
static bool ExportBreath( assetSet_t &assets, const idStr &root, idStr *names, bool water, idStr &materials,
						  uint64_t &work, uint64_t &output, idList<idStr> &owned, bool campaign ) {
	for ( int i = WEATHER_BREATH; i <= ( water ? WEATHER_WATERBREATH : WEATHER_BREATH ); ++i ) {
		const bool	  bubbles = i == WEATHER_WATERBREATH;
		const char	 *member  = bubbles ? "effects/misc/waterbreath.efx" : "effects/misc/breath.efx";
		const char	 *suffix  = BreathSuffix( bubbles, campaign );
		runnerStage_t  stages[ 1 ];
		runnerStage_t &stage = stages[ 0 ];
		int			   count;
		// The two bubble references are the same TGA with and without its suffix.
		if ( !ReadRunnerGraph( assets, member, stages, count, work, false, false, true ) || count != 1 || stage.light ||
			 stage.sound || stage.line || !stage.cheapOrigin || !stage.absoluteVelocity || !stage.absoluteAccel ||
			 stage.refCount != ( bubbles ? 2 : 1 ) ||
			 stage.refs[ 0 ].Icmp( bubbles ? "gfx/effects/bubble" : "gfx/misc/steam3" ) ||
			 ( bubbles && stage.refs[ 1 ].Icmp( "gfx/effects/bubble.tga" ) ) ) {
			common->Warning( "jkxQ3Convert: unsupported breath effect '%s'", member );
			return false;
		}
		if ( !PanelImage( assets, root, suffix, bubbles ? "gfx/effects/bubble.tga" : "gfx/misc/steam3.jpg",
						  bubbles ? "blend" : "add", "vertexColor", materials, work, output, owned ) ) {
			return false;
		}
		names[ i ] = "effects/" + root + suffix;
		idStr fx   = "effect " + names[ i ] + "\n{\nsize 32\n";
		stage.bolted = true;
		// BreathPuffs has already checked the dispatch distance. A queued
		// puff must not be culled again after the viewer moves.
		stage.cull = 0;
		RunnerParticle( fx, stage, 0, root + suffix, false );
		fx += "}\n";
		if ( !PublishSceneMedia( names[ i ] + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
	}
	return true;
}

#ifdef JKX_SETUP
static bool ExportCampaignBreath( assetSet_t &assets, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idStr		names[ WEATHER_BINDINGS ];
	idStr		materials;
	const idStr root = campaignBreathRoot;
	return ExportBreath( assets, root, names, true, materials, work, output, owned, true ) &&
		   PublishSceneMedia( "materials/" + root + "/breath.mtr", materials.c_str( ), materials.Length( ), output,
							  owned );
}
#endif
