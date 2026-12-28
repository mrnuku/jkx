// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SET_ENDFRAME still sets TID_ANIM_BOTH on the server, despite the
// unsupported frame renderer. Only a paired assignment aliases that ID.
constexpr int AssignFrameTaskJK3MP( int serial, int &upper, int &lower ) {
	if ( upper == lower ) {
		upper = lower = 0;
	}
	do {
		serial = serial == 0x7fffffff ? 1 : serial + 1;
	} while ( serial == upper || serial == lower );
	return serial;
}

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

// Raven writes a ten-bit unsigned value. Zero tells CG_Player to
// use the unscaled mesh. Converted NPC joints can already include the
// authored profile scale, so replace that scale rather than multiplying it.
constexpr int ModelScaleBitsJK3MP( int percent ) {
	return percent & 1023;
}

constexpr float ModelScaleFactorJK3MP( int percent, float baked ) {
	const int packed = ModelScaleBitsJK3MP( percent );
	return float( packed ? packed : 100 ) / ( baked > 0.0f ? 100.0f * baked : 100.0f );
}

// Standalone idEntity event, outside the inherited SDK event range.
// Do not insert this before EVENT_MAXEVENTS (derived IDs are on the wire).
constexpr int EVENT_MODEL_SCALE_JK3MP = 254;

enum class ignitionJK3MP_t {
	Reject,
	Ignite,
	CancelTaunt
};

// G_ForceSaberOn bypasses the tactical hand gate without ending a taunt.
// WP_ActivateSaber cancels a long taunt *instead of* testing Grip.
constexpr ignitionJK3MP_t SaberIgnitionJK3MP( bool forceOn, bool taunting, int remaining, bool gripped ) {
	if ( !forceOn && taunting && remaining > 200 ) {
		return ignitionJK3MP_t::CancelTaunt;
	}
	return !forceOn && gripped ? ignitionJK3MP_t::Reject : ignitionJK3MP_t::Ignite;
}

// G_ForceSaberOn only draws a holstered weapon in hand. Conversely,
// WP_DeactivateSaber can extinguish a thrown blade. Script requests
// still have to obey Cmd_ToggleSaber_f's combat locks.
constexpr bool RequestSaberJK3MP( bool automatic, bool active, bool lit, bool thrown, bool busy, bool gripped,
								  bool forceOn = true ) {
	if ( automatic ) {
		return active ? !lit && ( !forceOn || !thrown ) : lit;
	}
	return !thrown && ScriptSaberToggleJK3MP( active, lit, false ) && !busy && ( lit || !gripped );
}

} // namespace jkx
