// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// WP_BowcasterMainFire reduces each bolt's damage after making the volley odd.
constexpr int BowcasterDamageMP( int count ) {
	return 50 - ( count - 1 ) * 5;
}

constexpr bool BowcasterPerfectAim( gameVariant_t variant, int sightRank ) {
	return variant == gameVariant_t::JK3SP && sightRank >= 2;
}

constexpr float BowcasterSpeed( float random ) {
	return 1300.0f * ( 1.0f + 0.3f * random );
}
}
