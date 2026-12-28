// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/PredictTrigger.h"

static_assert( jkx::PredictTriggerMP( true, 1, false, true, false ).push );
static_assert( jkx::PredictTriggerMP( true, 1, false, false, true ).push );
static_assert( jkx::PredictTriggerMP( true, 1, true, false, false ).teleport );
static_assert( !jkx::PredictTriggerMP( true, 1, true, false, false ).push );
static_assert( !jkx::PredictTriggerMP( true, 1, true, false, false ).items );
static_assert( !jkx::PredictTriggerMP( true, 0, true, false, false ).teleport );
static_assert( !jkx::PredictTriggerMP( false, 1, false, true, false ).teleport );
static_assert( !jkx::PredictTriggerMP( true, 1, false, false, false ).items );
static_assert( jkx::PredictTeleportBrushMP( 0 ) );
static_assert( !jkx::PredictTeleportBrushMP( 1 ) );
static_assert( jkx::PredictTeleportBrushMP( 128 ) );
static_assert( !jkx::PredictTeleportBrushMP( 129 ) );
static_assert( jkx::HyperspaceShadeMP( 255 ) == 1.0f && jkx::HyperspaceShadeMP( 256 ) == 0.0f );

constexpr bool CheckTriggerReplayMP( ) {
	jkx::triggerPredictionMP_t prediction;
	prediction.BeginMove( false );
	prediction.hyperspace = true;
	prediction.BeginMove( true );
	if ( !prediction.hyperspace ) {
		return false;
	}
	prediction.BeginMove( true );
	return !prediction.hyperspace;
}

static_assert( CheckTriggerReplayMP( ) );
