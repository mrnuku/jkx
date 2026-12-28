// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool MusicBattleSP( bool allied, bool neutral, bool attacksAlly, bool attacksPlayer, bool confused,
							  bool weaponBusy, bool inactiveSaber ) {
	if ( allied || ( neutral && !attacksAlly ) ) {
		return false;
	}
	// An unlit Jedi fighting somebody else doesn't set the player's score.
	return ( attacksPlayer && !confused ) || ( weaponBusy && ( !inactiveSaber || attacksPlayer ) );
}

enum class musicRange_t {
	Outside,
	Trace,
	Battle
};

constexpr musicRange_t MusicRangeSP( int lastShotTime, int now, int distanceSquared ) {
	// G_DynamicMusicUpdate subtracts the current clock from the shot stamp.
	// Past shots therefore bypass the spherical test even after ten seconds.
	if ( lastShotTime && lastShotTime - now < 10000 ) {
		return musicRange_t::Battle;
	}
	return distanceSquared > 2048 * 2048   ? musicRange_t::Outside
		   : distanceSquared > 1024 * 1024 ? musicRange_t::Trace
										   : musicRange_t::Battle;
}
}
