#pragma once

class idPlayer;

namespace jkx {
// EF_FORCE_DRAINED is set by the grab, not the ranged damage pulse.
constexpr bool DrainBlocksTriggerSP( bool academy, int now, int grabbedUntil, int drainUntil, bool hasTarget ) {
	return academy && ( grabbedUntil > now || ( hasTarget && drainUntil > now ) );
}

// PM_Weapon tests a single held punch only on a ready frame. Clearing
// the button also changes the held flags sampled after that frame.
constexpr bool SuppressPunchJK3( bool primary, bool alternate, bool heldPrimary, bool heldAlternate ) {
	return primary != alternate && ( primary ? heldPrimary : heldAlternate );
}

bool WeaponBlockedSP( idPlayer &player );
}
