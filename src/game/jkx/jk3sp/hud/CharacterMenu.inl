// Copyright (C) 2026 JKX

void jkx::DrawCampaignCharacter( idPlayer &player ) {
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	const playerSetupMP_t *setup = CurrentPlayerSetupMP( );
	if ( !setup || !setup->page || !setup->page->GetBool( "campaign" ) ) {
		return;
	}
	if ( !UsesAcademyCharacter( player ) || player.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) ||
		 player.objectiveSystemOpen || player.spawnArgs.GetInt( "selection_page" ) ||
		 player.spawnArgs.GetInt( "selection_reward" ) ) {
		CloseForceMenuMP( );
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	DrawPlayerSetupMP( *setup, *CurrentForceMenuMP( ) );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
