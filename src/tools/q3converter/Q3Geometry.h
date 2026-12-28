// Copyright (C) 2026 JKX
// Original bounded geometry conversion, rebuilt from the complete JKX reference.
#ifndef __Q3_CONVERTER_GEOMETRY_H__
#define __Q3_CONVERTER_GEOMETRY_H__

#include "Q3Bsp.h"

namespace q3converter {

enum geometryError_t {
	GEOMETRY_OK,
	GEOMETRY_BAD_SOURCE,
	GEOMETRY_BAD_SETTINGS,
	GEOMETRY_MEMORY_LIMIT,
	GEOMETRY_WORK_LIMIT,
	GEOMETRY_BAD_FLOAT,
	GEOMETRY_CANCELLED
};

struct geometrySettings_t {
	bspSettings_t limits;
	int			  patchSubdivisions = 4;
};

struct geometryDiagnostic_t {
	geometryError_t error							= GEOMETRY_OK;
	int				sourceIndex						= -1;
	uint64_t		requiredBytes					= 0;
	uint64_t		referencesProcessed				= 0;
	int				sanitizedUnusedLightCoordinates = 0;
	int				compilerBevelSides				= 0;
};

struct meshVertex_t {
	float xyz[ 3 ];
	float st[ 2 ];
	float lightSt[ 4 ][ 2 ];
	float normal[ 3 ];
	float color[ 4 ][ 4 ];
};

struct surfaceMesh_t {
	idList<meshVertex_t> vertices;
	idList<int>			 indices;
	bspSurface_t		 source;
	bspShader_t			 shader;
	int					 sourceSurface = -1;
	bool				 renderable	   = false;
	bool				 valid		   = false;
	void Clear( );
};

struct fogVolume_t {
	bspFog_t   source;
	float	   bounds[ 2 ][ 3 ];
	bspPlane_t entryPlane;
	bool	   global;
	bool	   hasEntryPlane;
};

// Returns Raven's render bounds and the source outward entry plane.
bool DecodeFogVolume( const bspView_t &bsp, int index, fogVolume_t &out );

struct collisionPolicy_t {
	bool blocksPlayers;
	bool blocksActors;
	bool blocksShots;
	bool restrictsBots;
	bool occludes;
	bool sourceDetail;
};

struct collisionSide_t {
	bspPlane_t	   plane;
	bspBrushSide_t source;
	bspShader_t	   shader;
	int			   sourceSide;
	bool		   compilerBevel;
};

struct collisionHull_t {
	idList<collisionSide_t> sides;
	bspShader_t				shader;
	collisionPolicy_t		policy;
	int						sourceBrush = -1;
	bool					areaPortal	= false;
	bool					valid		= false;
	void Clear( );
};

// Callers consume one surface/hull at a time. They own any additional retained
// outputs and must account for them against the operation's shared budget.
bool DecodeSurface( const bspView_t &bsp, int index, const geometrySettings_t &settings, surfaceMesh_t &mesh,
					geometryDiagnostic_t &diagnostic );
bool DecodeBrush( const bspView_t &bsp, int index, const geometrySettings_t &settings, collisionHull_t &hull,
				  geometryDiagnostic_t &diagnostic );
collisionPolicy_t CollisionPolicy( uint32_t contents );

struct worldRay_t {
	double fraction	  = 1;
	int	   brush	  = -1;
	int	   side		  = -1;
	bool   startSolid = false;
};

// Trace a segment through opaque world brushes. A successful miss has brush -1.
// Charge each visited node, brush reference and brush side to the shared budget.
bool TraceWorldRay( const bspView_t &bsp, const bspModel_t &world, const double start[ 3 ], const double end[ 3 ],
					const bspSettings_t &limits, uint64_t &remainingWork, worldRay_t &out );

} // namespace q3converter
#endif
