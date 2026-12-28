// Copyright (C) 2026 JKX
static void TestShooters( ) {
	const char source[]			= "{ classname worldspawn }\n"
								  "{ classname shooter_plasma targetname pulse usescript on_press spawnflags 256 }\n"
								  "{ classname shooter_rocket targetname stub_rocket }\n"
								  "{ classname shooter_grenade targetname stub_grenade }\n"
								  "{ classname shooter_blaster target entry angle -1 random 2 }\n"
								  "{ classname shooter_blaster target entry angles \"30 40 50\" }\n"
								  "{ classname info_null targetname entry origin \"13 14 15\" }\n"
								  "{ classname info_notnull targetname entry origin \"23 24 25\" }\n"
								  "{ classname target_position targetname entry origin \"33 34 35\" }\n"
								  "{ classname misc_weapon_shooter weapon WP_THERMAL angle 90 wait 250 delay 600 random 400 "
								  "spawnflags 3 target entry targetname mine }\n"
								  "{ classname misc_weapon_shooter weapon WP_RAPID_FIRE_CONC spawnflags 1 }\n"
								  "{ classname misc_weapon_shooter weapon WP_TIE_FIGHTER }\n"
								  "{ classname misc_weapon_shooter weapon WP_STUN_BATON }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid shooter fixture" );
	mapScriptRunner_t receiver = { };
	receiver.sourceEntity	   = 1;
	receiver.worldTarget	   = true;
	receiver.relayCallback	   = true;
	for ( int variant = 0; variant < 4; ++variant ) {
		const bool	  mp	  = ( variant & 1 ) != 0;
		const bool	  academy = variant >= 2;
		mapSettings_t settings;
		settings.assetNamespace	   = academy ? "jk3" : "jk2";
		settings.campaignModelStem = "shooter";
		settings.entities		   = &entities;
		settings.multiplayerArena  = mp;
		settings.academyScene	   = academy;
		settings.jk2Campaign	   = !mp && !academy;
		settings.scriptRunners	   = &receiver;
		settings.scriptRunnerCount = mp ? 0 : 1;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "shooter map conversion failed" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( !strstr( text, "stub_rocket" ) && !strstr( text, "stub_grenade" ) &&
				   ( strstr( text, "shooter_plasma" ) != NULL ) == !mp &&
				   ( strstr( text, "shooter_blaster" ) != NULL ) == mp &&
				   ( strstr( text, "misc_weapon_shooter" ) != NULL ) == academy,
			   "shooter classes leaked across variants" );
		const char *shot = strstr( text, "\"def_emplaced_projectile\"" );
		Check( ( shot != NULL ) == ( academy && !mp ) &&
				   ( !shot || ( strstr( shot, "\"jk3_shooter_emplaced_projectile\"" ) &&
								!strstr( shot + 1, "\"def_emplaced_projectile\"" ) ) ),
			   "point shooters lost the SP gun bolt or assigned it to a Repeater grenade" );
		if ( academy && !mp ) {
			settings.installedGuns = true;
			testFile_t installed;
			Check( WriteMap( bsp, 0, installed, settings, report ), "installed shooter export failed" );
			installed.bytes.Append( 0 );
			const char *bank = reinterpret_cast<const char *>( installed.bytes.Ptr( ) );
			Check( strstr( bank, "\"def_emplaced_projectile\" \"jk3_turret_chair_projectile\"" ) &&
					   !strstr( bank, "jk3_shooter_emplaced_projectile" ),
				   "installed shooter must reuse the campaign chair projectile" );
		}
		Check( ( strstr( text, "\"snd_kick4\" \"jkx/jk3/melee/punch4\"" ) != NULL ) == ( academy && mp ),
			   "point baton lost the MP contact cues" );
		if ( mp ) {
			const char *point = strstr( text, "q3_shooter_point_7" );
			Check( point && !strstr( point + 1, "q3_shooter_point_7" ) && strstr( text, "q3_shooter_point_8" ) &&
					   !strstr( text, "q3_shooter_point_6" ) && strstr( text, "\"source_angles\" \"0 -1 0\"" ) &&
					   strstr( text, "\"source_angles\" \"30 40 50\"" ),
				   "MP blasters lost vertical aim or duplicated the target pool" );
		} else {
			Check( strstr( text,
						   academy ? "\"function\" \"jk3::icarus_runner_1\"" : "\"function\" \"icarus_runner_1\"" ) &&
					   strstr( text, "\"not_easy\" \"1\"" ),
				   "SP plasma shooter lost script ownership or skill exclusion" );
		}
		if ( academy ) {
			Check( strstr( text, "\"weapon\" \"WP_THERMAL\"" ) && strstr( text, "\"angles\" \"0 90 0\"" ) &&
					   strstr( text, "\"source_spawnflags\" \"3\"" ) && strstr( text, "\"wait\" \"250\"" ) &&
					   strstr( text, "\"delay\" \"600\"" ) && strstr( text, "\"random\" \"400\"" ) &&
					   ( mp ? strstr( text, "\"aim_origin\" \"23 24 25\"" ) != NULL :
							strstr( text, "q3_origin_6" ) && !strstr( text, "\"aim_origin\"" ) ),
				   "Academy weapon shooter lost fuse, repeat timing or variant-specific link target" );
		}
	}
}
