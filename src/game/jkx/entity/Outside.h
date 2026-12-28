// Copyright (C) 2026 JKX
#pragma once

// Derived from the current world's immutable spawn arguments. The cell cache
// is rebuilt on demand, so neither the save nor snapshot contains a grid.
class jkxOutside {
public:
	bool PointOutside( const idVec3 &point, bool weatherInitialized );

private:
	struct marker_t {
		int	 first;
		int	 count;
		bool outside;
	};

	struct cell_t {
		idVec3 center;
		bool   outside;
	};

	void Init( const idDict &args );
	bool Query( const idVec3 &point, bool initialized ) const;
	idList<idPlane>	 planes;
	idList<marker_t> markers;
	idList<idBounds> zones;
	idList<cell_t>	 cells;
	bool			 ready		   = false;
	bool			 markedOutside = false;
};

namespace jkx {
bool PointOutside( const idVec3 &point, bool weatherInitialized );
}
