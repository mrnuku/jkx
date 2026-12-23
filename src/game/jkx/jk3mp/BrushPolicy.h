#pragma once

namespace jkx {
constexpr bool BrushTeamProtected( bool protectedMode, bool friendlyFire, int protectedTeam, int attackingTeam,
								   int operatorTeam = 0 ) {
	return protectedMode && !friendlyFire && protectedTeam != 0 && protectedTeam == attackingTeam &&
		   ( !operatorTeam || protectedTeam == operatorTeam );
}
}
