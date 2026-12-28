// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_CanJumpToEnemyVeh rechecks side input and elevation even while the
// previous alignment is good. Reversing strafe does not reverse the throw.
constexpr int SavedJumpSideJK3( int now, int until, float dot, int side, float height ) {
	return side && height > -50.0f && height < 50.0f && now < until ? ( dot > 0 ? 1 : dot < 0 ? -1 : 0 ) : 0;
}

// The displaced pilot need not have chosen the boarder as its own enemy.
// A later driver must never inherit the throw or receive credit for the kill.
constexpr bool TransferDriverJK3( int expected, int actual, bool occupied ) {
	return occupied && expected == actual;
}
}
