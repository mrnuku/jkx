// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Persist the one-shot use transition in the existing entity spawn dictionary.
enum class itemStageSP_t {
	ACTIVE,
	WAITING,
	FINISHING,
	TAKEN
};
enum class itemUseSP_t {
	NONE,
	SPAWN,
	REVEAL,
	BEHAVIOR
};

constexpr int ItemSpawnDelaySP( bool named ) {
	// Unnamed items wait two additional server frames for movers to spawn.
	return named ? 50 : 250;
}

constexpr itemUseSP_t ItemUseSP( itemStageSP_t stage, int flags ) {
	if ( stage == itemStageSP_t::WAITING ) {
		return itemUseSP_t::SPAWN;
	}
	if ( stage != itemStageSP_t::ACTIVE ) {
		return itemUseSP_t::NONE;
	}
	return flags & 32 ? itemUseSP_t::REVEAL : itemUseSP_t::BEHAVIOR;
}

constexpr bool ItemHasTriggerSP( int flags ) {
	return !( flags & ( 8 | 32 ) );
}

constexpr bool ItemDropsSP( int flags, bool suspended, bool bound ) {
	return !( flags & 1 ) && !suspended && !bound;
}

// Both campaign traces end at Raven's MIN_WORLD_COORD. Q4 uses a
// different world size and limits the length of each swept hull trace.
constexpr float ITEM_FLOOR_Z_SP = -65536.0f;

constexpr float ItemFloorStepSP( float start, float limit ) {
	if ( start > ITEM_FLOOR_Z_SP + limit ) {
		return start - limit;
	}
	if ( start < ITEM_FLOOR_Z_SP - limit ) {
		return start + limit;
	}
	return ITEM_FLOOR_Z_SP;
}
}
