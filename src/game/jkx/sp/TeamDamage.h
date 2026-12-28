// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven G_Damage checks team health loss after protection. An accidental
// hit can still spend shields, and allies should react to nearby explosions.
constexpr bool TeamHealthDamage( bool sameTeam, bool playerTeam, bool playerVictim, bool self,
								 bool attackerTargetsVictim, bool radius ) {
	if ( !sameTeam ) {
		return true;
	}
	if ( !playerTeam ) {
		return false;
	}
	if ( playerVictim ) {
		return self || attackerTargetsVictim;
	}
	return !radius;
}

}
