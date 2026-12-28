// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct triggerTouchesMP_t {
	bool items;
	bool push;
	bool teleport;
};

// CG_PredictPlayerState interpolates demos and followed players. A free
// spectator can enter a teleporter but BG_TouchJumpPad rejects spectators.
constexpr triggerTouchesMP_t PredictTriggerMP( bool ownMove, int health, bool spectator, bool normal, bool floating ) {
	if ( !ownMove || health <= 0 ) {
		return { };
	}
	if ( spectator ) {
		return { false, false, true };
	}
	if ( normal || floating ) {
		return { true, true, true };
	}
	return { };
}

constexpr bool PredictTeleportBrushMP( int flags ) {
	// Only spectator-only brushes are withheld from the client. Academy's
	// FL_INACTIVE gates the server transfer, but the brush still participates
	// in CG_TouchTriggerPrediction before and after target_activate.
	return !( flags & 1 );
}

struct triggerPredictionMP_t {
	bool hyperspace = false;
	bool complete	= true;

	// cg.hyperspace accumulates over all movement commands in a prediction
	// pass. Only the server chooses a destination and moves the player.
	constexpr void BeginMove( bool last ) {
		if ( complete ) {
			hyperspace = false;
		}
		complete = last;
	}
};

constexpr float HyperspaceShadeMP( int time ) {
	return ( time & 255 ) / 255.0f;
}
} // namespace jkx
