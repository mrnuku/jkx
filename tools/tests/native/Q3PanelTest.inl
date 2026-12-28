// Copyright (C) 2026 JKX
static void TestPanelTurrets( ) {
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname misc_panel_turret origin \"32 16 24\" angle 270 target start target2 stop target3 dead "
		"targetname panel script_targetname gun spawnflags 513 health 210 speed 9000 random 45 radius 75 "
		"delay 140 damage 35 }\n"
		"{ classname misc_panel_turret angles \"30 40 50\" health 99 }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "invalid panel turret fixture" );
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
		Check( WriteMap( bsp, 0, output, settings, report ), "panel turret map conversion failed" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		if ( mp ) {
			Check( !strstr( text, "panel_turret" ), "campaign panel turret leaked into multiplayer" );
			continue;
		}
		Check( strstr( text, "\"classname\" \"panel_turret\"" ) && strstr( text, "\"source_angles\" \"0 270 0\"" ) &&
				   strstr( text, "\"source_angles\" \"30 40 50\"" ) &&
				   strstr( text, "\"source_script_targetname\" \"gun\"" ) &&
				   strstr( text, "\"source_target\" \"start\"" ) && strstr( text, "\"source_target2\" \"stop\"" ) &&
				   strstr( text, "\"source_target3\" \"dead\"" ) && strstr( text, "\"not_medium\" \"1\"" ),
			   "panel turret lost view angles, callback names or skill flags" );
		Check( strstr( text, "\"health\" \"210\"" ) && !strstr( text, "\"health\" \"99\"" ) &&
				   strstr( text, "\"speed\" \"9000\"" ) && strstr( text, "\"radius\" \"75\"" ) &&
				   strstr( text, "\"random\" \"45\"" ) && strstr( text, "\"delay\" \"140\"" ) &&
				   strstr( text, "\"damage\" \"35\"" ),
			   "panel turret lost damage, rate or health eligibility" );
		Check( strstr( text, academy ? "models/jk3/fixture_panel.lwo" : "models/jk2/fixture_panel.lwo" ) &&
				   strstr( text, academy ? "effects/jk3/fixture_panel.fx" : "effects/jk2/fixture_panel.fx" ) &&
				   strstr( text, academy ? "sound/jk3/fixture_panel_fire" : "sound/jk2/fixture_panel_fire" ) &&
				   ( strstr( text, "jk3_fixture_panel_bolt" ) != NULL ) == academy &&
				   ( strstr( text, "jk2/fixture_panel_health" ) != NULL ) == !academy,
			   "panel turret media did not follow campaign title" );
	}
}
