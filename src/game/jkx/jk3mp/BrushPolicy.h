#pragma once

namespace jkx {
// G_Damage accepts MOD_ROCKET, MOD_ROCKET_HOMING and MOD_REPEATER_ALT,
// but none of their splash means. Other explosives have separate rules.
constexpr bool HeavyBrushHitMP( bool heavy, bool directOnly, bool detonated ) {
	return !heavy || !directOnly || !detonated;
}

constexpr bool BrushTeamProtected( bool protectedMode, bool friendlyFire, int protectedTeam, int attackingTeam,
								   int operatorTeam = 0 ) {
	return protectedMode && !friendlyFire && protectedTeam != 0 && protectedTeam == attackingTeam &&
		   ( !operatorTeam || protectedTeam == operatorTeam );
}
}
