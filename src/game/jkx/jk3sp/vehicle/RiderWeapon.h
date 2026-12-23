#pragma once

#include "../../weapon/Switch.h"

namespace jkx {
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
