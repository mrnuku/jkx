// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_Player predicts campaign muzzle positions 75 ms ahead on the horizontal plane.
constexpr float MuzzleAdvanceJK3SP( float velocity ) {
	return velocity * 0.075f;
}

// PM_RocketLock retains a vehicle lock across hits on non-client entities.
// Only an empty trace uses the 500 ms grace period. The packed powerup check clears immediately.
constexpr bool DropVehicleLockJK3MP( bool breakLock, bool missed, int now, int deadline ) {
	return breakLock || ( missed && now > deadline );
}

// PM_RocketLock freezes the HUD only on an empty ray. A wall or another
// prospective target leaves the current clock alone. G_VehWeaponFire still
// uses the original acquisition time when the trigger is released.
constexpr bool FreezeVehicleLockJK3MP( bool missed, bool frozen, bool refreshed ) {
	return !refreshed && ( missed || frozen );
}

// FireVehicleWeapon leaves a lock intact through a rejected volley or a
// shot from the other, unguided bank. Linked missiles share one lock.
constexpr bool ConsumeVehicleLockJK3MP( bool homing, int launched ) {
	return homing && launched != 0;
}

// CG_DrawRocketLocking selects the secondary clock only while charging alt.
constexpr int VehicleLockBankJK3MP( int target, int charging ) {
	return target == -1 ? 0 : charging == 2 ? 2 : 1;
}

constexpr float VehicleOriginHeightJK3( float feet ) {
	return feet + 24.0f;
}

// PM_Weapon consumes time before checking the trigger. Keep the fractional
// tick on sustained fire, but never bank unused time across an idle interval.
constexpr int VehicleWeaponTimeJK3MP( int remaining, int elapsed ) {
	return remaining > 0 ? remaining - elapsed : 0;
}

constexpr bool CheapWeaponFireJK3MP( int &remaining, int slot, bool speeder, bool pilotGun ) {
	if ( remaining > 0 ) {
		return false;
	}
	if ( !slot ) {
		remaining = 0;
		return false;
	}
	// G_CheapWeaponFire can reject a speeder's primary only after PM_Weapon
	// has consumed the attempt. This clock is shared by the two banks.
	remaining += 100;
	return slot == 2 || !speeder || pilotGun;
}

constexpr bool RechargeRoundJK3( int now, int last, int interval, int ammo, int maximum ) {
	return interval > 0 && ammo < maximum && now - last >= interval;
}

// Raven's muzzle check is strict (< now), but a bank earns its next
// round at equality. Never re-arm a timer already ready before a pause.
constexpr bool PendingMuzzleJK3MP( int before, int ready ) {
	return ready > 0 && ready >= before;
}

constexpr bool PendingAmmoJK3MP( int before, int last, int interval ) {
	return interval > 0 && before - last < interval;
}

constexpr bool VehicleLockReadyJK3( int elapsed, int interval ) {
	// The display fills at eight wedges. Raven waits for ten to allow for latency.
	return elapsed >= 0 && ( !interval || elapsed >= 10 * ( interval / 16.0f ) );
}

constexpr float crosshairAccuracyJK3MP = 20000.0f;

constexpr bool FighterCameraRayJK3MP( bool fighter, float range ) {
	return fighter && range > crosshairAccuracyJK3MP;
}

constexpr float SightHeightJK3MP( bool walker, float height ) {
	// CG_CalcVehicleMuzzlePoint aims the walker 48 below the top, measured
	// from the original -24 player minimum rather than from the foot plane.
	return walker ? height - 24 : 0;
}

constexpr bool CameraHitJK3MP( float fraction, float offset, float length, float best ) {
	const float distance = fraction * crosshairAccuracyJK3MP;
	return fraction < 1 && distance > offset + length * 0.5f + 200 && distance - offset < best;
}

constexpr bool PilotAimJK3SP( float alignment, bool sliding ) {
	return !sliding && alignment > 0.95f;
}

struct vehicleVolley_t {
	int fire;
	int wait;
	int delay;
};

// Bits identify physical sockets. A bank may skip indices or start at socket nine.
constexpr vehicleVolley_t VehicleVolleyJK3SP( int ready, int delay, int link ) {
	// The campaign visits the first ready muzzle even on an empty trigger pull.
	const int shot = link == 2 ? ready : ready & -ready;
	return { shot, shot, delay };
}

constexpr vehicleVolley_t VehicleVolleyJK3MP( int bank, int ready, int next, int delay, int link, bool toggled,
											  int ammo, int cost ) {
	if ( !bank || ammo <= 0 ) {
		return { };
	}
	const int first = bank & -bank;
	if ( link == 2 || ( link == 1 && toggled ) ) {
		int count = 0;
		for ( int remaining = bank; remaining; remaining &= remaining - 1 ) {
			++count;
		}
		if ( ( ready & bank ) != bank || ammo < count * cost ) {
			return { };
		}
		// Permanently linked guns pay only one delay for a full volley.
		return { bank, bank, link == 2 ? delay : count * delay };
	}
	const int current = ( next & bank ) ? next : first;
	if ( !( ready & current ) ) {
		return { };
	}
	const int later = bank & ~( current | ( current - 1 ) );
	return { current, later ? later & -later : first, delay };
}
} // namespace jkx
