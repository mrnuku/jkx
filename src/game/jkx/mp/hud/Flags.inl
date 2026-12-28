// Copyright (C) 2026 JKX
#include "Flags.h"
#include "../ArenaSpecial.h"

static void DrawFlagStatusMP( const idPlayer &view ) {
	if ( gameLocal.gameType != GAME_CTF || !gameLocal.GetLocalPlayer( ) ||
		 gameLocal.GetLocalPlayer( )->scoreBoardOpen || view.spectating || view.health <= 0 ||
		 ( view.team != TEAM_MARINE && view.team != TEAM_STROGG ) || jkxClassicHud::HideStatus( view ) ) {
		return;
	}
	rvGameState *state = gameLocal.mpGame.GetGameState( );
	if ( !state || !state->IsType( rvCTFGameState::GetClassType( ) ) ) {
		return;
	}
	rvCTFGameState				 &ctf	  = *static_cast<rvCTFGameState *>( state );
	const bool					  red	  = view.team == TEAM_MARINE;
	const jkx::flagPossessionMP_t held	  = jkx::FlagPossessionMP( red, ctf.GetFlagState( TEAM_MARINE ) == FS_TAKEN,
																   ctf.GetFlagState( TEAM_STROGG ) == FS_TAKEN );
	const bool					  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	for ( int i = 0; i < 2; ++i ) {
		if ( !( i ? held.lostOwn : held.haveEnemy ) ) {
			continue;
		}
		const jkx::flagStatusMP_t flag = jkx::FlagStatusMP( academy, red, i != 0, held.haveEnemy );
		renderSystem->SetColor( colorWhite );
		jkxClassicHud::ClassicPic( flag.x, flag.y, 32, 32,
								   va( "%s/classic/mpi_%sflag%s", academy ? "jk3" : "jk2", flag.red ? "r" : "b",
									   flag.crossed					? "_x"
									   : jkx::CaptureYsalamiriMP( ) ? "_ys"
																	: "" ) );
	}
}
