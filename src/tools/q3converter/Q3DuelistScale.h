// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// NPC_ParseParms applies non-default percentages in file order.
// Academy spaces locked opponents using their mean horizontal scale.
struct duelistScale_t {
	float x = 1.0f;
	float y = 1.0f;

	constexpr void Apply( bool horizontalX, bool horizontalY, int percent ) {
		if ( percent < 0 || percent == 100 ) {
			return;
		}
		if ( horizontalX ) {
			x = percent / 100.0f;
		}
		if ( horizontalY ) {
			y = percent / 100.0f;
		}
	}

	constexpr float LockOffset( ) const {
		const float scale = ( x + y ) * 0.5f;
		return scale != 0.0f ? 8.0f * ( scale - 1.0f ) : 0.0f;
	}
};
}
