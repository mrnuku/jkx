#pragma once

namespace jkx {
constexpr bool BrushTeamProtected( bool siege, bool friendlyFire, int protectedTeam, int attackingTeam ) {
	return siege && !friendlyFire && protectedTeam != 0 && protectedTeam == attackingTeam;
}
}
