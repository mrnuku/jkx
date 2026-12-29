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
	idUserInterface				 *doc	  = held.haveEnemy || held.lostOwn ? TeamDocumentMP( "flags", 0 ) : nullptr;
	if ( !doc ) {
		return;
	}
	for ( int i = 0; i < 2; ++i ) {
		const char *key = i ? "lost" : "held";
		if ( !( i ? held.lostOwn : held.haveEnemy ) ) {
			doc->SetStateString( key, "" );
			continue;
		}
		const jkx::flagStatusMP_t flag = jkx::FlagStatusMP( academy, red, i != 0, held.haveEnemy );
		doc->SetStateInt( va( "%sX", key ), flag.x );
		doc->SetStateInt( va( "%sY", key ), flag.y );
		doc->SetStateString( key, va( "q4-decl/%s/classic/mpi_%sflag%s", academy ? "jk3" : "jk2", flag.red ? "r" : "b",
									  flag.crossed				   ? "_x"
									  : jkx::CaptureYsalamiriMP( ) ? "_ys"
																   : "" ) );
	}
	PresentMatchMP( *doc );
}
