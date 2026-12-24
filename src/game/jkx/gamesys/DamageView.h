#pragma once

namespace jkx {
// CG_DamageFeedback makes the same blow more pronounced as health falls.
constexpr float DamageKick( int health, int damage ) {
	const float scaled = damage * ( health < 40 ? 1.f : 40.f / health );
	return scaled < 5 ? 5 : scaled > 10 ? 10 : scaled;
}

constexpr float DamageDeflection( int elapsed ) {
	if ( elapsed < 0 || elapsed >= 500 ) {
		return 0;
	}
	return elapsed < 100 ? elapsed / 100.f : ( 500 - elapsed ) / 400.f;
}
}
