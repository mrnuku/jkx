// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Objective.h"

static constexpr bool X7SagaAudience( ) {
	for ( int winner = 1; winner <= 2; ++winner ) {
		for ( int viewer = 1; viewer <= 2; ++viewer ) {
			const jkx::objectiveAudienceMP_t round = jkx::ObjectiveAudienceMP( winner, viewer, 0 );
			const jkx::objectiveAudienceMP_t goal  = jkx::ObjectiveAudienceMP( winner, viewer, 16 );
			if ( round.group != viewer || goal.group != winner || round.viewer != viewer || goal.viewer != viewer ||
				 round.won != ( winner == viewer ) || goal.won != round.won ) {
				return false;
			}
		}
	}
	return true;
}

static_assert( X7SagaAudience( ) );
