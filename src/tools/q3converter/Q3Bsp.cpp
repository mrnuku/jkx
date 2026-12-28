// Copyright (C) 2026 JKX
// Original bounded Raven RBSP reader. See Q3Bsp.h for layout provenance.
#include "Q3Bsp.h"
#include "../../idlib/Endian.h"

namespace q3converter {

int bspView_t::Stride( lumpKind_t kind ) {
	static const int strides[ LUMP_COUNT ] = { 1, 72, 16, 36, 48, 4, 4, 40, 12, 12, 80, 4, 72, 148, 49152, 30, 1, 2 };
	return strides[ kind ];
}

uint32_t bspView_t::Unsigned( const unsigned char *at ) {
	return ReadLittleUInt32( at );
}

int bspView_t::Integer( const unsigned char *at ) {
	return ReadLittleInt32( at );
}

float bspView_t::Scalar( const unsigned char *at ) {
	return ReadLittleFloat32( at );
}

bool bspView_t::Finite( const unsigned char *at ) {
	return ( Unsigned( at ) & 0x7f800000u ) != 0x7f800000u;
}

bool bspView_t::Range( int first, int count, int total ) {
	return first >= 0 && count >= 0 && first <= total && count <= total - first;
}

bool bspView_t::Fail( bspError_t error, int lump, int record ) {
	diagnostic.error  = error;
	diagnostic.lump	  = lump;
	diagnostic.record = record;
	return false;
}

bool bspView_t::Poll( int record ) {
	if ( ( record & 1023 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		return Fail( BSP_CANCELLED );
	}
	return true;
}

bool bspView_t::Charge( uint64_t references, int surface ) {
	if ( references > limits.maximumReferences - diagnostic.referencesChecked ) {
		return Fail( BSP_WORK_LIMIT, LUMP_SURFACES, surface );
	}
	diagnostic.referencesChecked += references;
	return true;
}

bool bspView_t::Open( const unsigned char *bytes, int length, const bspSettings_t &settings ) {
	valid					= false;
	data					= bytes;
	dataLength				= length;
	limits					= settings;
	diagnostic				= bspDiagnostic_t( );
	diagnostic.workingBytes = sizeof( bspView_t ) + 1024;
	clusters				= 0;
	rowBytes				= 0;
	originalWorldBrushes	= 0;
	worldBrushStart			= 0;
	worldBrushCount			= 0;
	for ( int i = 0; i < LUMP_COUNT; ++i ) {
		lumps[ i ] = lump_t( );
	}
	if ( bytes == NULL || length < 152 ) {
		Fail( BSP_BAD_HEADER );
	} else if ( size_t( length ) > limits.memoryLimit ||
				diagnostic.workingBytes > limits.memoryLimit - size_t( length ) ) {
		Fail( BSP_MEMORY_LIMIT );
	} else if ( bytes[ 0 ] != 'R' || bytes[ 1 ] != 'B' || bytes[ 2 ] != 'S' || bytes[ 3 ] != 'P' ||
				Integer( bytes + 4 ) != 1 ) {
		Fail( BSP_UNSUPPORTED_FORMAT );
	} else if ( limits.maximumDepth < 1 || limits.maximumDepth > 4096 ) {
		Fail( BSP_DEPTH_LIMIT );
	} else if ( Poll( 0 ) && ValidateDirectory( ) && ValidateVisibility( ) && ValidateReferences( ) &&
				ValidateSurfaces( ) && ValidateTree( ) ) {
		valid = true;
	}
	if ( !valid ) {
		data	   = NULL;
		dataLength = 0;
	}
	return valid;
}

bool bspView_t::ValidateDirectory( ) {
	for ( int i = 0; i < LUMP_COUNT; ++i ) {
		lump_t &lump = lumps[ i ];
		lump.offset	 = Integer( data + 8 + i * 8 );
		lump.bytes	 = Integer( data + 12 + i * 8 );
		if ( !Range( lump.offset, lump.bytes, dataLength ) || ( lump.bytes != 0 && lump.offset < 152 ) ) {
			return Fail( BSP_BAD_LUMP_RANGE, i );
		}
		if ( lump.bytes % Stride( lumpKind_t( i ) ) != 0 ) {
			return Fail( BSP_BAD_RECORD_SIZE, i );
		}
		for ( int j = 0; j < i; ++j ) {
			if ( lump.bytes != 0 && lumps[ j ].bytes != 0 && lump.offset < lumps[ j ].offset + lumps[ j ].bytes &&
				 lumps[ j ].offset < lump.offset + lump.bytes ) {
				return Fail( BSP_OVERLAPPING_LUMPS, i );
			}
		}
	}
	if ( lumps[ LUMP_ENTITIES ].bytes > 4 * 1024 * 1024 ) {
		return Fail( BSP_MEMORY_LIMIT, LUMP_ENTITIES );
	}
	return true;
}

const unsigned char *bspView_t::Record( lumpKind_t kind, int index ) const {
	return data + lumps[ kind ].offset + index * Stride( kind );
}

bool bspView_t::ValidateVisibility( ) {
	const int bytes = lumps[ LUMP_VISIBILITY ].bytes;
	if ( bytes == 0 ) {
		return true;
	}
	if ( bytes < 8 ) {
		return Fail( BSP_BAD_VISIBILITY, LUMP_VISIBILITY );
	}
	const unsigned char *p = Record( LUMP_VISIBILITY, 0 );
	clusters			   = Integer( p );
	rowBytes			   = Integer( p + 4 );
	if ( clusters <= 0 || clusters > 65536 || rowBytes < ( clusters + 7 ) / 8 ||
		 uint64_t( clusters ) * uint64_t( rowBytes ) != uint64_t( bytes - 8 ) ) {
		return Fail( BSP_BAD_VISIBILITY, LUMP_VISIBILITY );
	}
	return true;
}

bool bspView_t::CheckBounds( const unsigned char *minimum, const unsigned char *maximum, bool floating ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( floating ) {
			if ( !Finite( minimum + axis * 4 ) || !Finite( maximum + axis * 4 ) ||
				 Scalar( minimum + axis * 4 ) > Scalar( maximum + axis * 4 ) ) {
				return false;
			}
		} else if ( Integer( minimum + axis * 4 ) > Integer( maximum + axis * 4 ) ) {
			return false;
		}
	}
	return true;
}

bool bspView_t::ValidateReferences( ) {
	if ( RecordCount( LUMP_MODELS ) == 0 ) {
		return Fail( BSP_BAD_REFERENCE, LUMP_MODELS );
	}
	for ( int i = 0; i < RecordCount( LUMP_PLANES ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p = Record( LUMP_PLANES, i );
		for ( int axis = 0; axis < 4; ++axis ) {
			if ( !Finite( p + axis * 4 ) ) {
				return Fail( BSP_BAD_FLOAT, LUMP_PLANES, i );
			}
		}
		const float x		= Scalar( p );
		const float y		= Scalar( p + 4 );
		const float z		= Scalar( p + 8 );
		const float squared = x * x + y * y + z * z;
		if ( squared < 0.99f || squared > 1.01f ) {
			return Fail( BSP_BAD_FLOAT, LUMP_PLANES, i );
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_LEAVES ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p		 = Record( LUMP_LEAVES, i );
		const int			 cluster = Integer( p );
		const int			 area	 = Integer( p + 4 );
		if ( cluster < -1 || ( clusters != 0 && cluster >= clusters ) || area < -1 || area > 65535 ||
			 !Range( Integer( p + 32 ), Integer( p + 36 ), RecordCount( LUMP_LEAF_SURFACES ) ) ||
			 !Range( Integer( p + 40 ), Integer( p + 44 ), RecordCount( LUMP_LEAF_BRUSHES ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_LEAVES, i );
		}
		if ( !CheckBounds( p + 8, p + 20, false ) ) {
			return Fail( BSP_BAD_BOUNDS, LUMP_LEAVES, i );
		}
	}
	for ( int kind = LUMP_LEAF_SURFACES; kind <= LUMP_LEAF_BRUSHES; ++kind ) {
		const int total = RecordCount( kind == LUMP_LEAF_SURFACES ? LUMP_SURFACES : LUMP_BRUSHES );
		for ( int i = 0; i < RecordCount( lumpKind_t( kind ) ); ++i ) {
			if ( !Poll( i ) ) {
				return false;
			}
			if ( !Range( Integer( Record( lumpKind_t( kind ), i ) ), 1, total ) ) {
				return Fail( BSP_BAD_REFERENCE, kind, i );
			}
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_MODELS ); ++i ) {
		const unsigned char *p = Record( LUMP_MODELS, i );
		if ( !Range( Integer( p + 24 ), Integer( p + 28 ), RecordCount( LUMP_SURFACES ) ) ||
			 !Range( Integer( p + 32 ), Integer( p + 36 ), RecordCount( LUMP_BRUSHES ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_MODELS, i );
		}
		if ( !CheckBounds( p, p + 12, true ) ) {
			return Fail( BSP_BAD_BOUNDS, LUMP_MODELS, i );
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_BRUSHES ); ++i ) {
		const unsigned char *p = Record( LUMP_BRUSHES, i );
		if ( !Poll( i ) ) {
			return false;
		}
		if ( !Range( Integer( p ), Integer( p + 4 ), RecordCount( LUMP_BRUSH_SIDES ) ) || Integer( p + 4 ) < 4 ||
			 Integer( p + 4 ) > 1024 || !Range( Integer( p + 8 ), 1, RecordCount( LUMP_SHADERS ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_BRUSHES, i );
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_BRUSH_SIDES ); ++i ) {
		const unsigned char *p = Record( LUMP_BRUSH_SIDES, i );
		if ( !Poll( i ) ) {
			return false;
		}
		if ( !Range( Integer( p ), 1, RecordCount( LUMP_PLANES ) ) ||
			 !Range( Integer( p + 4 ), 1, RecordCount( LUMP_SHADERS ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_BRUSH_SIDES, i );
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_FOGS ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p	   = Record( LUMP_FOGS, i );
		const int			 brush = Integer( p + 64 );
		const int			 side  = Integer( p + 68 );
		if ( p[ 0 ] == 0 || brush < -1 || side < -1 || ( brush == -1 && side != -1 ) ||
			 ( brush >= 0 &&
			   ( !Range( brush, 1, RecordCount( LUMP_BRUSHES ) ) || Integer( Record( LUMP_BRUSHES, brush ) + 4 ) < 6 ||
				 side >= Integer( Record( LUMP_BRUSHES, brush ) + 4 ) ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_FOGS, i );
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_LIGHT_ARRAY ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p	   = Record( LUMP_LIGHT_ARRAY, i );
		const int			 index = ReadLittleUInt16( p );
		if ( index >= RecordCount( LUMP_LIGHT_GRID ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_LIGHT_ARRAY, i );
		}
	}
	return true;
}

bool bspView_t::ValidateSurfaces( ) {
	for ( int i = 0; i < RecordCount( LUMP_VERTICES ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p = Record( LUMP_VERTICES, i );
		for ( int field = 0; field < 8; ++field ) {
			const int offset = field < 5 ? field * 4 : 52 + ( field - 5 ) * 4;
			if ( !Finite( p + offset ) ) {
				return Fail( BSP_BAD_FLOAT, LUMP_VERTICES, i );
			}
		}
	}
	for ( int i = 0; i < RecordCount( LUMP_SURFACES ); ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p			 = Record( LUMP_SURFACES, i );
		const int			 type		 = Integer( p + 8 );
		const int			 firstVertex = Integer( p + 12 );
		const int			 vertexCount = Integer( p + 16 );
		const int			 firstIndex	 = Integer( p + 20 );
		const int			 indexCount	 = Integer( p + 24 );
		const int			 fog		 = Integer( p + 4 );
		// Raven flare records can retain an unused zero fog index with no fog lump.
		// Preserve it verbatim; only actual receiving surfaces consume this field.
		if ( !Range( Integer( p ), 1, RecordCount( LUMP_SHADERS ) ) ||
			 ( type != MST_FLARE && fog != -1 && !Range( fog, 1, RecordCount( LUMP_FOGS ) ) ) ||
			 !Range( firstVertex, vertexCount, RecordCount( LUMP_VERTICES ) ) ||
			 !Range( firstIndex, indexCount, RecordCount( LUMP_INDICES ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_SURFACES, i );
		}
		if ( type < MST_PLANAR || type > MST_FLARE || ( type != MST_PATCH && indexCount % 3 != 0 ) ) {
			return Fail( BSP_BAD_SURFACE, LUMP_SURFACES, i );
		}
		if ( type == MST_PATCH ) {
			const int width	 = Integer( p + 140 );
			const int height = Integer( p + 144 );
			if ( width < 3 || height < 3 || width > 129 || height > 129 || !( width & 1 ) || !( height & 1 ) ||
				 width * height != vertexCount ) {
				return Fail( BSP_BAD_SURFACE, LUMP_SURFACES, i );
			}
		}
		if ( !Charge( uint64_t( indexCount ), i ) ) {
			return false;
		}
		for ( int j = 0; j < indexCount; ++j ) {
			if ( !Poll( j ) ) {
				return false;
			}
			if ( !Range( Integer( Record( LUMP_INDICES, firstIndex + j ) ), 1, vertexCount ) ) {
				return Fail( BSP_BAD_REFERENCE, LUMP_INDICES, firstIndex + j );
			}
		}
		for ( int slot = 0; slot < 4; ++slot ) {
			const int page = Integer( p + 36 + slot * 4 );
			if ( page >= 0 && RecordCount( LUMP_LIGHTMAPS ) != 0 && page >= RecordCount( LUMP_LIGHTMAPS ) ) {
				return Fail( BSP_BAD_REFERENCE, LUMP_SURFACES, i );
			}
			if ( page >= 0 && p[ 28 + slot ] < 254 && RecordCount( LUMP_LIGHTMAPS ) != 0 ) {
				if ( !Charge( uint64_t( vertexCount ), i ) ) {
					return false;
				}
				for ( int j = 0; j < vertexCount; ++j ) {
					if ( !Poll( j ) ) {
						return false;
					}
					const unsigned char *uv = Record( LUMP_VERTICES, firstVertex + j ) + 20 + slot * 8;
					if ( !Finite( uv ) || !Finite( uv + 4 ) ) {
						return Fail( BSP_BAD_FLOAT, LUMP_VERTICES, firstVertex + j );
					}
				}
			}
		}
	}
	return true;
}

bool bspView_t::ValidateTree( ) {
	const int count = RecordCount( LUMP_NODES );
	if ( count == 0 ) {
		return true;
	}

	struct frame_t {
		int node;
		int child;
	};

	const size_t work =
		diagnostic.workingBytes + size_t( count ) * 2 + size_t( limits.maximumDepth ) * sizeof( frame_t );
	diagnostic.workingBytes = work;
	if ( work > limits.memoryLimit - size_t( dataLength ) ) {
		return Fail( BSP_MEMORY_LIMIT, LUMP_NODES );
	}
	idList<unsigned char> parents;
	idList<unsigned char> visited;
	idList<frame_t>		  stack;
	parents.SetNum( count );
	visited.SetNum( count );
	stack.SetNum( limits.maximumDepth );
	memset( parents.Ptr( ), 0, count );
	memset( visited.Ptr( ), 0, count );
	for ( int i = 0; i < count; ++i ) {
		if ( !Poll( i ) ) {
			return false;
		}
		const unsigned char *p = Record( LUMP_NODES, i );
		if ( !Range( Integer( p ), 1, RecordCount( LUMP_PLANES ) ) ) {
			return Fail( BSP_BAD_REFERENCE, LUMP_NODES, i );
		}
		if ( !CheckBounds( p + 12, p + 24, false ) ) {
			return Fail( BSP_BAD_BOUNDS, LUMP_NODES, i );
		}
		for ( int side = 0; side < 2; ++side ) {
			const int child = Integer( p + 4 + side * 4 );
			if ( child >= 0 ) {
				if ( child >= count || child == 0 || parents[ child ] != 0 ) {
					return Fail( BSP_BAD_TREE, LUMP_NODES, i );
				}
				parents[ child ] = 1;
			} else if ( -int64_t( child ) - 1 >= RecordCount( LUMP_LEAVES ) ) {
				return Fail( BSP_BAD_REFERENCE, LUMP_NODES, i );
			}
		}
	}
	int depth		 = 1;
	int reached		 = 1;
	stack[ 0 ].node	 = 0;
	stack[ 0 ].child = 0;
	visited[ 0 ]	 = 1;
	while ( depth > 0 ) {
		if ( !Poll( reached ) ) {
			return false;
		}
		if ( depth > diagnostic.treeDepth ) {
			diagnostic.treeDepth = depth;
		}
		frame_t &frame = stack[ depth - 1 ];
		if ( frame.child == 2 ) {
			--depth;
			continue;
		}
		const int child = Integer( Record( LUMP_NODES, frame.node ) + 4 + frame.child * 4 );
		++frame.child;
		if ( child < 0 ) {
			continue;
		}
		if ( visited[ child ] != 0 ) {
			return Fail( BSP_BAD_TREE, LUMP_NODES, child );
		}
		if ( depth >= limits.maximumDepth ) {
			return Fail( BSP_DEPTH_LIMIT, LUMP_NODES, child );
		}
		visited[ child ] = 1;
		++reached;
		stack[ depth ].node	 = child;
		stack[ depth ].child = 0;
		++depth;
	}
	if ( reached != count ) {
		return Fail( BSP_BAD_TREE, LUMP_NODES );
	}
	return true;
}

bool bspView_t::SetSubmapBrushRange( const bspView_t &original ) {
	bspModel_t base;
	bspModel_t world;
	if ( !original.ReadModel( 0, base ) || !ReadModel( 0, world ) || base.firstBrush != world.firstBrush ||
		 base.brushCount > world.brushCount ) {
		return false;
	}
	originalWorldBrushes = base.brushCount - original.SubmapBrushCount( base );
	worldBrushStart		 = world.firstBrush;
	worldBrushCount		 = world.brushCount;
	return true;
}

int bspView_t::SubmapBrushCount( const bspModel_t &world ) const {
	return world.firstBrush == worldBrushStart && world.brushCount == worldBrushCount
			   ? worldBrushCount - originalWorldBrushes
			   : 0;
}

bool bspView_t::IsValid( ) const {
	return valid;
}

const bspDiagnostic_t &bspView_t::Diagnostic( ) const {
	return diagnostic;
}

const unsigned char *bspView_t::LumpData( lumpKind_t kind ) const {
	return valid && kind >= LUMP_ENTITIES && kind < LUMP_COUNT ? data + lumps[ kind ].offset : NULL;
}

int bspView_t::LumpBytes( lumpKind_t kind ) const {
	return valid && kind >= LUMP_ENTITIES && kind < LUMP_COUNT ? lumps[ kind ].bytes : 0;
}

int bspView_t::RecordCount( lumpKind_t kind ) const {
	return data != NULL && kind >= LUMP_ENTITIES && kind < LUMP_COUNT ? lumps[ kind ].bytes / Stride( kind ) : 0;
}

bool bspView_t::ReadVertex( int index, bspVertex_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_VERTICES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_VERTICES, index );
	for ( int axis = 0; axis < 3; ++axis ) {
		out.xyz[ axis ]	   = Scalar( p + axis * 4 );
		out.normal[ axis ] = Scalar( p + 52 + axis * 4 );
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		out.st[ axis ] = Scalar( p + 12 + axis * 4 );
		for ( int slot = 0; slot < 4; ++slot ) {
			out.lightSt[ slot ][ axis ] = Scalar( p + 20 + slot * 8 + axis * 4 );
		}
	}
	memcpy( out.color, p + 64, sizeof( out.color ) );
	return true;
}

bool bspView_t::ReadSurface( int index, bspSurface_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_SURFACES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_SURFACES, index );
	out.shader			   = Integer( p );
	out.fog				   = Integer( p + 4 );
	out.type			   = static_cast<bspSurfaceType_t>( Integer( p + 8 ) );
	out.firstVertex		   = Integer( p + 12 );
	out.vertexCount		   = Integer( p + 16 );
	out.firstIndex		   = Integer( p + 20 );
	out.indexCount		   = Integer( p + 24 );
	out.patchWidth		   = Integer( p + 140 );
	out.patchHeight		   = Integer( p + 144 );
	memcpy( out.lightStyles, p + 28, sizeof( out.lightStyles ) );
	memcpy( out.vertexStyles, p + 32, sizeof( out.vertexStyles ) );
	for ( int slot = 0; slot < 4; ++slot ) {
		out.lightPages[ slot ] = Integer( p + 36 + slot * 4 );
	}
	return true;
}

bool bspView_t::ReadFlareOrigin( int index, float ( &origin )[ 3 ] ) const {
	bspSurface_t surface;
	if ( !ReadSurface( index, surface ) || surface.type != MST_FLARE ) {
		return false;
	}
	// ParseFlare reuses lightmapOrigin and lightmapVecs[2]. RB_SurfaceFlare
	// lifts the drawn sprite three units along this normal, without normalizing it.
	const unsigned char *p = Record( LUMP_SURFACES, index );
	for ( int i = 0; i < 3; ++i ) {
		if ( !Finite( p + 92 + i * 4 ) || !Finite( p + 128 + i * 4 ) ) {
			return false;
		}
		origin[ i ] = Scalar( p + 92 + i * 4 ) + 3.0f * Scalar( p + 128 + i * 4 );
		if ( !FloatIsFinite( origin[ i ] ) ) {
			return false;
		}
	}
	return true;
}

bool bspView_t::ReadShader( int index, bspShader_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_SHADERS ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_SHADERS, index );
	memcpy( out.name, p, 64 );
	out.name[ 64 ]	 = '\0';
	out.surfaceFlags = Unsigned( p + 64 );
	out.contents	 = Unsigned( p + 68 );
	return true;
}

bool bspView_t::ReadPlane( int index, bspPlane_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_PLANES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_PLANES, index );
	for ( int axis = 0; axis < 3; ++axis ) {
		out.normal[ axis ] = Scalar( p + axis * 4 );
	}
	out.distance = Scalar( p + 12 );
	return true;
}

bool bspView_t::ReadModel( int index, bspModel_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_MODELS ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_MODELS, index );
	for ( int axis = 0; axis < 3; ++axis ) {
		out.minimum[ axis ] = Scalar( p + axis * 4 );
		out.maximum[ axis ] = Scalar( p + 12 + axis * 4 );
	}
	out.firstSurface = Integer( p + 24 );
	out.surfaceCount = Integer( p + 28 );
	out.firstBrush	 = Integer( p + 32 );
	out.brushCount	 = Integer( p + 36 );
	return true;
}

bool bspView_t::ReadNode( int index, bspNode_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_NODES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_NODES, index );
	out.plane			   = Integer( p );
	out.children[ 0 ]	   = Integer( p + 4 );
	out.children[ 1 ]	   = Integer( p + 8 );
	return true;
}

bool bspView_t::ReadLeaf( int index, bspLeaf_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_LEAVES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_LEAVES, index );
	out.cluster			   = Integer( p );
	out.firstBrush		   = Integer( p + 40 );
	out.brushCount		   = Integer( p + 44 );
	for ( int bound = 0; bound < 2; ++bound ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			out.bounds[ bound ][ axis ] = Integer( p + 8 + ( bound * 3 + axis ) * 4 );
		}
	}
	return true;
}

bool bspView_t::ReadLeafBrush( int index, int &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_LEAF_BRUSHES ) ) ) {
		return false;
	}
	out = Integer( Record( LUMP_LEAF_BRUSHES, index ) );
	return true;
}

bool bspView_t::ReadFog( int index, bspFog_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_FOGS ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_FOGS, index );
	memcpy( out.shader, p, 64 );
	out.shader[ 64 ] = '\0';
	out.brush		 = Integer( p + 64 );
	out.visibleSide	 = Integer( p + 68 );
	return true;
}

bool bspView_t::ReadBrush( int index, bspBrush_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_BRUSHES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_BRUSHES, index );
	out.firstSide		   = Integer( p );
	out.sideCount		   = Integer( p + 4 );
	out.shader			   = Integer( p + 8 );
	return true;
}

bool bspView_t::ReadBrushSide( int index, bspBrushSide_t &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_BRUSH_SIDES ) ) ) {
		return false;
	}
	const unsigned char *p = Record( LUMP_BRUSH_SIDES, index );
	out.plane			   = Integer( p );
	out.shader			   = Integer( p + 4 );
	out.surface			   = Integer( p + 8 );
	return true;
}

bool bspView_t::ReadIndex( int index, int &out ) const {
	if ( !valid || !Range( index, 1, RecordCount( LUMP_INDICES ) ) ) {
		return false;
	}
	out = Integer( Record( LUMP_INDICES, index ) );
	return true;
}

int bspView_t::FileBytes( ) const {
	return valid ? dataLength : 0;
}

bool bspView_t::FloatIsFinite( float value ) {
	uint32_t bits;
	memcpy( &bits, &value, sizeof( bits ) );
	return ( bits & 0x7f800000u ) != 0x7f800000u;
}

int bspView_t::ClusterCount( ) const {
	return valid ? clusters : 0;
}

int bspView_t::VisibilityRowBytes( ) const {
	return valid ? rowBytes : 0;
}

const char *bspView_t::ErrorText( bspError_t error ) {
	static const char *const messages[] = { "passed",
											"truncated BSP header",
											"unsupported BSP format (expected Raven RBSP v1)",
											"BSP lump lies outside its file/header",
											"BSP lumps overlap",
											"BSP lump has a partial record",
											"BSP index or range is invalid",
											"BSP contains invalid active floating-point data",
											"BSP bounds are reversed or invalid",
											"BSP surface type/patch dimensions are invalid",
											"BSP PVS dimensions/payload are invalid",
											"BSP nodes do not form one rooted tree",
											"BSP tree depth limit exceeded",
											"BSP working-memory limit exceeded",
											"BSP reference-processing limit exceeded",
											"BSP processing cancelled" };
	return error >= BSP_OK && error <= BSP_CANCELLED ? messages[ error ] : "unknown BSP validation error";
}

} // namespace q3converter
