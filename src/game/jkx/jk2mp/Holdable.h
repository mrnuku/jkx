#pragma once

namespace jkx {
constexpr int useBactaImpulse = 60;
constexpr int useBinocularsImpulse = 61;

// ItemUse_Binoculars never consumes the pickup or replaces Disruptor zoom.
constexpr bool CanUseBinoculars( bool carried, bool ready, bool saber, bool scoped ) {
	return carried && ready && !saber && !scoped;
}

// G_ItemUsable and ItemUse_MedPack. A rejected use keeps the holdable.
constexpr int MedPackHeal( bool carried, int health, int maximum ) {
	if ( !carried || health <= 0 || health >= maximum ) {
		return 0;
	}
	return maximum - health < 100 ? maximum - health : 100;
}
}
