// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The shipped PM_SaberLockBreak tests against zero. OpenJK later randomized the threshold.
constexpr bool SuperBreakJK3MP( int strength, int hits ) {
	return strength + hits > 0;
}

// A paired animation is identified by the two hilt families, orientation and side.
// Never send an animator index, which depends on the equipped model.
constexpr int PairedPoseJK3MP( int own, int other, bool top, bool alternate ) {
	return 1 + ( own * 3 + other ) * 4 + ( top ? 2 : 0 ) + ( alternate ? 1 : 0 );
}

constexpr int ReleasePoseJK3MP( int paired, int pose, bool won, bool superBreak, bool victory ) {
	if ( !paired && !superBreak ) {
		return won && victory ? pose : 7 + pose;
	}
	// Old single locks use the single/single super break. Both numbered
	// lock poses lead to the same set of four result animations.
	const int group = paired ? ( paired - 1 ) / 2 : ( pose <= 2 ? 1 : 0 );
	return 12 + group * 4 + ( superBreak ? 2 : 0 ) + ( won ? 1 : 0 );
}

constexpr int ReleaseHoldJK3MP( int result ) {
	// PM_SaberLockResultAnim holds a paired-style loser longer. The legacy
	// single/single animations go through PM_SaberLockLoseAnim instead.
	return result >= 20 && ( result & 3 ) == 2 ? 250 : 0;
}

constexpr bool DuelFallMP( int release ) {
	return release >= 5 && release <= 7;
}
}
