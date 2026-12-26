static const char campaignBreathRoot[] = "jk3/misc";

static const char *BreathSuffix( bool bubbles, bool campaign ) {
	if ( campaign ) {
		return bubbles ? "/waterbreath" : "/breath";
	}
	return bubbles ? "_waterbreath" : "_breath";
}

// The two Academy CG_BreathPuffs templates use world-space velocity and
// acceleration. BSE accelerates along the sampled velocity, so use a timed
// offset with an envelope of t*t/2 to keep the authored acceleration axes.
static bool ExportBreath( assetSet_t &assets, const idStr &root, idStr *names, bool water, idStr &materials,
						  uint64_t &work, uint64_t &output, idList<idStr> &owned, bool campaign ) {
	idStr table = root + "_breath";
	table.Replace( "/", "_" );
	for ( int i = 0; i < 2; ++i ) {
		materials += "table " + table + ( i ? "_wave" : "_motion" ) + " { clamp { ";
		for ( int sample = 0; sample <= 128; ++sample ) {
			const float t = sample / 128.0f;
			// Raven's wave weights the initial alpha. BSE weights the end.
			const float value = i ? 1.0f - idMath::Cos( 2 * idMath::PI * t ) : 0.5f * t * t;
			materials += va( "%s%.7g", sample ? ", " : "", value );
		}
		materials += " } }\n";
	}
	for ( int i = WEATHER_BREATH; i <= ( water ? WEATHER_WATERBREATH : WEATHER_BREATH ); ++i ) {
		const bool	  bubbles = i == WEATHER_WATERBREATH;
		const char	 *member  = bubbles ? "effects/misc/waterbreath.efx" : "effects/misc/breath.efx";
		const char	 *suffix  = BreathSuffix( bubbles, campaign );
		idList<idStr> shaders;
		idList<idStr> samples;
		// The two bubble references are the same TGA with and without its suffix.
		if ( !PanelEffectMedia( assets, member, shaders, samples, work ) || samples.Num( ) ||
			 shaders.Num( ) != ( bubbles ? 2 : 1 ) ||
			 shaders[ 0 ].Icmp( bubbles ? "gfx/effects/bubble" : "gfx/misc/steam3" ) ||
			 ( bubbles && shaders[ 1 ].Icmp( "gfx/effects/bubble.tga" ) ) ) {
			common->Warning( "jkxQ3Convert: unsupported breath effect '%s'", member );
			return false;
		}
		if ( !PanelImage( assets, root, suffix, bubbles ? "gfx/effects/bubble.tga" : "gfx/misc/steam3.jpg",
						  bubbles ? "blend" : "add", "vertexColor", materials, work, output, owned ) ) {
			return false;
		}
		names[ i ] = "effects/" + root + suffix;
		idStr fx   = "effect " + names[ i ] + "\n{\nsize 32\n";
		if ( bubbles ) {
			fx += "spawner \"bubbles\" { count 5,7 start 0,0.5\nsprite { duration 0.8,1 material \"" + root + suffix +
				  "\"\nstart { position { point 0,0.05,0 } velocity { box -1.5,-1.5,0,1.5,1.5,0 } "
				  "tint { point 0.6157,0.8745,1 } size { line 0.3,0.3,0.6,0.6 } }\n"
				  "motion { offset { envelope " +
				  table +
				  "_motion rate 1,1,1 } }\n"
				  "end { offset { box 0,3,2,0,4,5 } }\n}\n}\n";
		} else {
			// EVEN_DISTRIBUTION divides the 300 ms delay by the count and
			// truncates each start independently, including the first at 0.
			// UpdateRotation scales degrees by 0.01 per millisecond, so
			// the authored +/-5 yields +/-50 degrees over this one-second puff.
			for ( int part = 0; part < 8; ++part ) {
				const float delay = ( part * 300 / 8 ) * 0.001f;
				fx += va( "spawner \"puff%d\" { count 1,1 start %g,%g\n", part, delay, delay );
				fx += "sprite { duration 1,1 blend add material \"" + root + suffix +
					  "\"\nstart { position { box 0,0,0,0,0.05,0 } velocity { box -3,-3,-1,3,3,2 } "
					  "rotate { box 0,1 } size { line 0.4,0.4,0.7,0.7 } fade { point 0 } }\n"
					  "motion { offset { envelope " +
					  table +
					  "_motion rate 1,1,1 } size { envelope linear } "
					  "fade { envelope " +
					  table +
					  "_wave } rotate { envelope linear } }\n"
					  "end { offset { box 0,3,1,0,5,4 } size { line 2.8,2.8,4,4 } fade { point 0.1 } "
					  "rotate { box -0.13888889,0.13888889 relative } }\n}\n}\n";
			}
		}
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
