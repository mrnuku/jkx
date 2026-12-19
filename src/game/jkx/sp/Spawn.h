#pragma once

namespace jkx {
// Raven g_client.cpp keeps the nearest start independent of the random pool.
// An occupied nearest start must not make us reroll the next closest one.
struct campaignStarts_t {
	static constexpr int capacity		   = 128;
	int					 spots[ capacity ] = { };
	int					 count			   = 0;
	int					 first			   = -1;
	int					 nearest		   = -1;
	float				 nearestDistance   = 131072.0f * 131072.0f;
	bool				 sawStart		   = false;

	constexpr void Consider( int slot, bool named, float distanceSquared, bool occupied ) {
		if ( !sawStart ) {
			// When every start is blocked, retail only retries the first map
			// entry. A named destination is never a general-purpose fallback.
			first	 = named ? -1 : slot;
			sawStart = true;
		}
		if ( named ) {
			return;
		}
		if ( distanceSquared < nearestDistance ) {
			nearestDistance = distanceSquared;
			nearest			= slot;
		}
		if ( !occupied && count < capacity ) {
			spots[ count++ ] = slot;
		}
	}

	template<class Random> constexpr int Select( Random &random ) const {
		if ( !count ) {
			return first;
		}
		if ( count == 1 ) {
			return spots[ 0 ];
		}
		int selected = spots[ random.RandomInt( count ) ];
		if ( selected == nearest ) {
			// Reroll once near the previous origin. The second draw may repeat.
			selected = spots[ random.RandomInt( count ) ];
		}
		return selected;
	}
};
} // namespace jkx
