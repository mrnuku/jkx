// Copyright (C) 2026 JKX
#pragma once

#include "Snapshot.h"

namespace jkx {
void ResetActorHistorySP( idEntity &entity ) {
	const historyResetSP_t reset =
		ActorHistoryResetSP( gameLocal.GameVariant( ), entity.IsType( idActor::Type ), entity.IsType( idPlayer::Type ) );
	if ( reset == historyResetSP_t::None ) {
		return;
	}
	// The renderer may still hold the previous draw's interpolated pose.
	// Give that back before discarding the samples. Q4 samples bound weapon
	// models separately, so a hilt or head must follow the same cut.
	entity.DisablePresentationPose( );
	for ( idEntity *part = entity.GetNextTeamEntity( ); part && part->IsBoundTo( &entity );
		  part = part->GetNextTeamEntity( ) ) {
		part->DisablePresentationPose( );
	}
	if ( reset == historyResetSP_t::PoseAndView ) {
		static_cast<idPlayer &>( entity ).ResetPresentationViewState( );
	}
}
} // namespace jkx
