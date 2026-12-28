// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ARMOR_EFFECT_TIME is 500 ms in both campaigns. Negative values disable
// the corresponding contact in the joint-relative shield material.
constexpr float ShieldPhaseSP( int now, int hit ) {
	return hit < 0 || now < hit || now - hit >= 500 ? -1.0f : ( now - hit ) / 500.0f;
}

enum class shieldImpactSP_t {
	Keep,
	Clear,
	Hit
};

// CheckArmor returns zero for one-point damage even when armor was
// spent. Outcast clears the old pulse on that result. Academy keeps
// it, but explicitly cancels a protected hit that exhausted the armor.
constexpr shieldImpactSP_t ShieldImpactSP( bool academy, bool absorbed, int remaining ) {
	if ( !absorbed ) {
		return academy ? shieldImpactSP_t::Keep : shieldImpactSP_t::Clear;
	}
	return academy && remaining <= 0 ? shieldImpactSP_t::Clear : shieldImpactSP_t::Hit;
}
}
