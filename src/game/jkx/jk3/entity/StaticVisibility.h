// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_DrawMiscEnts uses the full frame diagonal in both modes. Campaign
// subtracts its square from squared distance, arena subtracts its length.
constexpr float StaticRangeSquaredJK3SP( float diagonalSquared ) {
	return 8192.0f * 8192.0f + diagonalSquared;
}

constexpr float StaticRangeSquaredJK3MP( float distanceCull, float diagonal ) {
	return ( distanceCull + diagonal ) * ( distanceCull + diagonal );
}

constexpr float StaticSampleOffsetJK3( float zOffset ) {
	return zOffset + 1.0f;
}

} // namespace jkx
