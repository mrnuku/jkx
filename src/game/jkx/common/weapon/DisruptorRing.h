// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/Disruptor.h"

namespace jkx {
enum class impactRing_t {
	NONE,
	WALL,
	MISS,
	HIT
};

// SP uses alt_hit for damageable contacts and moving or breakable
// scenery. MP sends the ordinary hit event instead: flesh for a client,
// wall for other damageable entities, nothing on an inert mover.
constexpr impactRing_t DisruptorRing( gameVariant_t variant, disruptorTarget_t target, bool damageable, bool scoped ) {
	if ( variant == gameVariant_t::NONE ) {
		return impactRing_t::NONE;
	}
	const bool arena = variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
	if ( scoped && DisruptorSmokeHit( variant, target, damageable ) ) {
		return impactRing_t::MISS;
	}
	if ( scoped && !arena ) {
		return impactRing_t::HIT;
	}
	if ( scoped && !damageable ) {
		return impactRing_t::NONE;
	}
	return damageable && ( !arena || target == disruptorTarget_t::ACTOR ) ? impactRing_t::NONE : impactRing_t::WALL;
}
}
