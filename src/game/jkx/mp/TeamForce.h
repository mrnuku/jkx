#pragma once

namespace jkx {
// Q4 reserves 50 for the single-player flashlight. Slot 51 remains last weapon.
constexpr int teamHealImpulse  = 50;
constexpr int teamForceImpulse = 52;

constexpr int TeamPowerCost( int rank ) {
	return rank == 1 ? 50 : rank == 2 ? 33 : rank == 3 ? 25 : 0;
}

constexpr bool CanUseTeamPower( int rank, int energy, int now, int deadline ) {
	return rank >= 1 && rank <= 3 && energy >= TeamPowerCost( rank ) && now > deadline;
}

constexpr int TeamPowerRadius( int rank ) {
	return rank == 3 ? 512 : rank == 2 ? 384 : rank == 1 ? 256 : 0;
}

constexpr int TeamPowerAmount( int count ) {
	return count <= 0 ? 0 : count == 1 ? 50 : count == 2 ? 33 : 25;
}
} // namespace jkx
