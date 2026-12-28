// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
enum class siegeAction_t {
	SKIP_TARGET,
	TRIGGER,
	UNDO,
	END
};

// Only Academy spawns info_siege_decomplete and target_siege_end.
// Neither acts as a relay or shares the objective's radar state.
constexpr siegeAction_t SiegeActionJK3MP( gameVariant_t variant, bool round, bool undo, bool end, int side,
										  int objective ) {
	if ( !round ) {
		return siegeAction_t::SKIP_TARGET;
	}
	if ( !undo && !end ) {
		return siegeAction_t::TRIGGER;
	}
	if ( variant != gameVariant_t::JK3MP || ( undo && end ) ) {
		return siegeAction_t::SKIP_TARGET;
	}
	if ( end ) {
		return siegeAction_t::END;
	}
	return side >= 1 && side <= 2 && objective >= 1 && objective <= 16 ? siegeAction_t::UNDO
																	   : siegeAction_t::SKIP_TARGET;
}

// The completion string has a single bit even if the same objective was
// triggered more than once. Only one undo counts until the next completion.
constexpr bool UndoSiegeGoalJK3MP( int &mask, int &completed, int objective, int final, bool ended ) {
	if ( ended || objective < 1 || objective > 16 ) {
		return false;
	}
	const int bit = 1 << ( objective - 1 );
	if ( !( mask & bit ) ) {
		return false;
	}
	mask &= ~bit;
	if ( final != -1 ) {
		--completed;
	}
	return true;
}
} // namespace jkx
