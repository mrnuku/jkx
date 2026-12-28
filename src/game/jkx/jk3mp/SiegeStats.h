// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool SiegeStatsDueJK3MP( int now, int &next ) {
	if ( next >= now ) {
		return false;
	}
	next = now + 1000;
	return true;
}

constexpr bool SiegeStatsViewerJK3MP( int side, int selected, bool statViewer ) {
	return statViewer && ( side == 1 || side == 2 ) && side == selected;
}

constexpr bool SiegeStatsPeerJK3MP( bool self, bool spectator, bool sameTeam, bool sameInstance ) {
	return !self && !spectator && sameTeam && sameInstance;
}

struct siegeStatsJK3MP_t {
	int spawn	= 0;
	int life	= 0;
	int health	= 0;
	int maximum = 0;
	int ammo	= 0;
	int weapon	= -1;
	int updated = -1;

	// CG_ParseSiegeExtendedDataEntry associates the ammo with the weapon
	// observed on receipt. An impossible reserve invalidates both bars.
	constexpr void Receive( int now, int slot, int limit ) {
		updated = now;
		weapon	= ammo >= 0 && ammo <= limit ? slot : -1;
	}

	constexpr bool Current( int now, int targetSpawn, int targetLife, int slot ) const {
		return updated >= 0 && updated <= now && now - updated <= 10000 && maximum > 0 && spawn == targetSpawn &&
			   life == targetLife && weapon >= 0 && weapon == slot;
	}
};

constexpr float SiegeBarWidthJK3MP( int value, int maximum ) {
	return maximum <= 0 || value >= maximum ? 50.0f : value <= 0 ? 0.0f : 50.0f * float( value ) / float( maximum );
}

} // namespace jkx
