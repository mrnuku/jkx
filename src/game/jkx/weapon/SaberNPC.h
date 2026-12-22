#pragma once

#include "SaberMoveData.h"

namespace jkx {
// PM_WeaponLightsaber consumes the start before another AI button press can
// choose a new cut. A replaced torso pose must never advance a stale strike.
constexpr saberMoveName_t NPCSaberNextJK3MP( saberMoveName_t move, bool interrupted, saberMoveName_t attack,
											 saberMoveName_t idle ) {
	return interrupted ? LS_READY : move >= LS_S_TL2BR && move <= LS_S_T2B ? attack : idle;
}

constexpr bool NPCSaberAcceptJK3MP( saberMoveName_t current, saberMoveName_t requested, bool recoil,
									saberMoveName_t next ) {
	return current == LS_READY || recoil || ( next > LS_READY && requested == next );
}
} // namespace jkx
