// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool BrushTeamProtected( bool protectedMode, bool friendlyFire, int protectedTeam, int attackingTeam,
								   int operatorTeam = 0 ) {
	return protectedMode && !friendlyFire && protectedTeam != 0 && protectedTeam == attackingTeam &&
		   ( !operatorTeam || protectedTeam == operatorTeam );
}

// Outcast makes an invincible brush immune even with explicit health.
// Academy only suppresses its default health when INVINCIBLE is set.
constexpr bool BrushTakesDamage( bool academy, int flags, int health ) {
	return health > 0 && ( academy || !( flags & 1 ) );
}

constexpr bool BrushPlayerUse( bool academy, int flags ) {
	return academy && ( flags & 128 );
}

constexpr int BrushBreakDelay( bool academy, bool used, float wait, float delay ) {
	// JK2MP BrushThink schedules only a use, in raw milliseconds. JK3MP
	// funcBBrushDie defers even lethal damage, and wait gates pain instead.
	return academy ? int( delay * 1000.0f ) : used ? int( wait ) : 0;
}
}
