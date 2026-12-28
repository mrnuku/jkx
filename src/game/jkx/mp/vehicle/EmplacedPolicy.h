// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both FireEmplaced paths select the bolt using the new side value
// while the authoritative shot starts on the previous side.
constexpr int EmplacedFlashMP( bool rightBarrel ) {
	return rightBarrel ? 1 : 2;
}

constexpr float EmplacedOffsetMP( bool rightBarrel ) {
	return rightBarrel ? 10.0f : -10.0f;
}

constexpr bool EmplacedBlastDueMP( int warningUntil, int now ) {
	return warningUntil > 0 && warningUntil < now;
}

// CG_General packs the warning into a byte before additive blending.
constexpr int EmplacedWarningRedMP( int deadline, int now, float wave ) {
	if ( deadline <= now ) {
		return 0;
	}
	const float strength = ( 1.0f - ( deadline - now ) / 3200.0f ) * 0.3f;
	return int( ( wave * strength * 0.4f + strength ) * 255.0f );
}

constexpr int EmplacedHealthMP( bool canRespawn ) {
	return canRespawn ? 320 : 800;
}

constexpr bool EmplacedReachMP( bool academy, int now, int emplacedTime, bool weaponBusy, bool handBusy, bool crouching,
								float z, float distance ) {
	return now >= emplacedTime && !( academy ? handBusy : weaponBusy ) && !crouching && z <= 42.0f && distance <= 64.0f;
}

constexpr bool EmplacedUseMP( bool academy, int now, int emplacedTime, bool weaponBusy, bool handBusy, bool crouching,
							  float z, float distance, float facing, float approach ) {
	return EmplacedReachMP( academy, now, emplacedTime, weaponBusy, handBusy, crouching, z, distance ) &&
		   facing >= -0.2f && approach >= 0.6f;
}

constexpr bool EmplacedExitMP( bool academy, int forward, float groundDistance ) {
	return forward < 0 || ( academy && groundDistance > 32.0f );
}

constexpr bool EmplacedWeaponBlockedMP( bool jediMaster, int duelOpponent ) {
	return jediMaster || duelOpponent != 0;
}

// Check the installed state of both ends after resolving their spawn IDs.
// Neither a new life nor a stale replica can inherit a riding command.
constexpr bool MountedUserMP( int gunHealth, int ownerLife, int life, int health, bool spectating, bool stale,
							  bool sameInstance ) {
	return gunHealth > 0 && ownerLife == life && health > 0 && !spectating && !stale && sameInstance;
}

// A snapshot can still identify the occupant while BeginMove has stopped
// supplying commands. Never keep driving the gun from a previous attack.
constexpr bool MountedCommandMP( bool reciprocal, bool noclip, bool inputLocked ) {
	return reciprocal && !noclip && !inputLocked;
}

constexpr float EmplacedPitchMP( float pitch ) {
	return pitch > 40.0f ? 40.0f : pitch;
}

// Outcast CG_General clips even a remote barrel to the operator's
// forward half-plane. Equal paths around the circle turn negative.
constexpr float EmplacedBarrelDeltaJK2MP( float delta ) {
	return delta == 180.0f || delta < -90.0f ? -90.0f : delta > 90.0f ? 90.0f : delta;
}

constexpr float EmplacedYawMP( bool academy, float delta, float constraint ) {
	return !academy ? delta : delta > constraint ? constraint : delta < -constraint ? -constraint : delta;
}

constexpr int EmplacedRespawnMP( int now, bool canRespawn, int count ) {
	// Despite the original ammunition comment, count adds milliseconds to
	// the dead time. Firing consumes no inventory ammunition.
	return canRespawn ? now + 4000 + count : 0;
}

constexpr int EmplacedNextShotMP( int now, int deadline, int frameTime ) {
	// PM_Weapon adds 100 to the decremented weaponTime. Retain the
	// fractional frame when held without banking shots during idle.
	return ( deadline > now - frameTime ? deadline : now ) + 100;
}

}
