// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_ValidateSiegeClassForTeam retains a legal name. Otherwise Raven
// keeps the last matching archetype, falling back to the first class.
struct siegeClassMatch_t {
	int slot = 0;

	constexpr bool Consider( int candidate, bool sameName, int previousRole, int role ) {
		if ( sameName || !slot || ( previousRole >= 0 && role == previousRole ) ) {
			slot = candidate;
		}
		return sameName;
	}
};
}
