// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float FlinchChanceSP( float ordinary, bool academy, bool ally, bool playerSaberDuel, bool desann,
								bool protocol, bool gas, int rank, int captain ) {
	if ( ally ) {
		return 1.1f;
	}
	// Academy lets skilled saber users absorb some player hits without flinching.
	float chance = ordinary;
	if ( academy && playerSaberDuel ) {
		chance = 1.05f - rank / static_cast<float>( captain );
	} else if ( protocol || ( academy && gas ) ) {
		chance = 1.0f;
	}
	return desann ? chance * 0.5f : chance;
}

constexpr float GalakFlinchChanceSP( int health, int damage ) {
	return health > 200 && damage < 100 ? 0.05f : ( 200.0f - health ) / 100.0f + damage / 50.0f;
}

constexpr bool JawaFleeCueJK3( int draw, int now, int blockedUntil, int voiceUntil ) {
	return draw == 0 && blockedUntil < now && voiceUntil <= now;
}

} // namespace jkx
