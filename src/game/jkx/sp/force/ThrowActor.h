#pragma once

namespace jkx {
constexpr float ThrowAimConeSP( bool pull, int rank ) {
	return rank >= 3 ? ( pull ? 0.8f : 0.6f ) : ( !pull && rank == 2 ? 0.8f : 1.0f );
}

constexpr int THROW_BASE_COST_SP = 15;

// Both releases admit a cast at its base cost. Only after collecting
// targets do they discount misses or charge extra for a wide cast.
constexpr int ThrowCostSP( bool pull, int rank, int count ) {
	if ( count <= 0 ) {
		return 5;
	}
	const int cost = rank >= 3 ? THROW_BASE_COST_SP * count : !pull && rank == 2 ? 10 * count : THROW_BASE_COST_SP;
	return cost < THROW_BASE_COST_SP ? THROW_BASE_COST_SP : cost > 50 ? 50 : cost;
}

constexpr int ThrowDebounceSP( bool npc, int torsoTime ) {
	return npc ? 200 : torsoTime + 500;
}

enum class throwResponseSP_t {
	Shove,
	Knockdown,
	Effect
};

// Keep a scripted jump on course. Key carriers can still be knocked
// down, but must stay where the player can recover the key.
constexpr throwResponseSP_t ThrowResponseSP( bool academy, bool jumping, bool key, bool noKnockback ) {
	if ( academy && jumping ) {
		return throwResponseSP_t::Effect;
	}
	return key || ( academy && noKnockback ) ? throwResponseSP_t::Knockdown : throwResponseSP_t::Shove;
}

constexpr bool ThrowClassAllowedSP( bool academy, bool pull, int rank, bool mark1, bool heavy, bool largeCreature ) {
	if ( mark1 ) {
		return !pull && rank >= 3;
	}
	return !heavy && !( academy && largeCreature );
}

// G_Throw uses physicsBounce as an optional mass. Only Academy leaves
// airborne actors on the uniform 0.8 scale instead of boosting their lift.
constexpr float ThrowSpeedSP( float knockback, float force, float mass ) {
	return knockback * force / ( mass > 0.0f ? mass : 200.0f );
}

constexpr bool ThrowLiftSP( bool academy, bool grounded ) {
	return !academy || grounded;
}

constexpr float ThrowVerticalScaleSP( bool academy, bool grounded, bool gravity ) {
	return !gravity ? 1.0f : ThrowLiftSP( academy, grounded ) ? 1.5f : 0.8f;
}

constexpr int ThrowHoldSP( float strength ) {
	return strength < 25.0f ? 50 : strength > 100.0f ? 200 : int( strength * 2.0f );
}

constexpr bool StrongThrowSP( bool player, bool pull, int rank, int defense, float strength ) {
	return !pull && strength > ( player || ( rank < 2 && !defense ) ? 150.0f : 100.0f );
}

constexpr bool IgnorePullerImpactSP( int now, int pushTime, int puller, int other ) {
	return puller != 0 && puller == other && pushTime > now - 1000;
}
}
