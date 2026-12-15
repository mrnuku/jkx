#pragma once

namespace jkx {
// Raven g_active.cpp ClientAlterSpeed. Player speed is integral before the next modifier.
inline int ClientAlterSpeed( int style, bool saberAttack, bool spinning, bool saberInput, bool backward, bool running,
							 bool grounded ) {
	int speed = 250;
	if ( saberAttack && backward ) {
		speed = static_cast<int>( speed * ( style == 1 ? 0.75f : style == 2 ? 0.60f : 0.45f ) );
	} else if ( spinning ) {
		speed /= 2;
	} else if ( saberInput && ( style == 2 || style == 3 ) ) {
		speed = static_cast<int>( speed * ( style == 2 ? 0.85f : 0.70f ) );
	}
	if ( backward && running && grounded ) {
		speed = static_cast<int>( speed * 0.75f );
	}
	return speed;
}
} // namespace jkx
