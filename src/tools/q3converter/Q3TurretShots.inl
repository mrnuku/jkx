// Copyright (C) 2026 JKX
// Academy MP g_turret_G2 binds turb_impact to the missile, independent of
// the firing mount. Keep the one-shot frame clock local to each BSE burst.
static bool ExportTurboImpact( assetSet_t &assets, const idStr &root, idStr &materials, idStr &sounds, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	idList<idStr> shaders;
	idList<idStr> audio;
	if ( !PanelEffectMedia( assets, "effects/turret/turb_impact.efx", shaders, audio, work ) || shaders.Num( ) != 3 ||
		 shaders[ 0 ].Icmp( "gfx/exp/wookie" ) || shaders[ 1 ].Icmp( shaders[ 0 ] ) ||
		 shaders[ 2 ].Icmp( "gfx/effects/whiteglow" ) || audio.Num( ) == 0 ||
		 !RunnerAudio( assets, root + "_impact", audio.Ptr( ), audio.Num( ), true, false, sounds, work, output,
					   owned ) ||
		 !PanelImage( assets, root, "_impact_glow", "gfx/effects/whiteglow.jpg", "add", "vertexColor", materials, work,
					  output, owned ) ) {
		return false;
	}
	idStr fx = "effect effects/" + root + "_impact\n{\nsize 512\n";
	// gfx/exp/wookie crossfades six frames at 17 Hz, then black. Use
	// the midpoint radii from the oriented particle's 350 ms envelope.
	for ( int i = 0; i < 6; ++i ) {
		const idStr source = va( "gfx/exp/kwookie%d.jpg", i + 1 );
		const idStr suffix = va( "_burst%d", i );
		if ( !PanelImage( assets, root, suffix, source, "add", "vertexColor", materials, work, output, owned ) ) {
			return false;
		}
		for ( int fadeIn = 0; fadeIn <= 1 && i >= fadeIn; ++fadeIn ) {
			const float begin = ( i - fadeIn ) / 17.0f;
			const float end	  = Min( begin + 1.0f / 17.0f, 0.35f );
			const float first = 135.0f + 600.0f * begin;
			const float last  = 135.0f + 600.0f * end;
			fx += va( "spawner \"burst%d_%d\" { start %f,%f count 1,1\n"
					  "oriented { ravenQuad duration %f,%f blend add material \"%s%s\"\n"
					  "start { rotate { point 0,0,-0.125 } size { point %f,%f } fade { point %d } }\n"
					  "motion { size { envelope linear } fade { envelope linear } }\n"
					  "end { size { point %f,%f } fade { point %d } }\n}\n}\n",
					  i, fadeIn, begin, begin, end - begin, end - begin, root.c_str( ), suffix.c_str( ), first, first,
					  1 - fadeIn, last, last, fadeIn );
		}
	}
	fx += "spawner \"glow\" { count 1,1\noriented { ravenQuad duration 0.35,0.35 blend add material \"" + root +
		  "_impact_glow\"\nstart { size { point 240,240 } tint { point 0.2,0.5,0 } fade { point 1 } }\n"
		  "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n"
		  "shake \"shock\" { duration 0.5,0.8 ravenShake ( 0 1 250 250 ) }\n"
		  "sound \"impact\" { ravenBurst soundShader \"sound/" +
		  root + "_impact\" }\n}\n";
	return PublishSceneMedia( "effects/" + root + "_impact.fx", fx.c_str( ), fx.Length( ), output, owned );
}

// Raven MP uses a custom effect on the Hoth barrel and turbo G2 shot.
// Like the panel gun, evaluate the stock line ranges at their midpoint.
// Keep the profile in the projectile declaration for remote clients.
static bool ExportTurretShot( assetSet_t &assets, const char *stem, bool multiplayer, bool turbo, uint64_t &work,
							  uint64_t &output, idList<idStr> &owned ) {
	const idStr	  source = turbo ? "effects/turret/turb" : "effects/turret/hoth";
	const idStr	  suffix = idStr( stem ) + ( turbo ? "_turbo" : "_hoth" );
	const idStr	  root	 = idStr( outputNamespace.assets ) + "/" + suffix;
	const idStr	  name	 = idStr( outputNamespace.assets ) + "_" + suffix;
	idList<idStr> shaders;
	idList<idStr> audio;
	idStr		  materials;
	idStr		  sounds;
	// The SP WP_TIE_FIGHTER path follows FX_EmplacedProjectileThink,
	// which selects the same Imperial shot as the Academy panel gun.
	if ( !multiplayer ) {
		if ( !turbo || !PanelBoltJK3( assets, root, name, materials, work, output, owned ) ) {
			return false;
		}
	} else if ( !PanelEffectMedia( assets, source + "_shot.efx", shaders, audio, work ) || shaders.Num( ) != 3 ||
				shaders[ 1 ].Icmp( shaders[ 2 ] ) || audio.Num( ) != 0 ||
				!PanelImage( assets, root, "_core", shaders[ 0 ] + ".tga", "blend", "colored", materials, work, output,
							 owned ) ||
				!PanelImage( assets, root, "_glow", shaders[ 1 ] + ".jpg", "add", "colored", materials, work, output,
							 owned ) ) {
		return false;
	}
	shaders.Clear( );
	if ( !PanelEffectMedia( assets, source + "_muzzle_flash.efx", shaders, audio, work ) || shaders.Num( ) != 2 ||
		 audio.Num( ) == 0 ||
		 !RunnerAudio( assets, root + "_fire", audio.Ptr( ), audio.Num( ), multiplayer, false, sounds, work, output,
					   owned ) ||
		 !PanelImage( assets, root, "_side", shaders[ 0 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_front", shaders[ 1 ] + ".jpg", "add", "vertexColor", materials, work, output,
					  owned ) ) {
		return false;
	}
	const char *tint = turbo ? "0.1098,0.3333,0.1451" : "1,1,1";
	idStr		fx	 = "effect effects/" + root + "_flash\n{\nsize 256\n";
	fx += va( "spawner \"side\" { count 1,1\nline { duration 0.03,0.03 blend add material \"%s_side\"\n"
			  "start { length { line %s } size { line %s } tint { point %s } fade { line 0.5,0.6 } }\n"
			  "motion { size { envelope linear } fade { envelope linear } }\n"
			  "end { size { point %d } fade { point 0.35 } }\n}\n}\n",
			  root.c_str( ), turbo ? "80,0,0,100,0,0" : "24,0,0,30,0,0", turbo ? "60,85" : "6.25,8.5", tint,
			  turbo ? 20 : 6 );
	fx += va( "spawner \"front\" { count 1,1\nsprite { duration 0.03,0.03 blend add material \"%s_front\"\n"
			  "start { position { point %d,0,0 } rotate { box 0,1 } size { line %s } tint { point %s } fade { line "
			  "0.8,1 } }\n"
			  "motion { size { envelope linear } fade { envelope linear } }\n"
			  "end { size { point %s } fade { point 0.5 } }\n}\n}\n",
			  root.c_str( ), turbo ? 50 : 5, turbo ? "80,80,100,100" : "8,8,10.5,10.5", tint, turbo ? "30,30" : "7,7" );
	fx += va( "light \"flash\" { light { duration 0.05,0.05 material \"lights/defaultPointLight\"\n"
			  "start { size { point %s } tint { point %s } } } }\n",
			  turbo ? "120,120,120" : "75,75,75", turbo ? tint : "1,0.1,0.1" );
	fx += "shake \"kick\" { duration 0.05,0.05 ravenShake ( 0.3 0.4 60 60 ) }\n";
	fx += "sound \"shot\" { ravenBurst soundShader \"sound/" + root + "_fire\" }\n}\n";
	idStr def;
	if ( !multiplayer ) {
		def = "entityDef " + name + "_projectile\n{\n\"inherit\" \"map_turret_turbo_projectile\"\n\"def_bolt\" \"" +
			  name + "_bolt\"\n}\n";
	} else {
		def = "entityDef " + name + "_bolt\n{\n\"layers\" \"3\"\n";
		def += turbo ? "\"layer0_extent\" \"0 -600 15\"\n\"layer0_color\" \"0.09412 0.949 0.07451 0.65\"\n"
					   "\"layer1_extent\" \"0 -600 40.5\"\n\"layer1_color\" \"0 0.8 0 0.9\"\n"
					   "\"layer2_extent\" \"-45 0 27\"\n\"layer2_color\" \"0.2608 0.5686 0.31175 1\"\n"
					 : "\"layer0_extent\" \"0 -150 5.5\"\n\"layer0_color\" \"1 0.6706 0.05882 0.65\"\n"
					   "\"layer1_extent\" \"0 -150 10\"\n\"layer1_color\" \"1 0 0 0.9\"\n"
					   "\"layer2_extent\" \"-10 0 15\"\n\"layer2_color\" \"0.8 0.075 0.075 1\"\n";
		def += "\"layer0_material\" \"" + root + "_core\"\n\"layer1_material\" \"" + root +
			   "_glow\"\n"
			   "\"layer2_sprite\" \"1\"\n\"layer2_material\" \"" +
			   root + "_glow\"\n}\n";
		def += "entityDef " + name + "_projectile\n{\n\"inherit\" \"arena_turret_projectile\"\n\"def_bolt\" \"" + name +
			   "_bolt\"\n";
		if ( turbo ) {
			if ( !ExportTurboImpact( assets, root, materials, sounds, work, output, owned ) ) {
				return false;
			}
			def += "\"mins\" \"0 0 0\"\n\"maxs\" \"0 0 0\"\n\"fx_impact\" \"effects/" + root +
				   "_impact\"\n\"fx_impact_actor\" \"effects/" + root + "_impact\"\n";
		}
		def += turbo ? "\"def_damage\" \"damage_arena_turret_turbo\"\n\"shield_reflectable\" \"0\"\n"
					   "\"def_turret_splash\" \"damage_arena_turret_turbo_splash\"\n\"velocity\" \"20000 0 "
					   "0\"\n\"fuse\" \"5\"\n\"light_color\" \"0 0.8 0\"\n}\n"
					 : "\"def_damage\" \"damage_arena_turret\"\n\"light_color\" \"1 0.1 0.1\"\n}\n";
	}
	return PublishSceneMedia( "def/" + name + "_shot.def", def.c_str( ), def.Length( ), output, owned ) &&
		   PublishSceneMedia( "sound/" + name + "_shot.sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "materials/" + root + "_shot.mtr", materials.c_str( ), materials.Length( ), output,
							  owned ) &&
		   PublishSceneMedia( "effects/" + root + "_flash.fx", fx.c_str( ), fx.Length( ), output, owned );
}

static bool ExportTurretShots( assetSet_t &assets, const char *stem, bool multiplayer, bool turbo, bool hoth,
							   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	return ( !turbo || ExportTurretShot( assets, stem, multiplayer, true, work, output, owned ) ) &&
		   ( !hoth || ExportTurretShot( assets, stem, multiplayer, false, work, output, owned ) );
}
