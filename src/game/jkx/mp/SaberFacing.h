// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WP_SaberCanBlock widens the guard against a thrown saber. Academy
// also applies that allowance to strikes with nonzero attack strength.
constexpr bool SaberBlockFacing( int rank, float facing, bool thrown, bool academy = false, int strength = 0,
								 bool posed = true ) {
	if ( rank < 1 || rank > 3 ) {
		return false;
	}
	const float threshold = rank == 3 ? ( academy && posed ? 0.3f : 0.05f ) : ( rank == 2 ? 0.6f : 0.9f );
	return facing > threshold - ( thrown || ( academy && strength ) ? 0.25f : 0.0f );
}
}
