// Copyright (C) 2026 JKX
#pragma once

#include "../jk3mp/ExPhysics.h"
#include "../GameVariant.h"

namespace jkx {

enum class limbThink_t {
	Flight,
	Expire,
	Captured
};

// Academy replaces the think callback before the sight alert or the
// normal settled-piece lifetime draw. The pending think is still one frame away.
constexpr limbThink_t LimbThinkSP( gameVariant_t variant, bool heldByRancor, bool settled, int elapsed ) {
	if ( variant == gameVariant_t::JK3SP && heldByRancor ) {
		return limbThink_t::Captured;
	}
	return settled && elapsed > 1000 ? limbThink_t::Expire : limbThink_t::Flight;
}

constexpr int LimbLifetimeSP( bool vehicle, int roll ) {
	return ( vehicle ? 10000 : 5000 ) + roll;
}

// SP LimbThink routes the hands through EF_BOUNCE_HALF. The other
// parts are shrapnel. physicsBounce is not used by G_BounceMissile.
constexpr float LimbBounceSP( bool hand ) {
	return hand ? 0.5f : 0.25f;
}

constexpr bool LimbStopsSP( float normalZ, float outgoingZ ) {
	return normalZ > 0.7f && outgoingZ < 40.0f;
}

// LimbThink normally runs once per FRAMETIME. G_BounceMissile delays
// the next think for a stopped EF_BOUNCE_HALF piece.
constexpr int LimbThinkDelaySP( bool stopped, bool hand ) {
	return stopped && hand ? 500 : 100;
}

constexpr float LimbPitchSP( float pitch, bool protocolTorso ) {
	if ( protocolTorso ) {
		return pitch > 0.0f || pitch < -180.0f ? -90.0f : 90.0f;
	}
	return pitch > 90.0f || pitch < -90.0f ? 180.0f : 0.0f;
}

constexpr float FlatLimbAngle( float angle ) {
	return LimbPitchSP( angle, false );
}

// JK2MP G_RunMissile gets the first chance to rebound. Once it
// exhausts the count, G_RunObject can still meet a supporting plane.
constexpr bool LimbStopsJK2MP( float normalZ, float speedSquared ) {
	return normalZ > 0.2f && speedSquared < 40.0f * 40.0f;
}

constexpr bool LimbSlopeJK2MP( float normalZ, float gravityZ ) {
	return gravityZ < 0.0f && normalZ >= 0.7f;
}

constexpr exPhysics_t LimbPhysicsJK3MP( bool head, bool waist ) {
	return head ? exPhysics_t{ 0.08f, 1.4f } : waist ? exPhysics_t{ 0.1f, 1.2f } : exPhysics_t{ 0.09f, 1.3f };
}

}
