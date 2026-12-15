#pragma once

namespace jkx {
// Q3_SetAggression writes the authored stat directly. Jedi combat applies its own bounds later.
constexpr bool ScriptAggression( int value ) {
	return value >= 1 && value <= 5;
}

// Raven G_Damage checks FL_UNDYING after damage and before Killed.
constexpr bool ScriptSurvives( int before, int after, bool undying, bool bypass ) {
	return before > 0 && after <= 0 && undying && !bypass;
}
}
