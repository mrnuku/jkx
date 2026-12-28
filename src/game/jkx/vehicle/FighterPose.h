// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// The existing two pose bits describe independent VEH_WINGSOPEN and
// VEH_GEARSOPEN flags. A steep approach can open the gear before the
// wings have closed. The MP gun check still sees the wings in that case.
constexpr int fighterWings = 1;
constexpr int fighterGear  = 2;

constexpr bool FighterWingsOpenJK3( int pose ) {
	return ( pose & fighterWings ) != 0;
}

constexpr int InitialFighterPoseJK3( bool multiplayer ) {
	// Both start with BOTH_VS_IDLE. Only the MP initializer sets the gear flag.
	return multiplayer ? fighterGear : 0;
}

constexpr int FighterPoseJK3( int previous, bool landing, float fraction, bool hyperspace ) {
	if ( hyperspace ) {
		return previous & ~fighterWings;
	}
	if ( !landing ) {
		return FighterWingsOpenJK3( previous ) ? previous : fighterWings;
	}
	if ( fraction <= 0.4f ) {
		return previous | fighterGear;
	}
	// Only one animation can start per update. Retract existing gear first.
	return previous & fighterGear ? previous & ~fighterGear : previous & ~fighterWings;
}

enum class fighterClip_t {
	Idle,
	WingsOpen,
	WingsClose,
	GearOpen,
	GearClose,
	Unchanged
};

constexpr fighterClip_t FighterClipJK3( int previous, int pose ) {
	if ( previous < 0 ) {
		return fighterClip_t::Idle;
	}
	if ( previous == pose ) {
		return fighterClip_t::Unchanged;
	}
	if ( ( pose & fighterGear ) && !( previous & fighterGear ) ) {
		return fighterClip_t::GearOpen;
	}
	if ( FighterWingsOpenJK3( previous ) != FighterWingsOpenJK3( pose ) ) {
		return FighterWingsOpenJK3( pose ) ? fighterClip_t::WingsOpen : fighterClip_t::WingsClose;
	}
	return fighterClip_t::GearClose;
}

} // namespace jkx
