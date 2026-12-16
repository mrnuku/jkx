#pragma once

namespace jkx {
constexpr int useShieldImpulse	   = 53;
constexpr int useSeekerImpulse	   = 63;
constexpr int useBactaImpulse	   = 60;
constexpr int useBinocularsImpulse = 61;
constexpr int useSentryImpulse	   = 62;

constexpr bool CanUseSentry( bool carried, bool deployed, bool alive, bool mounted ) {
	return carried && !deployed && alive && !mounted;
}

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
