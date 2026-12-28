// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// showDataPadPowers uses its own table order, not the HUD selector order.
enum datapadPower_t {
	PAD_HEAL,
	PAD_JUMP,
	PAD_SPEED,
	PAD_PUSH,
	PAD_PULL,
	PAD_MIND_TRICK,
	PAD_GRIP,
	PAD_LIGHTNING,
	PAD_THROW,
	PAD_DEFENSE,
	PAD_OFFENSE,
	PAD_ABSORB,
	PAD_PROTECT,
	PAD_SENSE,
	PAD_DRAIN,
	PAD_RAGE,
	PAD_POWER_COUNT
};

constexpr int DatapadPowerCountSP( bool academy ) {
	return academy ? PAD_POWER_COUNT : PAD_ABSORB;
}

constexpr datapadPower_t DatapadPowerSP( bool academy, int ordinal ) {
	constexpr datapadPower_t order[] = { PAD_ABSORB, PAD_HEAL,		PAD_PROTECT, PAD_MIND_TRICK, PAD_JUMP,	  PAD_SPEED,
										 PAD_PUSH,	 PAD_PULL,		PAD_THROW,	 PAD_DEFENSE,	 PAD_OFFENSE, PAD_SENSE,
										 PAD_DRAIN,	 PAD_LIGHTNING, PAD_RAGE,	 PAD_GRIP };
	static_assert( sizeof( order ) / sizeof( order[ 0 ] ) == PAD_POWER_COUNT );
	return academy ? order[ ordinal ] : static_cast<datapadPower_t>( ordinal );
}

// onOpen advances from the last ordinal, wrapping past absent entries.
// The native notification shortcut can select an explicit newly learned power.
constexpr int DatapadIndexSP( bool entering, int requested, int next, int updated, int count ) {
	if ( count <= 0 ) {
		return 0;
	}
	if ( updated >= 0 ) {
		return updated;
	}
	if ( entering ) {
		return next >= 0 ? next : 0;
	}
	return ( ( requested % count ) + count ) % count;
}

// The Academy list has a button cue only on doubleClick. Keyboard and
// movement selection invoke its ordinary action, which only resets text.
constexpr bool DatapadButtonSP( bool academy, int page, int destination ) {
	return !( academy && page == 2 && destination == page );
}
}
