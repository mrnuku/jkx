#pragma once

namespace jkx {
// G_RefreshNextMap walks forward, wraps once and restarts if this is
// the only map for the game type. Installed ordinals may have gaps.
constexpr bool EarlierArenaMP( int current, int candidate, int best ) {
	if ( candidate < 0 || candidate == current ) {
		return false;
	}
	if ( best < 0 || ( candidate > current ) != ( best > current ) ) {
		return best < 0 || candidate > current;
	}
	return candidate < best;
}

constexpr bool RefreshArenaMP( bool loaded, bool automatic, bool changedMode, bool explicitRotation ) {
	return loaded && !explicitRotation && ( automatic || changedMode );
}
} // namespace jkx
