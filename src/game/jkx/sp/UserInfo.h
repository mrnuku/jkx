#pragma once

namespace jkx {
// Both original ClientUserinfoChanged implementations reset out-of-range
// input to full health. OpenJK later clamps the low end to one instead.
constexpr int CampaignHandicap( int requested ) {
	return requested < 1 || requested > 100 ? 100 : requested;
}

// Academy ClientSpawn refills health, armor and Force together after
// Player_RestoreFromPrevLevel. Outcast retains the imported amounts.
constexpr bool CampaignSpawnRefill( bool academy, bool keepPrev ) {
	return academy && !keepPrev;
}

constexpr int CampaignSpawnHealth( int maximum, bool refill, bool carried, int health ) {
	return !refill && carried ? health : maximum;
}
}
