#pragma once

namespace jkx {

// Q3_SetSaberActive asks for a toggle when state and input agree. For
// dual and staff users a single lit blade satisfies neither predicate.
constexpr bool ScriptSaberToggleJK3MP( bool active, bool lit, bool partial ) {
	return !partial && active == lit;
}

// Model scale is an integer percentage for both client and entity state.
// Q3_SetScale truncates before the snapshot writer packs the low ten bits.
constexpr bool ScriptScaleJK3MP( float scale, int &percent ) {
	const float scaled = scale * 100.0f;
	if ( !( scaled >= -2147483648.0f && scaled < 2147483648.0f ) ) {
		return false;
	}
	percent = int( scaled );
	return true;
}

// G_ForceSaberOn only draws a holstered weapon in hand. Conversely,
// WP_DeactivateSaber can extinguish a thrown blade. Script requests
// still have to obey Cmd_ToggleSaber_f's combat locks.
constexpr bool RequestSaberJK3MP( bool automatic, bool active, bool lit, bool thrown, bool busy, bool gripped ) {
	if ( automatic ) {
		return active ? !lit && !thrown : lit;
	}
	return !thrown && ScriptSaberToggleJK3MP( active, lit, false ) && !busy && ( lit || !gripped );
}

} // namespace jkx
