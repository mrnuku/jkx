// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int StaffCycleJK3SP( int mask, int all, int manual, bool inFlight ) {
	// The first press relights the main blade alone. Thereafter each
	// spare changes independently, including mixed states from saberBlade.
	if ( inFlight || !manual ) {
		return mask;
	}
	return ( mask & 1 ) ? ( mask ^ ( all & ~1 ) ) | ( mask & ~manual ) : mask | 1;
}

struct saberCycleSP_t {
	int primary;
	int offhand;
};

constexpr saberCycleSP_t DualCycleJK3SP( int first, int second, int allFirst, int allSecond, int manualFirst,
										 int manualSecond, bool inFlight ) {
	if ( second & manualSecond ) {
		return { first, second & ~manualSecond };
	}
	if ( !( first & manualFirst ) ) {
		return { inFlight ? first : allFirst, second };
	}
	return { first, allSecond };
}

constexpr saberCycleSP_t ImmersedSabersJK3SP( int first, int second, bool firstWaterproof, bool secondWaterproof ) {
	return { firstWaterproof ? first : 0, secondWaterproof ? second : 0 };
}

constexpr bool CinematicSaberPoseJK3( bool cinematicOrder, bool cin16, bool cin17 ) {
	return cinematicOrder && ( cin16 || cin17 );
}

constexpr bool SaberLiquidBlocksSP( bool academy, bool onInWater ) {
	return !academy || !onInWater;
}
} // namespace jkx
