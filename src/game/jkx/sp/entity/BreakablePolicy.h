// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int ReplicatorHealth( int health, int maximum ) {
	return health + 5 > maximum ? maximum : health + 5;
}

enum class modelUse_t {
	TARGET3,
	TOGGLE,
	SCRIPT,
	BREAK
};

constexpr modelUse_t ModelUse( int flags, bool broken ) {
	if ( broken ) {
		return modelUse_t::TARGET3;
	}
	if ( !( flags & 64 ) ) {
		return modelUse_t::BREAK;
	}
	return ( flags & 32 ) ? modelUse_t::TOGGLE : modelUse_t::SCRIPT;
}

constexpr int ModelDeathFlags( int flags, bool cargo ) {
	// Cargo uses the same bits for its contents. None of those bits can
	// grant a damage model, leave the hull solid or suppress the explosion.
	return cargo ? 8 : flags;
}

constexpr bool KeepBrokenModel( int flags, bool damageModel ) {
	return !( flags & 8 ) && damageModel;
}

constexpr float BreakableSplashHeight( float bottom, float top ) {
	return bottom > -4.0f ? bottom + ( top - bottom ) / 2.0f : 0.0f;
}

constexpr float CargoDropOffset( int slot, bool y, float jitter ) {
	// Raven places the four pickups in separate quadrants even when
	// intermediate drops are missing. Keep two independent random draws.
	const bool negative = y ? slot >= 2 : slot == 1 || slot == 2;
	return jitter * 8.0f + ( negative ? -16.0f : 16.0f );
}

} // namespace jkx
