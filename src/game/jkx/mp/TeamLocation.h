// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int	TEAM_LOCATION_LINK_DELAY = 200;
constexpr float TEAM_LOCATION_MAX_SQR	 = 3.0f * 8192.0f * 8192.0f;

// Raven CheckTeamStatus waits strictly longer than one second, including
// the first update after level start. Discard a deadline from a later clock.
constexpr int TEAM_LOCATION_UPDATE_TIME = 1000;

constexpr bool TeamStatusDueMP( int now, int next ) {
	return next == 0 ? now > TEAM_LOCATION_UPDATE_TIME : now >= next || next - now > TEAM_LOCATION_UPDATE_TIME + 1;
}

// OpenJK's Academy TeamplayInfoMessage allows a spectator the followed
// player's side only. A free camera never acquires a side this way.
constexpr bool TeamStatusFollowMP( bool academy, bool spectating, int recipient, int followed, int clients ) {
	return academy && spectating && followed >= 0 && followed < clients && followed != recipient;
}

constexpr int LocationColor( int count ) {
	return count < 0 ? 0 : count > 7 ? 7 : count;
}

// Both original Team_GetLocation loops visit the most recently linked marker
// first. Equal distances replace the previous match. Despite the editor note,
// neither game falls back to a closer location outside the PVS.
constexpr bool TeamLocationCandidate( float distanceSqr, float bestSqr, bool visible ) {
	return distanceSqr <= bestSqr && visible;
}

constexpr bool TeamLocationFitsChat( int nameLength, int messageLength, int locationLength ) {
	// Native chat carries a 128-byte name and restricts name + text to 239.
	return locationLength > 0 && nameLength + 3 + locationLength < 128 &&
		   nameLength + 3 + locationLength + messageLength < 240;
}

} // namespace jkx
