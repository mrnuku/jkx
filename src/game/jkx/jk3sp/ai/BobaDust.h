// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool BobaDustHitJK3SP( float fraction ) {
	return fraction > 0.1f && fraction < 0.9f;
}

constexpr bool BobaSpookJK3SP( int remaining, float distanceSquared ) {
	return remaining > 3000 && distanceSquared < 2500.0f;
}

// Both components of Raven's spook direction are always negative.
// The offset is deliberately not normalized before scaling by 400.
constexpr float BobaStepOffsetJK3SP( float draw ) {
	return ( draw * 0.5f - 1.5f ) * 400.0f;
}

} // namespace jkx
