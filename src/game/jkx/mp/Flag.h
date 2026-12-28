// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int ctfFlagBonus	   = 10;
constexpr int ctfRecoveryBonus = 10;

constexpr int ctfFragCarrierBonus	 = 20;
constexpr int ctfDangerProtectBonus	 = 5;
constexpr int ctfFlagDefenseBonus	 = 10;
constexpr int ctfCarrierProtectBonus = 2;

// Both releases give precedence to a return, even for the scorer. JK3MP
// follows OpenJK's separate windows and excludes the scorer from both.
// Raven compares the timestamps directly, including zero on a young map.
constexpr int CaptureAssistsMP( bool academy, bool capturer, int now, int returned, int fraggedCarrier ) {
	if ( academy && capturer ) {
		return 0;
	}
	const bool recovered = now - returned < 10000;
	const bool fragged	 = now - fraggedCarrier < 10000;
	return int( recovered ) + int( fragged && ( academy || !recovered ) );
}

constexpr int CaptureBonusMP( bool capturer, int assists ) {
	return ( capturer ? 100 : 25 ) + assists * 10;
}

constexpr bool CarrierDangerMP( int now, int hurt ) {
	// Team_FragBonuses repeats the danger test in the old skull branch
	// without the first test's carrier exclusion. Both paths award once.
	return hurt != 0 && now - hurt < 8000;
}

constexpr bool WithinDefenseRadiusMP( float distanceSquared ) {
	return distanceSquared < 1000.0f * 1000.0f;
}
}
