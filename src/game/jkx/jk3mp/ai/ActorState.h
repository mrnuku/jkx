#pragma once

namespace jkx {

// G_ForceSaberOn only draws a holstered weapon. The original MP
// Q3_SetSaberActive instead requests a toggle when state and input agree.
// Its caller still has to obey Cmd_ToggleSaber_f's combat locks.
constexpr bool RequestSaberJK3MP( bool automatic, bool active, bool lit, bool thrown, bool busy, bool gripped ) {
	if ( thrown ) {
		return false;
	}
	return automatic ? !lit : active == lit && !busy && ( lit || !gripped );
}

} // namespace jkx
