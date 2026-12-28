// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both SP clients divide the level clock directly. Don't subtract a match
// start offset, wrap minutes at an hour, or count time spent in the menu.
struct campaignClock_t {
	int minutes;
	int seconds;

	explicit constexpr campaignClock_t( int time ) : minutes( time / 60000 ), seconds( time / 1000 % 60 ) {
	}
};
} // namespace jkx
