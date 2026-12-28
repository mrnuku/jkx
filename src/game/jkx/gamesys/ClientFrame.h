// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// P_DamageFeedback sends one byte for all hits, including shield loss.
// Saturate before adding so a lethal scripted hit cannot wrap the total.
constexpr int FrameDamage( int total, int damage, int armor ) {
	if ( damage > 0 ) {
		total += damage < 255 - total ? damage : 255 - total;
	}
	if ( armor > 0 ) {
		total += armor < 255 - total ? armor : 255 - total;
	}
	return total;
}

constexpr bool ClientWorldEffects( bool multiplayer, bool spectator, bool intermission ) {
	return !multiplayer || ( !spectator && !intermission );
}
}
