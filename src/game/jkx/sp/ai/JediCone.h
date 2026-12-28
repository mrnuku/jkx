// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both campaigns require the scripted enemy side, even when it differs
// from the opposing team returned by the native AI manager.
constexpr bool JediConeTargetSP( int enemyTeam, int candidateTeam, float dot ) {
	return candidateTeam == enemyTeam && dot >= 0.3f;
}

} // namespace jkx
