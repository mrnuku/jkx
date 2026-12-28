// Copyright (C) 2026 JKX
// TestIcarusMissionFailure: the inherited status ordinals use the same
// localized reason as explicit failures, but must not end the mission.
{
	const char *const statuses[] = { "STAT_INSUBORDINATION", "STAT_DIDNTPROTECTTECH", "STAT_NOTSTEALTHYENOUGH" };
	for ( int i = 0; i < 3; ++i ) {
		const char *name = CampaignFailureKey( 2 * i );
		Check( AcademyMissionId( name, true ) == 91001012 + i && AcademyMissionId( name, false ) == 0,
			   "Inherited failure key missing or admitted as an objective" );
		for ( int status = 0; status < 2; ++status ) {
			int start = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
			start	  = AddCameraFixtureText( bytes, start, status ? "SET_MISSIONSTATUSTEXT" : "SET_MISSIONFAILED" );
			offset	  = AddCameraFixtureText( bytes, start, status ? statuses[ i ] : name );
			testFile_t inherited;
			Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
					   WriteIcarusScript( view, "failed", &inherited, result ),
				   "Inherited Academy failure rejected" );
			inherited.bytes.Append( 0 );
			char expected[ 96 ];
			idStr::snPrintf( expected, sizeof( expected ), "owner.jkxObjective( \"%s\", %d )", name, status ? 7 : 3 );
			Check( strstr( reinterpret_cast<const char *>( inherited.bytes.Ptr( ) ), expected ),
				   "Inherited status or failure lost reason or action" );
		}
	}
	Check( AcademyMissionId( "MISSIONFAILED_ROSH", true ) == 91000003 &&
			   AcademyMissionId( "MISSIONFAILED_TURNED", true ) == 91001011 &&
			   !AcademyMissionId( "MISSIONFAILED_NOTREAL", true ),
		   "Existing Academy failure ids shifted" );
}
