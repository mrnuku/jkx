// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both campaign WP_ForcePowerStart paths spend one point for Lightning.
// WP_ForcePowerRun spends the next point on the very same command.
constexpr int lightningStartCostSP = 1;

constexpr int LightningPulseCostSP( bool twoHanded ) {
	return twoHanded ? 2 : 1;
}

constexpr int LightningConeDamageSP( float distance, float dot, bool cultist, bool twoHanded ) {
	// Raven's unarmed Reborn gets the showy pose without the proximity bonus.
	const int bonus =
		cultist ? 0 : int( distance < 100 ) + int( distance < 200 ) + int( dot > 0.9f ) + int( dot > 0.7f );
	return ( 1 + bonus ) * ( twoHanded ? 2 : 1 );
}

constexpr int GripDamageSP( int damage, int residual ) {
	return residual < 0 ? damage : damage * residual / 3;
}

constexpr int JetEscapeChoicesJK3( bool drain, int now, int due ) {
	return now > due ? ( drain ? 11 : 4 ) : 0;
}

constexpr bool BossGripTossJK3( bool kyle, int flags ) {
	return kyle && ( flags & 1 );
}

constexpr float GripTossSpeedJK3( bool left ) {
	return left ? -1500.0f : 1500.0f;
}

// ForceDrain2 sets the entity number *after* WP_ForcePowerStart. At ranks
// two and three the initial override is interpreted as duration, not cost.
constexpr int DrainStartCostJK3( int rank, bool grab ) {
	return grab && rank == 1 ? 10 : 1;
}

constexpr bool DrainPulseDueJK3( bool grab, int now, int due ) {
	return grab ? now > due : now >= due;
}

constexpr int DrainHealthJK3( int current, int maximum, int rank, int amount ) {
	const int cap = rank == 3 ? maximum * 5 / 4 : maximum;
	return current <= 0 || current >= cap ? current : current + amount > cap ? cap : current + amount;
}
}
