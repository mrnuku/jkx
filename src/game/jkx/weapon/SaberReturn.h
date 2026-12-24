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

} // namespace jkx
