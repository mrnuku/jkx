// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_ResetPlayerEntity invalidates every trail before a player reappears.
// Free the independent render entities as soon as the owner leaves the PVS.
// The weapon keeps its equipped hilts and animation state for the next snapshot.
template<class World, class Blade>
inline void ClearRemoteSaber( World &world, Blade &primary, Blade *( &others )[ 2 ][ 8 ], int &offhand, int &thrown,
							  int &firstPerson ) {
	primary.Clear( );
	for ( int i = 0; i < 2; ++i ) {
		for ( Blade *blade : others[ i ] ) {
			if ( blade ) {
				blade->Clear( );
			}
		}
	}
	int *handles[] = { &offhand, &thrown, &firstPerson };
	for ( int *handle : handles ) {
		if ( *handle != -1 ) {
			world.FreeEntityDef( *handle );
			*handle = -1;
		}
	}
}
} // namespace jkx
