// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_SaberDrop marks the saber as returning before starting its gravity trajectory.
constexpr bool SaberPulseSP( bool arena, bool local, int health, bool returning, bool dropped, bool unlit ) {
	return !arena && local && health > 0 && ( returning || dropped ) && unlit;
}

// Arena CG_ManualEntityRender sets bolt3 only for a non-spinning
// return. The guiding hand remains visible on both flight legs.
constexpr bool SaberPulseMP( bool returning, bool spinning ) {
	return returning && !spinning;
}

constexpr float SaberPulseStrength( float wave ) {
	return wave * 0.08f + 0.1f;
}

// CG_AddRefEntWithTransportEffect and CG_General iterate -4 through 9
// along the negative hilt axis. Slot zero is the model itself.
constexpr float SaberGlowOffset( int slot ) {
	return float( 5 - slot );
}

constexpr float SaberGlowStrength( int slot, bool bubble, float pulse ) {
	return slot == 0 ? int( pulse * 255 ) / 255.0f : slot == 15 && bubble ? 1.0f : pulse;
}

} // namespace jkx
