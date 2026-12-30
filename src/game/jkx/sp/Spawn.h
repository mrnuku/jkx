// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

class idEntity;
class idBounds;
class idVec3;

namespace jkx {
// SP_NPC_Jedi in OpenJK expands Raven's three-student rotation into a
// bounded random draw. Keep the final pick even if every draw matched.
template<typename Draw, typename Excluded> constexpr int SpawnVariantSP( Draw draw, Excluded excluded ) {
	int choice = 0;
	for ( int i = 0; i < 20; ++i ) {
		choice = draw( ) + 1;
		if ( !excluded( choice ) ) {
			break;
		}
	}
	return choice;
}

bool SpotWouldTelefrag2( idEntity &mover, const idVec3 &dest, int contents );
bool SpawnOccupied( const idEntity &spot, const idBounds &bounds, const idEntity *ignore );
bool ShySpawnVisible( const idVec3 &source );
bool SafeSpawnBlockedJK3( const idEntity &spot, const idVec3 &source );

constexpr bool ShySpawn( int flags, bool onStart ) {
	// SP_NPC_spawner goes directly to NPC_Spawn_Go during map initialization.
	return !onStart && ( flags & 2048 ) != 0;
}

constexpr bool ShySpawnInView( float yaw, float pitch ) {
	return yaw >= -80 && yaw <= 80 && pitch >= -64 && pitch <= 64;
}

constexpr bool ShySpawnTooClose( float distanceSquared ) {
	return distanceSquared <= 128 * 128;
}

constexpr bool SafeSpawn( gameVariant_t variant, int flags ) {
	return variant == gameVariant_t::JK3SP && ( flags & 4096 ) != 0;
}

constexpr bool BlocksSafeSpawn( float distanceSquared, bool npc, int health ) {
	// NPC_SafeSpawn exempts NPCs with exactly zero health, not all dead bodies.
	return !( npc && health == 0 ) && distanceSquared < 64 * 64;
}

constexpr bool CheckSpawnBody( gameVariant_t variant, int flags, bool nullDriver ) {
	return !( flags & 64 ) && !( variant == gameVariant_t::JK3SP && nullDriver );
}

constexpr int SpawnDelayTime( gameVariant_t variant, float seconds ) {
	// JK2 g_spawn reads delay through F_INT. Academy's SP_NPC_spawner
	// reads the original float and rounds up to the next millisecond.
	if ( variant == gameVariant_t::JK2SP ) {
		return int( seconds ) * 1000;
	}
	const float milliseconds = seconds * 1000.0f;
	return int( milliseconds ) + int( milliseconds > float( int( milliseconds ) ) );
}

constexpr int SpawnRetryTime( float seconds ) {
	if ( seconds <= 0 ) {
		return seconds < 0 ? -1 : 500;
	}
	const int milliseconds = int( seconds * 1000.0f );
	return milliseconds > 0 ? milliseconds : 1;
}


// Raven g_client.cpp keeps the nearest start independent of the random pool.
// An occupied nearest start must not make us reroll the next closest one.
struct campaignStarts_t {
	static constexpr int capacity		   = 128;
	int					 spots[ capacity ] = { };
	int					 count			   = 0;
	int					 first			   = -1;
	int					 nearest		   = -1;
	float				 nearestDistance   = 131072.0f * 131072.0f;
	bool				 sawStart		   = false;

	constexpr void Consider( int slot, bool named, float distanceSquared, bool occupied ) {
		if ( !sawStart ) {
			// When every start is blocked, retail only retries the first map
			// entry. A named destination is never a general-purpose fallback.
			first	 = named ? -1 : slot;
			sawStart = true;
		}
		if ( named ) {
			return;
		}
		if ( distanceSquared < nearestDistance ) {
			nearestDistance = distanceSquared;
			nearest			= slot;
		}
		if ( !occupied && count < capacity ) {
			spots[ count++ ] = slot;
		}
	}

	template<class Random> constexpr int Select( Random &random ) const {
		if ( !count ) {
			return first;
		}
		if ( count == 1 ) {
			return spots[ 0 ];
		}
		int selected = spots[ random.RandomInt( count ) ];
		if ( selected == nearest ) {
			// Reroll once near the previous origin. The second draw may repeat.
			selected = spots[ random.RandomInt( count ) ];
		}
		return selected;
	}
};
} // namespace jkx
