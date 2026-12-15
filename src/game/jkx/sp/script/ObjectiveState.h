#pragma once

namespace jkx {
enum objectiveAction_t {
	OBJECTIVE_HIDE,
	OBJECTIVE_SHOW,
	OBJECTIVE_SUCCEED,
	OBJECTIVE_MISSION_FAILED,
	OBJECTIVE_CLEAR_ALL
};

enum objectiveState_t {
	OBJECTIVE_VISIBLE  = 1,
	OBJECTIVE_COMPLETE = 2
};

constexpr int ObjectiveState( int previous, int action ) {
	switch ( action ) {
		case OBJECTIVE_HIDE:
			return previous & ~OBJECTIVE_VISIBLE;
		case OBJECTIVE_SHOW:
			return OBJECTIVE_VISIBLE;
		case OBJECTIVE_SUCCEED:
			return previous | OBJECTIVE_COMPLETE;
		default:
			return previous;
	}
}
} // namespace jkx
