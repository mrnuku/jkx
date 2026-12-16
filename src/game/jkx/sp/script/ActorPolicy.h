#pragma once

namespace jkx {
// Q3_SetAggression writes the authored stat directly. Jedi combat applies its own bounds later.
constexpr bool ScriptAggression( int value ) {
	return value >= 1 && value <= 5;
}

// Both SP versions of Q3_SetSolid preserve the movement mask for SFB_NOTSOLID spawns.
constexpr int NonSolidClipMask( int mask, int body, bool npc, int spawnFlags ) {
	constexpr int notSolid = 64;
	return npc && !( spawnFlags & notSolid ) ? mask & ~body : mask;
}

// Raven G_Damage checks FL_UNDYING after damage and before Killed.
constexpr bool ScriptSurvives( int before, int after, bool undying, bool bypass ) {
	return before > 0 && after <= 0 && undying && !bypass;
}
}
