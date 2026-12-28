// Copyright (C) 2026 JKX
// Original native reader; Raven RBSP v1 layout reference: OpenJK qfiles.h at
// 260c59c2907187af555a676fe0cc798893bf7757. No upstream implementation imported.
#ifndef __Q3_CONVERTER_BSP_H__
#define __Q3_CONVERTER_BSP_H__

#include <stddef.h>
#include <stdint.h>
#include "../../idlib/containers/List.h"

namespace q3converter {

enum lumpKind_t {
	LUMP_ENTITIES,
	LUMP_SHADERS,
	LUMP_PLANES,
	LUMP_NODES,
	LUMP_LEAVES,
	LUMP_LEAF_SURFACES,
	LUMP_LEAF_BRUSHES,
	LUMP_MODELS,
	LUMP_BRUSHES,
	LUMP_BRUSH_SIDES,
	LUMP_VERTICES,
	LUMP_INDICES,
	LUMP_FOGS,
	LUMP_SURFACES,
	LUMP_LIGHTMAPS,
	LUMP_LIGHT_GRID,
	LUMP_VISIBILITY,
	LUMP_LIGHT_ARRAY,
	LUMP_COUNT
};

enum bspError_t {
	BSP_OK,
	BSP_BAD_HEADER,
	BSP_UNSUPPORTED_FORMAT,
	BSP_BAD_LUMP_RANGE,
	BSP_OVERLAPPING_LUMPS,
	BSP_BAD_RECORD_SIZE,
	BSP_BAD_REFERENCE,
	BSP_BAD_FLOAT,
	BSP_BAD_BOUNDS,
	BSP_BAD_SURFACE,
	BSP_BAD_VISIBILITY,
	BSP_BAD_TREE,
	BSP_DEPTH_LIMIT,
	BSP_MEMORY_LIMIT,
	BSP_WORK_LIMIT,
	BSP_CANCELLED
};

struct bspSettings_t {
	size_t	 memoryLimit				 = 512u * 1024u * 1024u;
	int		 maximumDepth				 = 256;
	uint64_t maximumReferences			 = 64u * 1024u * 1024u;
	bool ( *cancelled )( void *context ) = NULL;
	void *context						 = NULL;
};

struct bspDiagnostic_t {
	bspError_t error			 = BSP_OK;
	int		   lump				 = -1;
	int		   record			 = -1;
	size_t	   workingBytes		 = 0;
	int		   treeDepth		 = 0;
	uint64_t   referencesChecked = 0;
};

struct bspVertex_t {
	float		  xyz[ 3 ];
	float		  st[ 2 ];
	float		  lightSt[ 4 ][ 2 ];
	float		  normal[ 3 ];
	unsigned char color[ 4 ][ 4 ];
};

// Serialized Raven mapSurfaceType_t values from qcommon/qfiles.h.
enum bspSurfaceType_t : int {
	MST_BAD			  = 0,
	MST_PLANAR		  = 1,
	MST_PATCH		  = 2,
	MST_TRIANGLE_SOUP = 3,
	MST_FLARE		  = 4
};

struct bspSurface_t {
	int			  shader;
	int			  fog;
	bspSurfaceType_t type;
	int			  firstVertex;
	int			  vertexCount;
	int			  firstIndex;
	int			  indexCount;
	unsigned char lightStyles[ 4 ];
	unsigned char vertexStyles[ 4 ];
	int			  lightPages[ 4 ];
	int			  patchWidth;
	int			  patchHeight;
};

struct bspShader_t {
	char	 name[ 65 ];
	uint32_t surfaceFlags;
	uint32_t contents;
};

struct bspPlane_t {
	float normal[ 3 ];
	float distance;
};

struct bspModel_t {
	float minimum[ 3 ];
	float maximum[ 3 ];
	int	  firstSurface;
	int	  surfaceCount;
	int	  firstBrush;
	int	  brushCount;
};

struct bspNode_t {
	int plane;
	int children[ 2 ];
};

struct bspLeaf_t {
	int cluster;
	int bounds[ 2 ][ 3 ];
	int firstBrush;
	int brushCount;
};

struct bspFog_t {
	char shader[ 65 ];
	int	 brush;
	int	 visibleSide;
};

struct bspBrush_t {
	int firstSide;
	int sideCount;
	int shader;
};

struct bspBrushSide_t {
	int plane;
	int shader;
	int surface;
};

// Immutable zero-copy view. The caller owns the complete file bytes and must
// retain them for the view's lifetime. Failed opens expose no partial payload.
// All 18 original lumps (including unused lighting slots) remain unchanged.
class bspView_t {
public:
	bool Open( const unsigned char *bytes, int length, const bspSettings_t &settings = bspSettings_t( ) );
	// Expanded world brushes follow the original world range but have no
	// leaves in its compiled tree. This metadata lives only on the view.
	bool SetSubmapBrushRange( const bspView_t &original );
	int SubmapBrushCount( const bspModel_t &world ) const;
	bool IsValid( ) const;
	const bspDiagnostic_t &Diagnostic( ) const;
	const unsigned char *LumpData( lumpKind_t kind ) const;
	int LumpBytes( lumpKind_t kind ) const;
	int RecordCount( lumpKind_t kind ) const;
	bool ReadVertex( int index, bspVertex_t &out ) const;
	bool ReadSurface( int index, bspSurface_t &out ) const;
	bool ReadFlareOrigin( int index, float ( &origin )[ 3 ] ) const;
	bool ReadShader( int index, bspShader_t &out ) const;
	bool ReadPlane( int index, bspPlane_t &out ) const;
	bool ReadModel( int index, bspModel_t &out ) const;
	bool ReadNode( int index, bspNode_t &out ) const;
	bool ReadLeaf( int index, bspLeaf_t &out ) const;
	bool ReadLeafBrush( int index, int &out ) const;
	bool ReadFog( int index, bspFog_t &out ) const;
	bool ReadBrush( int index, bspBrush_t &out ) const;
	bool ReadBrushSide( int index, bspBrushSide_t &out ) const;
	bool ReadIndex( int index, int &out ) const;
	int FileBytes( ) const;
	static bool FloatIsFinite( float value );
	int ClusterCount( ) const;
	int VisibilityRowBytes( ) const;
	static const char *ErrorText( bspError_t error );

private:
	struct lump_t {
		int offset = 0;
		int bytes  = 0;
	};

	const unsigned char *data		= NULL;
	int					 dataLength = 0;
	lump_t				 lumps[ LUMP_COUNT ];
	bspSettings_t		 limits;
	bspDiagnostic_t		 diagnostic;
	bool				 valid	  = false;
	int					 clusters = 0;
	int					 rowBytes = 0;
	int					 originalWorldBrushes = 0;
	int					 worldBrushStart	  = 0;
	int					 worldBrushCount	  = 0;

	static int Stride( lumpKind_t kind );
	static uint32_t Unsigned( const unsigned char *at );
	static int Integer( const unsigned char *at );
	static float Scalar( const unsigned char *at );
	static bool Finite( const unsigned char *at );
	static bool Range( int first, int count, int total );
	const unsigned char *Record( lumpKind_t kind, int index ) const;
	bool Fail( bspError_t error, int lump = -1, int record = -1 );
	bool Poll( int record );
	bool Charge( uint64_t references, int surface );
	bool ValidateDirectory( );
	bool ValidateReferences( );
	bool ValidateSurfaces( );
	bool ValidateTree( );
	bool ValidateVisibility( );
	bool CheckBounds( const unsigned char *minimum, const unsigned char *maximum, bool floating );
};

} // namespace q3converter
#endif
