// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_WeaponLightsaber owns its own move transitions. For the other
// weapons only firing commits a positive cooldown, not holding a charge.
constexpr bool WeaponChangeReady( int now, int nextAttack, bool saber ) {
	return saber || now >= nextAttack;
}

enum class weaponSwitchPhase_t {
	Ready,
	Drop,
	Raise
};

// PM_BeginWeaponChange starts a drop once. PM_FinishWeaponChange samples
// the latest requested weapon, even if it is the one being put away.
struct weaponSwitch_t {
	weaponSwitchPhase_t phase	 = weaponSwitchPhase_t::Ready;
	int					deadline = 0;

	constexpr bool Due( int now ) const {
		return phase != weaponSwitchPhase_t::Ready && now >= deadline;
	}

	constexpr bool Begin( int now, int nextAttack, bool saber, bool carryOvershoot = false ) {
		if ( phase == weaponSwitchPhase_t::Drop ||
			 ( phase == weaponSwitchPhase_t::Ready && !WeaponChangeReady( now, nextAttack, saber ) ) ) {
			return false;
		}
		// A second change during raising adds to the remaining weaponTime.
		const bool retain = phase == weaponSwitchPhase_t::Raise && ( carryOvershoot || deadline > now );
		deadline		  = ( retain ? deadline : now ) + 200;
		phase			  = weaponSwitchPhase_t::Drop;
		return true;
	}

	constexpr bool FinishDrop( int now, bool carryOvershoot = false ) {
		if ( phase != weaponSwitchPhase_t::Drop || !Due( now ) ) {
			return false;
		}
		// Both arena games and Outcast's ordinary weapons add to signed
		// weaponTime. Academy SP and Outcast SP sabers clamp it to zero.
		deadline = ( carryOvershoot ? deadline : now ) + 250;
		phase	 = weaponSwitchPhase_t::Raise;
		return true;
	}

	constexpr bool Ready( int now ) {
		if ( phase == weaponSwitchPhase_t::Raise && Due( now ) ) {
			phase	 = weaponSwitchPhase_t::Ready;
			deadline = 0;
		}
		return phase == weaponSwitchPhase_t::Ready;
	}

	constexpr void Shift( int deltaMsec ) {
		if ( phase != weaponSwitchPhase_t::Ready ) {
			deadline += deltaMsec;
		}
	}
};
} // namespace jkx
