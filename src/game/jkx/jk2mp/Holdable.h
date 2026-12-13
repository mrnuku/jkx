#pragma once

namespace jkx {
constexpr int useBactaImpulse = 60;

// G_ItemUsable and ItemUse_MedPack. A rejected use keeps the holdable.
constexpr int MedPackHeal( bool carried, int health, int maximum ) {
	if ( !carried || health <= 0 || health >= maximum ) {
		return 0;
	}
	return maximum - health < 100 ? maximum - health : 100;
}
}
