// Copyright (C) 2026 JKX
static void TestEmplacedGuns( ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname emplaced_gun origin \"10 200 30\" targetname gun script_targetname seat angle 90 "
		"target destroyed paintarget alarm count 170 spawnflags 257 constraint 65 teamnodmg 2 health 400 }\n"
		"{ classname emplaced_eweb angles \"30 240 0\" usescript open health 500 spawnflags 8 }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid emplaced fixture" );
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool		  mp	  = ( variant & 1 ) != 0;
		const bool		  academy = variant >= 2;
		mapScriptRunner_t runner  = { };
		runner.sourceEntity		  = 2;
		runner.worldTarget		  = true;
		runner.relayCallback	  = true;
		mapSettings_t settings;
		settings.entities		   = &entities;
		settings.multiplayerArena  = mp;
		settings.academyScene	   = academy;
		settings.jk2Campaign	   = !mp && !academy;
		settings.campaignModelStem = "fixture";
		settings.assetNamespace	   = academy ? "jk3" : "jk2";
		if ( academy && !mp ) {
			settings.scriptRunners	   = &runner;
			settings.scriptRunnerCount = 1;
		}
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "emplaced gun conversion failed" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( strstr( text, "\"name\" \"q3_emplaced_1\"" ) && strstr( text, "\"origin\" \"10 200 30\"" ) &&
				   strstr( text, "\"source_angles\" \"0 90 0\"" ) && strstr( text, "\"source_targetname\" \"gun\"" ) &&
				   strstr( text, "\"source_script_targetname\" \"seat\"" ) &&
				   strstr( text, "\"source_target\" \"destroyed\"" ) &&
				   strstr( text, "\"source_paintarget\" \"alarm\"" ) && strstr( text, "\"health\" \"400\"" ) &&
				   strstr( text, academy ? "jk3_fixture_emplaced_model" : "jk2_fixture_emplaced_model" ) &&
				   strstr( text, academy ? "effects/jk3/fixture_emplaced_flash.fx"
										 : "effects/jk2/fixture_emplaced_flash.fx" ),
			   "emplaced chair lost source attributes" );
		Check( ( strstr( text, "\"classname\" \"emplaced_eweb\"" ) != NULL ) == ( academy && !mp ) &&
				   ( strstr( text, "\"def_eweb\" \"jk3_fixture_eweb_binding\"" ) != NULL ) == ( academy && mp ),
			   "emplaced E-Web leaked into the wrong variant" );
		if ( mp ) {
			Check( strstr( text, "\"classname\" \"arena_emplaced\"" ) && strstr( text, "\"teamnodmg\" \"2\"" ) &&
					   strstr( text, "\"constraint\" \"65\"" ) && strstr( text, "\"count\" \"170\"" ) &&
					   strstr( text, academy ? "\"def_projectile_jk3\" \"jk3_fixture_emplaced_projectile\""
											 : "\"def_projectile\" \"jk2_fixture_emplaced_projectile\"" ) &&
					   strstr( text, "fixture_emplaced_damaged" ) && !strstr( text, "emplaced_ammo" ),
				   "incorrect MP chair" );
		} else {
			Check( strstr( text, "\"classname\" \"emplaced\"" ) && strstr( text, "\"inactive\" \"1\"" ) &&
					   strstr( text, "\"emplaced_ammo\" \"170\"" ) && strstr( text, "\"not_easy\" \"1\"" ) &&
					   strstr( text, academy ? "jk3_fixture_emplaced_binding" : "jk2_fixture_emplaced_binding" ) &&
					   strstr( text, academy ? "jk3_fixture_emplaced_projectile" : "jk2_fixture_emplaced_projectile" ),
				   "incorrect campaign chair" );
			Check( !academy ||
					   ( strstr( text, "\"function\" \"jk3::icarus_runner_2\"" ) &&
						 strstr( text, "\"source_angles\" \"30 240 0\"" ) &&
						 strstr( text, "jk3_fixture_eweb_projectile" ) && strstr( text, "\"emplaced_ammo\" \"999\"" ) ),
				   "missing E-Web mount or callback" );
			settings.installedGuns = true;
			testFile_t installed;
			Check( WriteMap( bsp, 0, installed, settings, report ), "installed gun export failed" );
			installed.bytes.Append( 0 );
			const char *bank = reinterpret_cast<const char *>( installed.bytes.Ptr( ) );
			Check( !strstr( bank, "fixture_emplaced" ) && !strstr( bank, "fixture_eweb" ) &&
					   strstr( bank, academy ? "jk3_turret_chair_projectile" : "jk2_turret_chair_projectile" ) &&
					   strstr( bank,
							   academy ? "effects/jk3/turret_chair_flash.fx" : "effects/jk2/turret_chair_flash.fx" ) &&
					   ( strstr( bank, "jk3_eweb_model_binding" ) != NULL ) == academy,
				   "installed SP gun references lost their title owner" );
		}
	}
}
