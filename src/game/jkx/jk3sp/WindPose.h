// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idAngles;

namespace jkx {
// PM_TorsoAnimation only checks an equipped, quiet weapon. A saber uses
// its own movement state instead of the three-second last-shot test.
constexpr bool WindWeaponReady( bool saber, bool ready, bool inFlight, int shotAge ) {
	return saber ? ready && !inFlight : shotAge >= 3000;
}

constexpr bool FacingGust( float against, bool wedge ) {
	return !wedge && against > 0.65f;
}

bool TorsoAgainstWindTest( idActor &actor, const idAngles &angles );
}
