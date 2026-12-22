#pragma once

namespace jkx {

// G_ForceSaberOn only draws a holstered weapon in hand. Conversely,
// WP_DeactivateSaber can extinguish a thrown blade. The original MP
// Q3_SetSaberActive instead requests a toggle when state and input agree.
// Its caller still has to obey Cmd_ToggleSaber_f's combat locks.
constexpr bool RequestSaberJK3MP( bool automatic, bool active, bool lit, bool thrown, bool busy, bool gripped ) {
	if ( automatic ) {
		return active ? !lit && !thrown : lit;
	}
	return !thrown && active == lit && !busy && ( lit || !gripped );
}

} // namespace jkx
