#pragma once

namespace jkx {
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
