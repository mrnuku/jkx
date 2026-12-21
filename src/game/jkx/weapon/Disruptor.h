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
} // namespace jkx
