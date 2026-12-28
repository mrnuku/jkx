// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {
// G_Damage credits armor but caps the health part before rounding.
// player_die awards its bonus separately, never for a destroyed prop.
constexpr int WeaponDamageScoreSP( int health, int taken, int saved ) {
	if ( health <= 0 ) {
		return 0;
	}
	const unsigned amount = unsigned( taken > health ? health
									  : taken > 0	 ? taken
													 : 0 ) +
							unsigned( saved > 0 ? saved : 0 );
	return amount / 10 + ( amount % 10 != 0 );
}

constexpr int WeaponUseTimeSP( int &residual, int elapsed ) {
	const unsigned total =
		unsigned( residual >= 0 && residual < 1000 ? residual : 0 ) + unsigned( elapsed > 0 ? elapsed : 0 );
	residual = int( total % 1000 );
	return int( total / 1000 );
}

constexpr bool KeepMissionStatsSP( bool academy, bool clear ) {
	return academy && !clear;
}

void TrackWeaponUsageSP( idEntity *attacker, idEntity *inflictor, idEntity &victim, const char *damage, int points );
} // namespace jkx
