// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Level three needs twice the reserve to start, but still spends only 30.
constexpr int GripReserveMP( int rank ) {
	return rank == 3 ? 60 : 30;
}

constexpr bool GripGaspMP( int rank, int elapsed, bool alive ) {
	return alive && rank > 1 && elapsed > 500;
}

constexpr bool GripSoundDueMP( int until, int now, int &deadline ) {
	if ( until <= now || deadline >= now ) {
		return false;
	}
	deadline = now + 1000;
	return true;
}

// ForceLightningDamage only refreshes the victim when less than 400 ms remain.
constexpr int ElectrifyTime( int now, int until ) {
	return until < now + 400 ? now + 800 : until;
}

// WP_ForcePowerStart charges the activation tick before ForcePowerRun.
constexpr bool RunLightning( int rank, bool held, bool busy, int now, int &energy, int &until, int &ready ) {
	if ( !until ) {
		if ( !held || busy || rank < 1 || rank > 3 || now < ready || energy < 25 ) {
			return false;
		}
		until = now + 500;
		--energy;
	} else if ( held && rank > 1 && now <= until ) {
		until = now + 500;
	}
	// WP_ForcePowersUpdate cancels a released button before WP_ForcePowerRun.
	if ( !held || now > until || energy < 25 ) {
		until = 0;
		ready = now + ( rank < 2 ? 3000 : 1500 );
		return false;
	}
	--energy;
	return true;
}

constexpr int LightningDamageMP( bool academy, bool melee, int rank, int damage ) {
	return academy && melee && rank == 3 ? 2 * damage : damage;
}

} // namespace jkx
