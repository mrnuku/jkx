// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The use-item key is local to the command generator. Send a distinct
// press through EVENT_IMPULSE so a delayed toggle cannot spend an item.
constexpr int linkWeaponsJK3MP = 87;

constexpr bool RiderSlotJK3MP( int slot ) {
	return slot == 12 || slot == 2 || slot == 1;
}

// PM_GetOkWeaponForVehicle walks Raven ordinals, not the native slot
// numbers. WP_MELEE occupies the hands without generating punch events.
constexpr int RiderFallbackJK3MP( int slot, int weapons ) {
	if ( RiderSlotJK3MP( slot ) && ( weapons & ( 1 << slot ) ) ) {
		return slot;
	}
	return weapons & ( 1 << 12 ) ? 12 : weapons & ( 1 << 2 ) ? 2 : weapons & ( 1 << 1 ) ? 1 : -1;
}

constexpr int RiderCycleJK3MP( int slot, int weapons, bool next ) {
	for ( int i = 0; i < 3; ++i ) {
		if ( next ) {
			slot = slot == 12 ? 2 : slot == 2 ? 1 : 12;
		} else {
			slot = slot == 1 ? 2 : slot == 2 ? 12 : 1;
		}
		if ( weapons & ( 1 << slot ) ) {
			return slot;
		}
	}
	return -1;
}

constexpr float RiderYawJK3MP( float yaw, int right ) {
	return right > 0 ? yaw - 90.0f : right < 0 ? yaw + 90.0f : yaw;
}
} // namespace jkx
