// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/Switch.h"

class idActor;

namespace jkx {
bool ConsumeWalkerShotSP( idActor &driver, bool side, bool alt );

enum class walkerExit_t {
	Keep,
	Select,
	Unarmed
};

// CG_ChangeWeapon checks possession and weapon lock, but allows an empty
// pistol or blaster. Only Academy explicitly requests WP_NONE as fallback.
constexpr walkerExit_t WalkerExitSP( bool academy, bool ownsGun, bool locked ) {
	if ( locked ) {
		return walkerExit_t::Keep;
	}
	if ( ownsGun ) {
		return walkerExit_t::Select;
	}
	return academy ? walkerExit_t::Unarmed : walkerExit_t::Keep;
}

constexpr bool WalkerFirstPersonSP( bool academy, bool ownsGun, bool autoFirst ) {
	return !academy || ( ownsGun && autoFirst );
}

constexpr bool WalkerAmmoAvailableSP( int reserve, int cost ) {
	return reserve == -1 || reserve >= cost;
}

// CLASS_ATST suppresses the ordinary gun poses, but both PM_Weapon paths
// still run the drop and raise timers and sample the latest bank at drop end.
constexpr bool WalkerBankReadySP( weaponSwitch_t &change, bool &active, bool selected, int now, int nextShot,
								  bool academy ) {
	if ( selected != active ) {
		change.Begin( now, nextShot, false, !academy );
	}
	if ( change.FinishDrop( now, !academy ) ) {
		active = selected;
		return false;
	}
	// Raising returns to idle and consumes this command in both campaigns.
	const bool idle = change.phase == weaponSwitchPhase_t::Ready;
	return change.Ready( now ) && idle && now >= nextShot;
}

constexpr int ATSTMuzzle( float horizontalSquared, bool blaster, bool charger, bool alternate ) {
	if ( horizontalSquared <= 640.0f * 640.0f ) {
		return 1;
	}
	return charger && ( alternate || !blaster ) ? 4 : blaster ? 3 : 0;
}

constexpr int WalkerBarrelSP( bool side, bool alternate ) {
	return ( side ? 3 : 1 ) + ( alternate ? 1 : 0 );
}

constexpr int WalkerRefireSP( bool side, bool alternate, int delay ) {
	if ( delay < 0 ) {
		return side ? ( alternate ? 1000 : 400 ) : ( alternate ? 150 : 200 );
	}
	return delay <= 10000 ? delay : 0;
}

// PM_Weapon compensates slowed game time only on a paid shot. Academy's
// second branch also accepts a script-locked player and an active Rage.
constexpr int WalkerShotTimeSP( int delay, float scale, bool academy, bool speed, bool rage, bool locked ) {
	const bool compensate = academy ? speed || rage : speed && !locked;
	return compensate && scale > 0.0f && scale < 1.0f ? int( delay * scale ) : delay;
}
} // namespace jkx
