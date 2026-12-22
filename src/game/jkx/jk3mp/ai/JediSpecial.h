#pragma once

namespace jkx {
// Jedi_CheckCloak leaves the previous state alone on the exact pain deadline.
constexpr bool JediCloakStateJK3MP( bool cloaked, bool lit, bool flying, int remaining ) {
	return !lit && !flying && ( remaining < 0 || ( !remaining && cloaked ) );
}

constexpr bool JediAmbushRangeJK3MP( float height, float horizontalSquared, bool insideCone ) {
	return height > 0 && height <= 512 &&
		   ( horizontalSquared <= 4096 || ( horizontalSquared <= 147456 && insideCone ) );
}

constexpr bool JediVictoryWalkJK3MP( bool chase, float horizontalSquared ) {
	return chase && horizontalSquared > 4096;
}
}
