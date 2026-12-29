// Copyright (C) 2026 JKX
#ifndef __JKX_MAP_OWNERSHIP_H__
#define __JKX_MAP_OWNERSHIP_H__

#include "MapCoverage.h"

namespace q3converter {
struct mapOwner_t {
	int			brush	   = -1;
	int			side	   = -1; // local BSP brush side, including compiler bevels
	int			matches	   = 0;
	bool		direct	   = false;
	bool		exported   = false;
	bool		renderOnly = false;
	bool		projected  = false;
	bspPlane_t	plane	   = { };
	const char *candidate  = "uncertain";
};

// Diagnostic index over a retail BSP and its generated brushDef3 input.
// The BSP (including its backing bytes) must remain alive through Resolve.
class mapOwnership_t {
public:
	bool HasBrushLink( int surface ) const {
		return linked[ surface ];
	}

	bool Init( const bspView_t &bsp, const char *mapText, int mapBytes );
	mapOwner_t Resolve( int surface, const idVec3 &sample, const coverageTriangle_t &triangle ) const;

private:
	idList<bool> linked;

	struct sourceSide_t {
		int		   brush, side, surface, next;
		bspPlane_t plane;
	};

	struct exportedSide_t {
		bspPlane_t plane;
		int		   shader;
	};

	struct exportedBrush_t {
		int	 first, count, next;
		bool renderOnly;
	};

	const bspView_t		   *source = NULL;
	bspModel_t				world;
	idList<int>				byShader;
	idList<sourceSide_t>	sides;
	idList<int>				byBrush;
	idList<exportedBrush_t> exports;
	idList<exportedSide_t>	faces;
	bool Contains( int brush, const idVec3 &point ) const;
	void CheckExport( const sourceSide_t &side, int shader, const idVec3 &point, mapOwner_t &result ) const;
};
}

#endif
