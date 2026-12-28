// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct impactMark_t {
	float minimum;
	float maximum;
	int	  count	 = 1;
	int	  cull	 = 0;
	bool  rotate = false;

	constexpr float Diameter( float fraction ) const {
		return 2.0f * ( minimum + fraction * ( maximum - minimum ) );
	}

	constexpr bool Visible( float distanceSquared ) const {
		return !cull || distanceSquared <= cull * cull;
	}
};

// FX_BryarAltHitWall uses three different wall graphs for five charge levels.
// Only the lightest graph gives its decal a distance cutoff.
constexpr impactMark_t PistolMark( int power ) {
	return power >= 4	? impactMark_t{ 7.5f, 9.5f }
		   : power >= 2 ? impactMark_t{ 6.5f, 8.5f }
						: impactMark_t{ 5.5f, 7, 1, 1200 };
}
}
