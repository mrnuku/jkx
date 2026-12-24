#pragma once

namespace jkx {

constexpr bool BobaDustHitJK3SP( float fraction ) {
	return fraction > 0.1f && fraction < 0.9f;
}

constexpr bool BobaSpookJK3SP( int remaining, float distanceSquared ) {
	return remaining > 3000 && distanceSquared < 2500.0f;
}

} // namespace jkx
