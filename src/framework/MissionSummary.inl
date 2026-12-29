// Copyright (C) 2026 JKX
static void PublishMissionSummaryJK2( idUserInterface &gui ) {
	// CG_DrawInformation gives the opening text priority over completion.
	const bool summary = !gui.State( ).GetBool( "classic_opening" ) && *gui.GetStateString( "jk2Summary4" );
	gui.SetStateBool( "jk.summary", summary );
	gui.SetStateBool( "jk.saber", summary && *gui.GetStateString( "jk2Summary12" ) );
	gui.StateChanged( common->GetPresentationTime( ) );
}

// The old map has already shut down when the loading GUI is presented.
// Consume the outgoing summary once, never ask the incoming player for it.
static void TransferMissionSummaryJK2( idDict &info, idUserInterface *gui ) {
	for ( int i = 4; i <= 25; ++i ) {
		const idStr key = va( "jk2Summary%d", i );
		if ( gui ) {
			gui->SetStateString( key, info.GetString( key ) );
		}
		info.Delete( key );
	}
	if ( gui ) {
		PublishMissionSummaryJK2( *gui );
	}
}
