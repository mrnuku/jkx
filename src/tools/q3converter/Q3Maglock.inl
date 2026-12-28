// Copyright (C) 2026 JKX
// BindMaglock verified the retail explosion graph. Boom uses the existing
// snd_break channel, so this effect contains visual stages only.
static bool ExportMaglockExplosion( flybyMedia_t &media ) {
	static const char *const images[][ 2 ] = {
		{ "_cloud1", "gfx/misc/exp02_2.jpg" }, { "_cloud2", "gfx/misc/exp02_3.jpg" },
		{ "_cloud3", "gfx/effects/fire.jpg" }, { "_spark1", "gfx/misc/spark.jpg" },
		{ "_spark2", "gfx/misc/spark2.jpg" },  { "_steam", "gfx/misc/steam.jpg" } };
	for ( const char *const( &image )[ 2 ] : images ) {
		if ( !media.Image( image[ 0 ], image[ 1 ] ) ) {
			return false;
		}
	}
	if ( !media.Image( "_smoke", "gfx/effects/black_smoke.tga", true ) ) {
		return false;
	}

	const idStr &root = media.root;
	// Raven averages LINEAR and NONLINEAR at the 50 percent alpha bias.
	const idStr fade = root + "_cloudFade";
	media.materials += "table " + fade + " { clamp { 0, 0.25, 1 } }\n";
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + "\n{\nsize 512\n";
	// Each BSE spawner has one material. Distribute the six to eight
	// cloud sprites and four to eight short streaks over the authored set.
	for ( int i = 1; i <= 3; ++i ) {
		fx += va( "spawner \"cloud%d\" { count 2,%d\nsprite { duration 0.5,1 blend add material \"%s_cloud%d\"\n"
				  "start { position { box 0,-10,-10,10,10,10 } velocity { box 10,-10,-10,25,10,10 } "
				  "rotate { box 0,1 } tint { line 1,1,1,1,0.5,0.5 } size { line 5,5,10,10 } fade { line 0.8,1 } }\n"
				  "motion { size { envelope linear } fade { envelope \"%s\" } }\n"
				  "end { size { line 15,15,30,30 } fade { point 0 } }\n}\n}\n",
				  i, i == 3 ? 2 : 3, root.c_str( ), i, fade.c_str( ) );
	}
	fx += "spawner \"lingering\" { count 6,6 start 0.05,0.3\nsprite { duration 1.5,3 gravity -0.03125,-0.00375 "
		  "material \"" +
		  root +
		  "_smoke\"\nstart { position { box 0,-10,-10,10,10,10 } velocity { box 0,-10,-10,10,10,10 } "
		  "acceleration { box -2,-2,-2,2,2,2 } rotate { box 0,1 } size { line 3,3,10,10 } "
		  "tint { line 0.7529,0.7529,0.7529,0.6275,0.6275,0.6431 } fade { point 1 } }\n"
		  "motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 10,10,30,30 } tint { line 0.502,0.502,0.502,0,0,0 } fade { point 0 } }\n}\n}\n";
	for ( int i = 1; i <= 2; ++i ) {
		fx += va( "spawner \"streak%d\" { count 2,4\nline { duration 0.1,0.2 blend add material \"%s_spark%d\"\n"
				  "start { length { box 12,-10,-10,18,10,10 } size { line 0.2,0.5 } fade { line 0.25,1 } }\n"
				  "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n",
				  i, root.c_str( ), i );
	}
	fx += "spawner \"tail\" { count 8,20\nline { duration 0.7,1.1 blend add generatedLine "
		  "gravity 0.4375,0.5625 impact { bounce 0.325 } material \"" +
		  root +
		  "_spark1\"\nstart { velocity { box 120,-80,-80,250,80,80 } size { line 0.3,0.4 } length { line 4,0,0,10,0,0 "
		  "} }\n"
		  "motion { length { envelope linear } }\nend { length { line 0.1,0,0,1,0,0 } }\n}\n}\n"
		  "spawner \"steam\" { count 4,6\nsprite { duration 0.9,1 blend add gravity -0.03,-0.015 material \"" +
		  root +
		  "_steam\"\nstart { velocity { box 8,-12,-12,16,12,12 } size { line 4,4,12,12 } fade { line 0.2,0.4 } }\n"
		  "motion { size { envelope linear } fade { envelope linear } }\n"
		  "end { size { line 12,12,24,24 } fade { point 0 } }\n}\n}\n";

	// FxRunner randomly chooses black_smoke or smoke. Keep their texture
	// and alpha modes distinct. Academy does not ship these Outcast children.
	static const char *const children[] = { "effects/black_smoke.efx", "effects/smoke.efx" };
	for ( int i = 0; i < 2; ++i ) {
		assetReference_t source;
		const char		*image = i ? "gfx/misc/steam" : "gfx/misc/black_smoke";
		if ( !media.assets.Find( children[ i ], source ) ) {
			common->Warning( "jkxQ3Convert: missing maglock child '%s'", children[ i ] );
			continue;
		}
		if ( !media.Effect( children[ i ], &image, 1 ) ) {
			return false;
		}
		fx += va( "spawner \"smoke%d\" { count 2,5 start 0,0.22\nsprite { duration 0.8,1.2 %s "
				  "gravity -0.04,-0.015 material \"%s_%s\"\n"
				  "start { position { box 4,-6,-6,4,6,6 } velocity { box 15,-12,-12,20,12,12 } "
				  "size { line %s } fade { %s } }\nmotion { size { envelope linear } fade { envelope linear } }\n"
				  "end { size { line 12,12,24,24 } fade { point 0 } }\n}\n}\n",
				  i, i ? "blend add" : "", root.c_str( ), i ? "steam" : "smoke", i ? "6,6,14,14" : "4,4,10,10",
				  i ? "line 0.3,0.4" : "point 0.6" );
	}
	fx += "}\n";
	return PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ),
							  media.output, media.owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), media.output, media.owned );
}

static bool ExportMaglockMedia( const campaignRunners_t &campaign, assetSet_t &assets, const char *stem,
								idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr root	 = idStr( outputNamespace.assets ) + "/" + stem + "_maglock";
	const idStr effect	 = "effects/" + root;
	bool		exported = false;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &lock = campaign.entries[ i ];
		if ( !lock.maglock || !lock.maglockEffect ) {
			continue;
		}
		if ( !exported ) {
			flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
			if ( !ExportMaglockExplosion( media ) ) {
				return false;
			}
			exported = true;
		}
		mapVolumeCue_t cue = { };
		if ( cues.Num( ) >= 16384 || effect.Length( ) >= int( sizeof( cue.shader ) ) ) {
			return false;
		}
		cue.sourceEntity = lock.sourceEntity;
		cue.key			 = "fx_break";
		idStr::Copynz( cue.shader, effect, sizeof( cue.shader ) );
		cues.Append( cue );
	}
	return true;
}
