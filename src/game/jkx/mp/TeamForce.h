// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Q4 reserves 50 for the single-player flashlight. Slot 51 remains last weapon.
constexpr int teamHealImpulse  = 50;
constexpr int teamForceImpulse = 52;

constexpr int TeamPowerCost( int rank ) {
	return rank == 1 ? 50 : rank == 2 ? 33 : rank == 3 ? 25 : 0;
}

// Only Academy debounces successful casts. Each power has its own slot.
constexpr bool CanUseTeamPower( int rank, int energy, int now, int deadline, bool academy = true ) {
	return rank >= 1 && rank <= 3 && energy >= TeamPowerCost( rank ) && ( !academy || now > deadline );
}

constexpr int TeamPowerDeadline( bool academy, int now ) {
	return academy ? now + 2000 : 0;
}

constexpr bool TeamPowerRecipient( bool heal, int health, int maxHealth, int energy ) {
	// ForceTeamForceReplenish tests the reserve alone, even for fallen
	// players. They count toward the amount awarded to every teammate.
	return heal ? health > 0 && health < maxHealth : energy < 100;
}

constexpr int TeamPowerAlphaMP( int remaining ) {
	return remaining > 0 && remaining <= 1000 ? remaining / 8 : 0;
}

constexpr bool TeamPowerSelectedMP( unsigned int recipients, int slot ) {
	return slot >= 0 && slot < 32 && ( recipients & ( 1u << slot ) ) != 0;
}

constexpr int TeamPowerRadius( int rank ) {
	return rank == 3 ? 512 : rank == 2 ? 384 : rank == 1 ? 256 : 0;
}

constexpr int TeamPowerAmount( int count ) {
	return count <= 0 ? 0 : count == 1 ? 50 : count == 2 ? 33 : 25;
}
} // namespace jkx
