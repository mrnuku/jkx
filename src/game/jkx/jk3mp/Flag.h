#pragma once

namespace jkx {
constexpr int ctfFlagBonus	   = 10;
constexpr int ctfRecoveryBonus = 10;

constexpr int ctfFragCarrierBonus	 = 20;
constexpr int ctfDangerProtectBonus	 = 5;
constexpr int ctfFlagDefenseBonus	 = 10;
constexpr int ctfCarrierProtectBonus = 2;

// Team_TouchOurFlag excludes the scorer from both assists.
constexpr int CaptureBonusJK3MP( bool capturer, int now, int returned, int fraggedCarrier ) {
	if ( capturer ) {
		return 100;
	}
	int points = 25;
	if ( now - returned < 10000 ) {
		points += 10;
	}
	if ( now - fraggedCarrier < 10000 ) {
		points += 10;
	}
	return points;
}
}
