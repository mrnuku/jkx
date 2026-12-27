#pragma once

namespace jkx {
// NPC_Begin can assign TEAM_FREE even when a spawner had a team.
// Only actors without a session team retain their authored side.
constexpr int ObjectiveTeamJK3MP( bool hasSession, int session, int authored ) {
	return hasSession ? session : authored;
}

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
