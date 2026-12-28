// Copyright (C) 2026 JKX
static bool TurretField( const char *entity, const char *field ) {
	const char *end	  = entity ? strstr( entity, "\n}" ) : NULL;
	const char *match = end ? strstr( entity, field ) : NULL;
	return match && match < end;
}

static void TestInstalledTurrets( const bspView_t &bsp, mapSettings_t settings ) {
	settings.installedGuns = true;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "installed campaign turret conversion failed" );
	output.bytes.Append( 0 );
	const char *text  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *title = settings.assetNamespace;
	for ( int i = 1; i <= 3; ++i ) {
		char field[ 128 ];
		snprintf( field, sizeof( field ), "\"name\" \"q3_ceiling_turret_%d\"", i );
		const char *entity = strstr( text, field );
		const bool	turbo  = i == 3 && settings.academyScene;
		const char *rig	   = turbo ? "fixture_turret_turbo" : ( i == 2 ? "fixture_turret_ns" : "turret_canon" );
		snprintf( field, sizeof( field ), "\"model\" \"%s_%s_model\"", title, rig );
		Check( TurretField( entity, field ), "installed turret model selection changed" );
		snprintf( field, sizeof( field ), "\"def_turret\" \"%s_%s_binding\"", title, rig );
		Check( TurretField( entity, field ), "installed turret binding selection changed" );
		if ( turbo ) {
			Check( TurretField( entity, "\"snd_move\" \"sound/jk3/fixture_turret_turbo_move\"" ) &&
					   TurretField( entity, "\"snd_fire\" \"sound/jk3/fixture_turbo_fire\"" ) &&
					   TurretField( entity, "\"snd_shutdown\" \"sound/jk3/turret_shutdown\"" ) &&
					   TurretField( entity, "\"def_projectile\" \"jk3_fixture_turbo_projectile\"" ) &&
					   TurretField( entity, "\"fx_turret_flash\" \"effects/jk3/fixture_turbo_flash.fx\"" ) &&
					   !TurretField( entity, "\"model2\"" ),
				   "installed turbo laser lost scene assets or shared shutdown" );
			continue;
		}
		Check( TurretField( entity, settings.academyScene
										? "\"model2\" \"models/jk3/turret_damage.lwo\""
										: "\"model2\" \"models/jk2/base_ceiling_turret_damage.lwo\"" ),
			   "installed turret wreck missing" );
		const char *cues[] = { "startup", "move", "fire", "shutdown", "ping" };
		for ( const char *cue : cues ) {
			snprintf( field, sizeof( field ), "\"snd_%s\" \"sound/%s/turret_%s\"", cue, title, cue );
			Check( TurretField( entity, field ), "installed turret cue missing" );
		}
	}
}

static void TestMapTurrets( ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname misc_turret origin \"32 16 24\" angle 270 target start target2 stop target3 dead "
		"targetname gun script_targetname gate spawnflags 259 health 210 speed 9000 random 45 radius 75 "
		"delay 140 dmg 35 shotspeed 4321 team player paintarget alarm showhealth 1 }\n"
		"{ classname misc_ns_turret angles \"30 40 50\" team neutral }\n"
		"{ classname misc_turret spawnflags 4 }\n"
		"{ classname misc_turretG2 spawnflags 8 customscale 2 teamnodmg 1 alliedteam 2 }\n"
		"{ classname misc_turretG2 spawnflags 4 }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid turret fixture" );
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool	  mp	  = ( variant & 1 ) != 0;
		const bool	  academy = variant >= 2;
		mapSettings_t settings;
		settings.entities		   = &entities;
		settings.multiplayerArena  = mp;
		settings.academyScene	   = academy;
		settings.jk2Campaign	   = !mp && !academy;
		settings.campaignModelStem = "fixture";
		settings.assetNamespace	   = academy ? "jk3" : "jk2";
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "autonomous turret conversion failed" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		if ( mp && !academy ) {
			Check( !strstr( text, "_turret" ), "Academy turret leaked into Outcast multiplayer" );
			continue;
		}
		Check( strstr( text, "\"source_targetname\" \"gun\"" ) &&
				   strstr( text, "\"source_script_targetname\" \"gate\"" ) &&
				   strstr( text, "\"source_target2\" \"stop\"" ) && strstr( text, "\"source_target3\" \"dead\"" ) &&
				   strstr( text, "\"source_angles\" \"0 270 0\"" ) && strstr( text, "\"damage\" \"35\"" ) &&
				   strstr( text, "\"shotspeed\" \"4321\"" ) && strstr( text, "\"spawnflags\" \"259\"" ),
			   "turret lost authored attributes" );
		Check( strstr( text, academy ? "jk3_fixture_turret_g2_binding" : "jk2_fixture_turret_g2_binding" ) &&
				   strstr( text, academy ? "sound/jk3/fixture_turret_fire" : "sound/jk2/fixture_turret_fire" ) &&
				   ( strstr( text, "jk3_fixture_turret_turbo_binding" ) != NULL ) == academy &&
				   ( strstr( text, "jk3_fixture_turbo_projectile" ) != NULL ) == academy &&
				   ( strstr( text, "effects/jk3/fixture_turbo_flash.fx" ) != NULL ) == academy,
			   "wrong turret model or projectile selection" );
		if ( mp ) {
			Check( !strstr( text, "fixture_turbo_fire" ) && strstr( text, "\"classname\" \"arena_turret_head\"" ) &&
					   strstr( text, "\"turret_base\" \"q3_arena_turret_1\"" ) &&
					   strstr( text, "\"origin\" \"32 16 152\"" ) &&
					   strstr( text, "fixture_turret_hoth_top_new.lwo" ) &&
					   strstr( text, "fixture_turret_hoth_top.lwo" ) && strstr( text, "\"paintarget\" \"alarm\"" ) &&
					   strstr( text, "\"teamnodmg\" \"1\"" ) && !strstr( text, "fixture_turret_ns" ),
				   "multipart Hoth turret or MP G2 routing failed" );
		} else {
			Check( !academy || strstr( text, "\"snd_fire\" \"sound/jk3/fixture_turbo_fire\"\n"
											 "\"snd_shutdown\" \"sound/jk3/fixture_turret_shutdown\"" ),
				   "scripted campaign turbo shutdown or fire cue missing" );
			Check( strstr( text, "\"name\" \"q3_ceiling_turret_1\"" ) && strstr( text, "\"origin\" \"32 16 24\"" ) &&
					   strstr( text, "\"not_easy\" \"1\"" ) && strstr( text, "\"turret_protected_team\" \"0\"" ) &&
					   strstr( text, "\"turret_protected_team\" \"-1\"" ) &&
					   strstr( text, "fixture_turret_ns_binding" ) && !strstr( text, "fixture_turret_hoth" ),
				   "campaign turret type, team or skill gate changed" );
			TestInstalledTurrets( bsp, settings );
		}
	}
}
