#pragma once

namespace jkx {

// Both Raven games stop accumulating targets after MAXCHOICES.
constexpr int SpectatorTargetCount( int count ) {
	return count <= 0 ? 0 : count > 32 ? 32 : count;
}

// SelectRandomFurthestSpawnPoint keeps equal distances in map order.
// Both releases use a local 64-entry array here. MAX_SPAWN_POINTS
// belongs to the unused SelectRandomDeathmatchSpawnPoint instead.
struct spectatorStarts_t {
	static constexpr int capacity = 64;
	int					 count	  = 0;
	int					 indices[ capacity ];
	float				 distances[ capacity ];

	constexpr void Add( int index, float distance ) {
		int slot = count;
		while ( slot > 0 && distance > distances[ slot - 1 ] ) {
			if ( slot < capacity ) {
				indices[ slot ]	  = indices[ slot - 1 ];
				distances[ slot ] = distances[ slot - 1 ];
			}
			--slot;
		}
		if ( slot < capacity ) {
			indices[ slot ]	  = index;
			distances[ slot ] = distance;
			if ( count < capacity ) {
				++count;
			}
		}
	}

	constexpr int Choices( ) const {
		return count < 2 ? count : count / 2;
	}
};

} // namespace jkx
