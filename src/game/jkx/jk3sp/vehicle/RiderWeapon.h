// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/Switch.h"
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// PM_WeaponOkOnVehicle admits a script-selected thermal. The mounted
// CG_Weapon_f and cycling paths still offer only the saber and blaster.
constexpr bool RiderRequestJK3SP( weapon_t weapon, bool locked ) {
	return weapon == weapon_t::WP_NONE ||
		   ( !locked &&
			 ( weapon == weapon_t::WP_SABER || weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_THERMAL ) );
}

// PM_CheckInVehicleSaberAttackAnim takes another weaponTime tick after
// PM_Weapon, even for the blaster. During alternate fire only that final
// tick runs, already represented by the native absolute deadline.
constexpr int RiderWeaponDeadlineJK3SP( int now, int deadline, int msec, bool alternate ) {
	if ( alternate || deadline <= now ) {
		return deadline;
	}
	return deadline - now > msec ? deadline - msec : now;
}

constexpr bool RiderSwitchJK3SP( weaponSwitch_t &change, int now, int msec, int current, int requested, int nextAttack,
								 bool alternate ) {
	if ( alternate ) {
		return false;
	}
	bool equip = false;
	if ( change.phase == weaponSwitchPhase_t::Drop ) {
		equip = change.FinishDrop( now );
	} else if ( current != requested ) {
		change.Begin( now, nextAttack, current == 1 );
	} else {
		change.Ready( now );
	}
	change.deadline = RiderWeaponDeadlineJK3SP( now, change.deadline, msec, false );
	return equip;
}
} // namespace jkx
