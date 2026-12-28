// Copyright (C) 2026 JKX
static void Session_CampaignPaint( idUserInterface *gui, int now ) {
	if ( !gui->State( ).GetBool( "jk.open" ) || !gui->State( ).GetBool( "jk.academy" ) ||
		 gui->State( ).GetBool( "jk.home" ) || gui->State( ).GetBool( "jk.leaving" ) ||
		 gui->State( ).GetInt( "jk.stage" ) ) {
		return;
	}
	// Raven's Fade tests the deadline once per paint. A slow frame still
	// advances only one step, even when the cycle is only a millisecond.
	const int step = gui->State( ).GetInt( "jk.titleStep", "10" );
	if ( step < 10 && now > gui->State( ).GetInt( "jk.titleNext" ) ) {
		gui->SetStateInt( "jk.titleStep", step + 1 );
		gui->SetStateInt( "jk.titleNext", now + 1 );
		gui->StateChanged( now );
	}
}
