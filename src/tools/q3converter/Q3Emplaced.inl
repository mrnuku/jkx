// Copyright (C) 2026 JKX
static idStr GunStem( const char *scene, bool web ) {
	return scene ? idStr( scene ) + ( web ? "_eweb" : "_emplaced" ) : idStr( CampaignGun( web ) );
}


// The MP player stays on their feet beside the chair. Its mesh has no
// *seat. In SP use the original rigid tag axes, not a child-model rotation.
static void EmplacedAttachment( idStr &def, const idStr &key, const skeletalAttachment_t &tag, bool web ) {
	const idMat3 &basis = *tag.sourceAxis;
	// CG_General reads -X for the E-Web and +Y for the chair.
	// Store the bore in row 1 for both native weapon consumers.
	const idMat3 axes = web ? idMat3( basis[ 1 ], -basis[ 0 ], basis[ 2 ] ) : basis;
	def += "\"" + key + "_bone\" \"" + tag.joint + "\"\n";
	def += "\"" + key + "_offset\" \"" + tag.offset.ToString( 9 ) + "\"\n";
	def += "\"" + key + "_axis\" \"" + axes.ToString( 9 ) + "\"\n";
}

static bool EmplacedRig( const char *base, const idStr &stem, const idStr &name, bool web, bool mp, idStr &def,
						 uint64_t &work, uint64_t &output, uint64_t &imageWork, idList<idStr> &owned ) {
	const char			*mesh	   = web  ? "models/map_objects/hoth/eweb_model.glm"
									 : mp ? "models/map_objects/mp/turret_chair.glm"
										  : "models/map_objects/imp_mine/turret_chair.glm";
	const char			*skeleton  = web  ? "models/map_objects/hoth/model.gla"
									 : mp ? "models/map_objects/mp/mp.gla"
										  : "models/map_objects/imp_mine/turret_chair.gla";
	const idStr			 path	   = outputNamespace.Assets( "models" ) + stem;
	const int			 first	   = owned.Num( );
	skeletalAttachment_t tags[ 3 ] = { };
	idMat3				 axes[ 3 ];
	tags[ 0 ].tagName = web ? "*cannonflash" : "*flash01";
	tags[ 1 ].tagName = "*flash02";
	tags[ 2 ].tagName = "*seat";
	for ( int i = 0; i < 3; ++i ) {
		tags[ i ].sourceAxis = &axes[ i ];
	}
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, "-", 0.0f, false, &owned, tags, NULL, NULL,
					web	 ? 1
					: mp ? 2
						 : 3 );
	if ( first == owned.Num( ) ) {
		// JK2 MP registers this entity, but its stock maps never use the
		// missing multiplayer chair. A custom map must supply its own rig.
		common->Warning( "jkxQ3Convert: emplaced gun needs '%s', '%s' and its attachment surfaces", mesh, skeleton );
		return false;
	}
	def += "model " + name + "_model\n{\nmesh " + path + ".md5mesh\n";
	const char *const poses[]  = { "idle", "fire", "assemble" };
	const bool		  recoil   = mp && !web && outputNamespace.academy;
	// Academy EV_FIRE_WEAPON freezes the chair at the end of [1,4).
	const int		  frames[] = { 0, web ? 2 : recoil ? 1 : 0, 4 };
	const int		  counts[] = { 1, web ? 2 : 3, 16 };
	const int		  clips	   = mp && web ? 3 : mp && !recoil ? 1 : 2;
	for ( int i = 0; i < clips; ++i ) {
		const int	before	 = owned.Num( );
		const int	clip[]	 = { frames[ i ], counts[ i ], !mp && i == 1 ? 12 : 20 };
		// The tracked Outcast model also has a one-frame 1 Hz idle.
		// Keep the interactive gun's 20 Hz pose under its own name.
		const bool	distinctIdle = i == 0 && !mp && !web && !outputNamespace.academy && stem == CampaignGun( false );
		const idStr clipName	 = stem + "_" + poses[ i ] + ( distinctIdle ? "_sp" : "" );
		ExportSkeletal( base, mesh, skeleton, clipName, clip, NULL, NULL, 0.0f, false, &owned );
		if ( owned.Num( ) == before ) {
			return false;
		}
		def += idStr( "anim " ) + poses[ i ] + " " + outputNamespace.Assets( "models" ) + clipName + ".md5anim\n";
	}
	def += "}\n";
	if ( web && !mp ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem + "_broken", NULL, NULL, "-", 0.0f, false, &owned, NULL,
						"eweb_damage" );
		if ( before == owned.Num( ) ) {
			return false;
		}
		def +=
			"model " + name + "_broken\n{\nmesh " + path + "_broken.md5mesh\nanim idle " + path + "_idle.md5anim\n}\n";
	}
	// ExportSkeletal has its own local budgets. Charge only new files to the
	// scene. The chair's generated glow frames are image work, not references.
	for ( int i = first; i < owned.Num( ); ++i ) {
		uint64_t &budget = !owned[ i ].Icmpn( "textures/", 9 ) ? imageWork : work;
		const int size	 = fileSystem->ReadFile( owned[ i ], NULL );
		if ( size <= 0 || uint64_t( size ) > budget || uint64_t( size ) > output ) {
			common->Warning(
				"jkxQ3Convert: emplaced rig cannot account for '%s' (%d bytes, %llu work, %llu output left)",
				owned[ i ].c_str( ), size, ( unsigned long long )budget, ( unsigned long long )output );
			return false;
		}
		budget -= uint64_t( size );
		output -= uint64_t( size );
	}
	{
		def += "entityDef " + name + "_binding\n{\n\"model\" \"" + name + "_model\"\n";
		EmplacedAttachment( def, "muzzle1", tags[ 0 ], web );
		if ( web ) {
			// SP uses headBolt on the barrel pivot. MP EWeb_Create places the
			// owner relative to the yaw pivot (genericValue9) instead.
			def += mp ? "\"seat_bone\" \"cannon_Yrot\"\n" : "\"seat_bone\" \"cannon_Xrot\"\n";
			def += "\"seat_offset\" \"0 0 0\"\n\"seat_axis\" \"1 0 0 0 1 0 0 0 1\"\n";
			if ( !mp ) {
				def += "\"broken_model\" \"" + name + "_broken\"\n";
			}
		} else {
			EmplacedAttachment( def, "muzzle2", tags[ 1 ], false );
			if ( !mp ) {
				EmplacedAttachment( def, "seat", tags[ 2 ], false );
			} else {
				def += "}\n";
			}
		}
	}
	return true;
}

// The default emplaced_model declaration can also be requested by the
// editor without an installed campaign. Only its idle is unique.
static void ExportDefaultChair( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *mesh	= "models/map_objects/imp_mine/turret_chair.glm";
	const char *library = "models/map_objects/imp_mine/turret_chair.gla";
	const idStr stem	= CampaignGun( false );
	if ( !InstalledCampaignEffects( assets ) ) {
		const int fire[] = { 0, 3, 12 };
		ExportSkeletal( base, mesh, library, stem, NULL, NULL, "-" );
		ExportSkeletal( base, mesh, library, stem + "_fire", fire );
	}
	const int idle[] = { 0, 1, 1 };
	ExportSkeletal( base, mesh, library, stem + "_idle", idle );
}

static bool EmplacedBolt( assetSet_t &assets, const idStr &root, const idStr &name, bool web, bool mp, idStr &def,
						  idStr &materials, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idList<idStr> shaders;
	idList<idStr> sounds;
	// WP_EmplacedFire marks the E-Web alternate even for the player.
	// FX_EmplacedProjectileThink uses shotNPC for both operators there.
	const char *member = mp	   ? "effects/turret/shot.efx"
						 : web ? "effects/eweb/shotnpc.efx"
							   : "effects/emplaced/shotnpc.efx";
	if ( !PanelEffectMedia( assets, member, shaders, sounds, work ) || shaders.Num( ) != ( mp ? 2 : 3 ) ||
		 ( !mp && shaders[ 1 ].Icmp( shaders[ 2 ] ) ) ||
		 !PanelImage( assets, root, "_core", shaders[ 0 ] + ".tga", "blend", "colored", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_glow", shaders[ 1 ] + ".jpg", "add", "colored", materials, work, output,
					  owned ) ) {
		return false;
	}
	if ( mp ) {
		// Both MP chairs and the portable E-Web fire WP_TURRET. Put the
		// profile on the projectile definition so remote clients see it too.
		const char *parent = web					   ? "arena_eweb_projectile"
							 : outputNamespace.academy ? "arena_emplaced_projectile_jk3"
													   : "arena_emplaced_projectile";
		def += "entityDef " + name +
			   "_bolt\n{\n\"layers\" \"2\"\n"
			   "\"layer0_extent\" \"20 -20 0.95\"\n\"layer0_color\" \"1 1 1 0.65\"\n"
			   "\"layer0_material\" \"" +
			   root +
			   "_core\"\n"
			   "\"layer1_extent\" \"22 -22 2.5\"\n\"layer1_color\" \"0.9 0.75 0.1 0.9\"\n"
			   "\"layer1_material\" \"" +
			   root + "_glow\"\n}\n";
		def += "entityDef " + name + "_projectile\n{\n\"inherit\" \"" + parent + "\"\n\"def_bolt\" \"" + name +
			   "_bolt\"\n}\n";
		return true;
	}
	def += "entityDef " + name +
		   "_bolt_short\n{\n\"layers\" \"3\"\n"
		   "\"layer0_extent\" \"100 -100 3\"\n\"layer0_color\" \"1 1 1 1\"\n"
		   "\"layer0_material\" \"" +
		   root +
		   "_core\"\n"
		   "\"layer1_extent\" \"100 -100 5\"\n\"layer1_color\" \"0.9 0.7 0.1 1\"\n"
		   "\"layer1_material\" \"" +
		   root +
		   "_glow\"\n"
		   "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 8.8\"\n"
		   "\"layer2_color\" \"0.9 0.7 0.1 1\"\n\"layer2_material\" \"" +
		   root + "_glow\"\n}\n";
	if ( !web ) {
		idList<idStr> playerShaders;
		if ( !PanelEffectMedia( assets, "effects/emplaced/shot.efx", playerShaders, sounds, work ) ||
			 playerShaders.Num( ) != shaders.Num( ) ) {
			return false;
		}
		for ( int i = 0; i < shaders.Num( ); ++i ) {
			if ( shaders[ i ].Icmp( playerShaders[ i ] ) ) {
				return false;
			}
		}
		def += "entityDef " + name + "_bolt\n{\n\"inherit\" \"" + name +
			   "_bolt_short\"\n"
			   "\"layer0_extent\" \"225 -225 4\"\n\"layer1_extent\" \"225 -225 6\"\n\"layer2_extent\" \"0 0 2.8\"\n}\n";
	}
	def += "entityDef " + name + "_projectile\n{\n\"inherit\" \"emplaced_round\"\n\"def_bolt\" \"" + name +
		   ( web ? "_bolt_short\"\n" : "_bolt\"\n" ) + "\"def_bolt_npc\" \"" + name +
		   "_bolt_short\"\n\"light_color\" \"0.9 0.7 0.1\"\n}\n";
	return true;
}

// The SP gun and E-Web share the emplaced destruction effect. Arena
// weapons use EFFECT_EXPLOSION_DETPACK. Translate the primary flash,
// sprite sequences and sound here, independently of weapon damage.
static bool EmplacedExplosion( assetSet_t &assets, const idStr &root, bool mp, idStr &sounds, idStr &materials,
							   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr member = mp ? "sound/weapons/detpack/explode.wav" : "sound/weapons/explosions/debrisexplode.wav";
	if ( !RunnerAudio( assets, root + "_explode", &member, 1, mp, false, sounds, work, output, owned ) ) {
		return false;
	}
	idStr fx = "effect effects/" + root + "_explode\n{\nsize 512\n";
	for ( int i = 0; i < 2; ++i ) {
		const idStr material = root + ( i ? "_burst2" : "_burst1" );
		materials += material + "\n{\nnoShadows\ntranslucent\ntwoSided\n";
		for ( int frame = 0; frame < ( mp ? 1 : 7 ); ++frame ) {
			const idStr source =
				mp ? va( "gfx/misc/exp02_%d.jpg", i + 2 ) : va( "gfx/exp/exp%d_%d.jpg", i ? 3 : 1, frame + 1 );
			idStr path = "textures/" + material + va( "_%d.jpg", frame );
			if ( !BindSceneImage( assets, source, path, work, output, owned ) ) {
				return false;
			}
			materials += "{\n";
			if ( !mp ) {
				const int fps = i ? 6 : 7;
				materials += va( "if ( ( time * %d ) %% 7 >= %d ) && ( ( time * %d ) %% 7 < %d )\n", fps, frame, fps,
								 frame + 1 );
			}
			materials += "blend add\nmap " + path + "\nclamp\nvertexColor\n}\n";
		}
		materials += "}\n";
		fx += va(
			"spawner \"burst%d\" { count 4,4\nsprite { duration 1.2,%s blend add material \"%s\"\n"
			"start { position { box %s } velocity { box %s } size { line %s } rotate { box 0,1 } fade { point 1 } }\n"
			"motion { size { envelope linear } fade { envelope linear } }\n"
			"end { size { line %s } fade { point 0 } }\n}\n}\n",
			i, mp ? "1.7" : "1.2", material.c_str( ), mp ? "4,-35,-35,25,35,35" : "-10,-20,-20,10,20,20",
			mp ? "5,-10,-10,10,10,10" : "-4,-4,-4,4,4,4", mp ? "2,2,8,8" : "12,12,16,16",
			mp ? "45,45,80,80" : "32,32,54,54" );
	}
	fx += va( "light \"flash\" { light { duration %s material \"lights/defaultPointLight\"\n"
			  "start { size { point %s } } } }\n",
			  mp ? "0.25,0.25" : "0.15,0.15", mp ? "120,120,120" : "512,512,512" );
	fx += "sound \"death\" { ravenBurst ";
	// Both arena detpack templates specify 1200, but only Outcast's
	// FxTemplate reads cullrange. SP uses the uncapped emplaced cue.
	if ( mp && !outputNamespace.academy ) {
		fx += "ravenCullRange 1200 ";
	}
	fx += "soundShader \"sound/" + root + "_explode\" }\n}\n";
	return PublishSceneMedia( "effects/" + root + "_explode.fx", fx.c_str( ), fx.Length( ), output, owned );
}

// A point shooter does not need the chair mesh, destruction or mount sounds.
// Reuse the chair binding when a scene includes both producers.
static bool ExportShooterBolt( const char *scene, assetSet_t &assets, uint64_t &work, uint64_t &output,
							   idList<idStr> &owned ) {
	const idStr stem = GunStem( scene, false );
	const idStr root = idStr( outputNamespace.assets ) + "/" + stem;
	const idStr name = idStr( outputNamespace.assets ) + "_" + stem;
	idStr		def;
	idStr		materials;
	return EmplacedBolt( assets, root, name, false, false, def, materials, work, output, owned ) &&
		   PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) &&
		   PublishSceneMedia( "materials/" + name + ".mtr", materials.c_str( ), materials.Length( ), output, owned );
}

static bool ExportEmplaced( const char *base, const char *scene, bool web, bool mp, assetSet_t &assets, uint64_t &work,
							uint64_t &output, idList<idStr> &owned, uint64_t *imageWork = NULL ) {
	const idStr stem	 = GunStem( scene, web );
	const idStr root	 = idStr( outputNamespace.assets ) + "/" + stem;
	const idStr name	 = idStr( outputNamespace.assets ) + "_" + stem;
	const bool	portable = web && mp;
	idStr		def;
	idStr		sounds;
	idStr		materials;
	const char *flash = mp && ( web || !outputNamespace.academy ) ? "effects/turret/muzzle_flash.efx"
						: web									  ? "effects/eweb/muzzle_flash.efx"
																  : "effects/emplaced/muzzle_flash.efx";
	if ( !EmplacedRig( base, stem, name, web, mp, def, work, output, imageWork ? *imageWork : work, owned ) ) {
		return false;
	}
	if ( !PanelMuzzle( assets, root, sounds, materials, work, output, owned, flash,
					   mp && ( web || !outputNamespace.academy ) ) ) {
		common->Warning( "jkxQ3Convert: cannot export '%s' muzzle effect '%s'", stem.c_str( ), flash );
		return false;
	}
	if ( !EmplacedExplosion( assets, root, mp, sounds, materials, work, output, owned ) ) {
		common->Warning( "jkxQ3Convert: cannot export '%s' explosion", stem.c_str( ) );
		return false;
	}
	if ( portable ) {
		if ( !TurretSound( assets, root + "_failed", "sound/interface/shieldcon_empty.mp3", false, sounds, work, output,
						   owned ) ) {
			return false;
		}
		def += "\"def_projectile\" \"" + name + "_projectile\"\n";
		def += "\"snd_failed\" \"sound/" + root + "_failed\"\n\"snd_fire\" \"sound/" + root +
			   "_fire\"\n"
			   "\"fx_emplaced_flash\" \"effects/" +
			   root + "_flash.fx\"\n\"fx_emplaced_explode\" \"effects/" + root + "_explode.fx\"\n}\n";
	} else {
		if ( !PanelImage( assets, root, "_smoke", "gfx/effects/black_smoke.tga", "blend", "vertexColor", materials,
						  work, output, owned ) ) {
			return false;
		}
		const idStr fx = "effect effects/" + root +
						 "_smoke\n{\nsize 192\nspawner \"smoke\" { count 2,2\n"
						 "sprite { duration 1.2,3 material \"" +
						 root +
						 "_smoke\"\n"
						 "start { position { box -50,-12,-12,-40,12,12 } velocity { box 20,-12,-12,30,12,12 } "
						 "size { line 4,4,14,14 } rotate { box 0,1 } fade { point 0.4 } }\n"
						 "motion { size { envelope linear } fade { envelope linear } }\n"
						 "end { size { line 16,16,28,28 } fade { point 0 } }\n}\n}\n}\n";
		if ( !PublishSceneMedia( "effects/" + root + "_smoke.fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
		if ( mp ) {
			idStr path = "textures/" + root + "_damaged.jpg";
			if ( !BindSceneImage( assets, "models/map_objects/imp_mine/turret_chair_dmg.jpg", path, work, output,
								  owned ) ) {
				return false;
			}
			materials += root + "_damaged\n{\ndiffusemap " + path + "\n}\n";
		} else {
			def += "}\n";
			const idStr source = web ? "sound/weapons/eweb/eweb_" : "sound/weapons/emplaced/emplaced_";
			if ( !TurretSound( assets, root + "_mount", source + "mount.mp3", false, sounds, work, output, owned ) ||
				 !TurretSound( assets, root + "_dismount", source + "dismount.mp3", false, sounds, work, output,
							   owned ) ||
				 !TurretSound( assets, root + "_move", source + ( web ? "aim.wav" : "move_lp.wav" ), true, sounds, work,
							   output, owned ) ) {
				return false;
			}
		}
	}
	if ( !EmplacedBolt( assets, root, name, web, mp, def, materials, work, output, owned ) ) {
		common->Warning( "jkxQ3Convert: cannot export '%s' bolt", stem.c_str( ) );
		return false;
	}
	return PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) &&
		   PublishSceneMedia( "materials/" + name + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "sound/" + name + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned );
}
