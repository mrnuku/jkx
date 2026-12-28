// Copyright (C) 2026 JKX

static void Cmd_SaberMenu_f( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && usercmdGen && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ) {
		CampaignSaberCommand( *player, args );
		return;
	}
	ArenaSaberCommand( args );
}
