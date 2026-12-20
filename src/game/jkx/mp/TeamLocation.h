#pragma once

namespace jkx {

constexpr int	TEAM_LOCATION_LINK_DELAY = 200;
constexpr float TEAM_LOCATION_MAX_SQR	 = 3.0f * 8192.0f * 8192.0f;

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
