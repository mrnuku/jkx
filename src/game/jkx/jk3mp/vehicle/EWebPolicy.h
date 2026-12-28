// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// EWebThink reads the owner's original primary button. PM_Weapon's
// handling of alternate fire on an emplaced chair is a separate path.
constexpr bool EWebAttack( int buttons, int primary ) {
	return ( buttons & primary ) != 0;
}

// During a fatal fall Pmove clears its command copy. EWebThink still
// reads pers.cmd, so releasing attack during the fade must stop fire.
constexpr bool EWebFireInput( bool falling, bool admitted, bool primaryHeld ) {
	return falling ? primaryHeld : admitted;
}

constexpr bool EWebBlastAllowed( int depth ) {
	return depth < 4;
}

constexpr bool EWebUseReady( int now, int debounce, bool weaponBusy, bool handBusy, bool mounted ) {
	return debounce <= now && !weaponBusy && !handBusy && !mounted;
}

constexpr float EWebTurn( float delta ) {
	return delta > 4 ? 4 : delta < -4 ? -4 : delta;
}

constexpr bool EWebFireReady( int now, int readyTime, int nextShot ) {
	return readyTime < now && nextShot < now;
}

constexpr int EWebStrafe( float distance, float yawDelta ) {
	return distance <= 1.0f ? 0 : yawDelta > 0.0f ? -1 : 1;
}

constexpr int EWebHealth( int retained ) {
	return retained > 0 ? retained : 200;
}

}
