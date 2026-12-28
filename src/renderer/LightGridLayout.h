// Copyright (C) 2026 JKX
// Disk and CPU addressing for legacy XZ/Y and linear probe atlases.
#pragma once

namespace oq4grid {

static constexpr int ATLAS_SIZE = 2048;

inline int LinearProbeCount( const int bounds[ 3 ] ) {
	const int overflow = ATLAS_SIZE * ATLAS_SIZE + 1;
	int		  count	   = 1;
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( bounds[ axis ] <= 0 ) {
			return 1;
		}
		if ( count > overflow / bounds[ axis ] ) {
			return overflow;
		}
		count *= bounds[ axis ];
	}
	return count;
}

inline int Columns( int layout, const int bounds[ 3 ], int tile ) {
	if ( layout == 0 ) {
		const int columns = bounds[ 0 ] * bounds[ 2 ];
		return columns > 0 ? columns : 1;
	}
	const int count	  = LinearProbeCount( bounds );
	const int limit	  = tile > 0 && tile <= ATLAS_SIZE ? ATLAS_SIZE / tile : 1;
	int		  columns = 1;
	while ( columns < count / columns && columns * 2 <= limit ) {
		columns *= 2;
	}
	return columns;
}

inline int Rows( int layout, const int bounds[ 3 ], int tile ) {
	if ( layout == 0 ) {
		return bounds[ 1 ] > 0 ? bounds[ 1 ] : 1;
	}
	const int columns = Columns( layout, bounds, tile );
	const int needed  = ( LinearProbeCount( bounds ) + columns - 1 ) / columns;
	int		  rows	  = 1;
	while ( rows < needed ) {
		rows *= 2;
	}
	return rows;
}

inline void Tile( int layout, const int bounds[ 3 ], int x, int y, int z, int tile, int &column, int &row ) {
	if ( layout == 0 ) {
		column = x + z * bounds[ 0 ];
		row	   = y;
		return;
	}
	const int index	  = x + bounds[ 0 ] * ( y + bounds[ 1 ] * z );
	const int columns = Columns( layout, bounds, tile );
	column			  = index % columns;
	row				  = index / columns;
}

} // namespace oq4grid
