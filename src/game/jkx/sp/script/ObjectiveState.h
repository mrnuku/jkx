// Copyright (C) 2026 JKX
#pragma once
#include "../../GameVariant.h"

namespace jkx {
enum objectiveAction_t {
	OBJECTIVE_HIDE,
	OBJECTIVE_SHOW,
	OBJECTIVE_SUCCEED,
	OBJECTIVE_MISSION_FAILED,
	OBJECTIVE_CLEAR_ALL,
	OBJECTIVE_FAIL,
	OBJECTIVE_SUCCEED_SILENT,
	OBJECTIVE_STATUS_TEXT
};

enum objectiveState_t {
	OBJECTIVE_VISIBLE  = 1,
	OBJECTIVE_COMPLETE = 2,
	OBJECTIVE_FAILED   = 4
};

// Raven G_WriteClientSessionData carries every Outcast objective. Academy
// starts each mission with fresh slots except for LIGHTSIDE_OBJ.
constexpr bool CarrySessionObjective( gameTitle_t campaign, bool lightside ) {
	return campaign == GAME_JK2 || ( campaign == GAME_JK3 && lightside );
}

// OBJ_SetPendingObjectives compares both display and status on player death.
constexpr bool PendingObjective( int state ) {
	return ( state & OBJECTIVE_VISIBLE ) && !( state & ( OBJECTIVE_COMPLETE | OBJECTIVE_FAILED ) );
}

constexpr int ObjectiveState( int previous, int action ) {
	switch ( action ) {
		case OBJECTIVE_HIDE:
			return previous & ~OBJECTIVE_VISIBLE;
		case OBJECTIVE_SHOW:
			return OBJECTIVE_VISIBLE;
		case OBJECTIVE_SUCCEED:
		case OBJECTIVE_SUCCEED_SILENT:
			return ( previous & OBJECTIVE_VISIBLE ) | OBJECTIVE_COMPLETE;
		case OBJECTIVE_FAIL:
			return ( previous & OBJECTIVE_VISIBLE ) | OBJECTIVE_FAILED;
		default:
			return previous;
	}
}
} // namespace jkx
