// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// G_UpdateForceSightBroadcasts stops at the first in-range Sight user,
// including when that user's FOV misses. Select before testing the angles.
struct sightRecipientMP_t {
	int slot  = -1;
	int score = 0;

	constexpr void Consider( int client, int points, int lone, float distanceSquared ) {
		if ( distanceSquared > 1500.0f * 1500.0f ) {
			return;
		}
		// Academy SortRanks puts the single Power Duel contender first.
		// Keep slot order for equal scores, as in the initial client list.
		if ( slot < 0 || client == lone ||
			 ( slot != lone && ( points > score || ( points == score && client < slot ) ) ) ) {
			slot  = client;
			score = points;
		}
	}
};

// InFieldOfVision compares each AngleMod axis separately, including the edges.
constexpr bool BroadcastAxisMP( float delta ) {
	return ( delta >= -50.0f && delta <= 50.0f ) || delta >= 310.0f || delta <= -310.0f;
}

constexpr bool BroadcastFovMP( float pitchDelta, float yawDelta ) {
	return BroadcastAxisMP( pitchDelta ) && BroadcastAxisMP( yawDelta );
}

// Outcast accepts the range boundary. Academy's restored OpenJK
// Master mode uses a strict squared-distance comparison.
constexpr bool MasterRangeMP( bool academy, float distanceSquared ) {
	constexpr float limit = 2500.0f * 2500.0f;
	return academy ? distanceSquared < limit : distanceSquared <= limit;
}

} // namespace jkx
