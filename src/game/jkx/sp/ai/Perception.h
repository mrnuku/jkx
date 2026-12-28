// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// A mounted gun advertises its operator's side as noDamageTeam.
// NPC_Pain credits the operator even for friendly fire.
constexpr bool ControlledTurretSP( bool validate, int gunHealth, bool notarget, bool sameSide ) {
	return !validate || ( gunHealth > 0 && !notarget && !sameSide );
}

// Raven counts retraces, not the initial ray. The fourth ray must reach its destination.
constexpr bool RetraceSightSP( int panes, bool glass ) {
	return glass && panes < 3;
}

// An interest point directly above or below the player would wrench the head.
// Both campaign clients compare the mean horizontal offset to the height.
constexpr bool LocalInterestSP( float absX, float absY, float absZ, float bestSquared ) {
	const float flat	 = ( absX + absY ) * 0.5f;
	const float distance = absX * absX + absY * absY + absZ * absZ;
	return !( flat < 48 && absZ > flat ) && distance < 256 * 256 && distance < bestSquared;
}

constexpr bool ReconsiderPlayerSP( bool academy, bool monster, bool locked, bool playerEnemyTeam, float enemySquared,
								   float playerSquared ) {
	return !( academy && monster ) && !locked && playerEnemyTeam && enemySquared > playerSquared;
}

constexpr bool CloseNoticeSP( bool academy, bool ducked, bool blade, bool look, float distance ) {
	return look && !( academy && ducked ) && distance < ( blade ? 100.0f : 40.0f );
}

} // namespace jkx
