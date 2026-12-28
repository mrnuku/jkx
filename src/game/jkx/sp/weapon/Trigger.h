// Copyright (C) 2026 JKX
#pragma once

class idPlayer;

namespace jkx {
// EF_FORCE_DRAINED is set by the grab, not the ranged damage pulse.
constexpr bool DrainBlocksTriggerSP( bool academy, int now, int grabbedUntil, int drainUntil, bool hasTarget ) {
	return academy && ( grabbedUntil > now || ( hasTarget && drainUntil > now ) );
}

enum class weaponPause_t {
	None,
	Recovery,
	Freeze
};

// PM_Weapon returns before decrementing weaponTime on a close drain.
// The ordinary knockdown path still ticks the timer before returning.
constexpr weaponPause_t WeaponPauseSP( bool drained, bool respawned, bool recovering, bool academySaber ) {
	if ( drained || ( respawned && ( academySaber || !recovering ) ) ) {
		return weaponPause_t::Freeze;
	}
	return recovering ? weaponPause_t::Recovery : weaponPause_t::None;
}

constexpr int PausedWeaponDeadlineSP( weaponPause_t pause, int deadline, int now, int msec ) {
	if ( pause == weaponPause_t::Freeze && deadline > now - msec ) {
		return deadline + msec;
	}
	// A knockdown clamps weaponTime to zero even on Outcast's ordinary
	// weapons. Never carry extra recovery frames into a pending raise.
	return pause == weaponPause_t::Recovery && deadline < now ? now : deadline;
}

// PM_Weapon tests a single held punch only on a ready frame. Clearing
// the button also changes the held flags sampled after that frame.
constexpr bool SuppressPunchJK3( bool primary, bool alternate, bool heldPrimary, bool heldAlternate ) {
	return primary != alternate && ( primary ? heldPrimary : heldAlternate );
}

// PM_WeaponWampa still runs weapon changes and ticks weaponTime.
// No normal attack event is emitted while hanging from a Wampa.
constexpr bool HangReadyJK3SP( bool idle, bool equipped, bool changing, int deadline, int now ) {
	return idle && equipped && !changing && deadline <= now;
}

bool WeaponBlockedSP( idPlayer &player );
}
