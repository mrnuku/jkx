// Copyright (C) 2026 JKX
#pragma once
#include "../mp/ForceEligibility.h"

namespace jkx {
// PM_Weapon resets saberHolstered on switching away from a saber.
// WP_ForcePowerUsable checks that field, not the current weapon slot.
constexpr bool RestrictHiltJK3MP( bool equipped, bool lit, bool partial ) {
	return !equipped || ( lit && !partial );
}

// Academy rejects Grip outright before the saber-special check and
// before paying for the cast. Outcast converts it in DoGripAction.
constexpr bool GripAbsorbedJK3MP( const forceUseMP_t &caster, int power, bool ysalamiri, int absorbUntil, int now ) {
	return caster.academy && power == forceLoadout_t::Grip && !ysalamiri && caster.CanUseFPNow( power ) &&
		   absorbUntil > 0 && absorbUntil >= now;
}

} // namespace jkx
