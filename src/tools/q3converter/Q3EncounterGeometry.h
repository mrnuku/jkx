// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_ENCOUNTER_GEOMETRY_H__
#define __Q3_CONVERTER_ENCOUNTER_GEOMETRY_H__

#include "Q3Bsp.h"

namespace q3converter {
class entityView_t;

struct encounterFloor_t {
	float feet[ 3 ] = { };
	int	  brush		= -1;
	int	  side		= -1;
};

// Queries borrow the validated BSP and share one work budget across the map.
// A rejected site is a successful query with brush == -1.
class encounterGeometry_t {
public:
	encounterGeometry_t( const bspView_t &source, const bspSettings_t &settings, uint64_t &remainingWork,
						 const entityView_t *entities = NULL );
	bool Place( const float origin[ 3 ], float radius, float height, encounterFloor_t &out ) const;
	bool ClearPath( const encounterFloor_t &from, const encounterFloor_t &to, float radius, float height,
					bool &clear ) const;

private:
	struct obstacle_t {
		bspModel_t model;
		float	   origin[ 3 ];
		bool	   exclude;
	};
	struct sweep_t;
	const bspView_t	  &bsp;
	bspSettings_t	   limits;
	uint64_t		  &work;
	bspModel_t		   world;
	idList<obstacle_t> obstacles;
	bool			   valid = false;
	bool Charge( ) const;
	bool ClipBrush( int index, sweep_t &sweep ) const;
	bool Trace( sweep_t &sweep ) const;
	bool Support( const float origin[ 3 ], float radius, encounterFloor_t &out ) const;
	bool FaceReach( const encounterFloor_t &from, const encounterFloor_t &to, float radius, double reach[ 4 ] ) const;
};
} // namespace q3converter
#endif
