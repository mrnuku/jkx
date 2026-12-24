#pragma once

#include "../GameVariant.h"

namespace jkx {
enum class disruptorTarget_t {
	SOLID,
	ACTOR,
	MODEL,
	MOVER,
	GALAK_MECH
};

// Only the secondary sniper miss produces a smoke ribbon. MP reuses
// the same event for primary wall hits with the weapon bit set.
constexpr bool DisruptorSmokeHit( gameVariant_t variant, disruptorTarget_t target, bool damageable ) {
	// The response classifier groups glass brushes with moving brushes.
	if ( damageable || variant == gameVariant_t::NONE || target == disruptorTarget_t::MOVER ) {
		return false;
	}
	return target != disruptorTarget_t::MODEL || variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

constexpr int DISRUPTOR_SMOKE_SEGMENTS = 16;
constexpr int DISRUPTOR_SMOKE_MS	   = 4000;

// Evaluate the stationary cubic relative to the contact. Control points
// are four units along the normal, then four and twelve units up.
constexpr float DisruptorSmokeOffset( float normal, float up, float t ) {
	const float u = 1.0f - t;
	return 3.0f * t * u * ( 4.0f * normal + ( 4.0f * u + 12.0f * t ) * up ) + t * t * t * ( normal + 28.0f * up );
}

constexpr float DisruptorSmokeColor( float wave, float t ) {
	return t == 0.0f ? 0.0f : 0.2f * ( 1.0f - wave ) * ( 1.0f - t );
}

// Raven's scope spends a trace on the contact even if damage is rejected.
// In SP misc_model_breakable is explicitly separate from brush movers.
constexpr bool DisruptorThrough( gameVariant_t variant, disruptorTarget_t target, bool damageable ) {
	switch ( variant ) {
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			return target == disruptorTarget_t::ACTOR && damageable;
		case gameVariant_t::JK2SP:
		case gameVariant_t::JK3SP:
			if ( target == disruptorTarget_t::MOVER ) {
				return variant == gameVariant_t::JK2SP;
			}
			return target != disruptorTarget_t::GALAK_MECH && ( damageable || target == disruptorTarget_t::MODEL );
		default:
			return false;
	}
}

constexpr int DisruptorDamageMP( bool alternate, int charge, bool siege ) {
	// DISRUPTOR_ALT_DAMAGE - 30 + count. Siege raises the count ceiling
	// at charge time, but only primary fire has a different base damage.
	return alternate ? 70 + charge : ( siege ? 50 : 30 );
}

constexpr bool DisruptorSegmented( gameVariant_t variant ) {
	// Academy SP emits a single sniper beam after the trace loop.
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

// Each 64-unit interval has a ring at its start, including the muzzle.
// The arena event draws up to the last ring, not past it to the impact.
constexpr int ConcussionRings( float distance ) {
	const int intervals = int( distance / 64.0f );
	return distance <= 0.0f ? 0 : intervals + ( distance > intervals * 64.0f );
}

constexpr float ConcussionBeamLength( bool arena, float distance ) {
	const int rings = ConcussionRings( distance );
	return arena && rings ? ( rings - 1 ) * 64.0f : distance;
}
} // namespace jkx
