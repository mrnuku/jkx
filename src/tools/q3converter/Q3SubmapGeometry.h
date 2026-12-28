// Copyright (C) 2026 JKX
#pragma once

#include "Q3Bsp.h"
#include "../../idlib/Endian.h"
#include <math.h>

namespace q3converter {
namespace submapGeometry {

inline void Put( unsigned char *p, uint32_t value ) {
	for ( int i = 0; i < 4; ++i ) {
		p[ i ] = static_cast<unsigned char>( value >> ( i * 8 ) );
	}
}

inline void PutFloat( unsigned char *p, float value ) {
	uint32_t bits;
	memcpy( &bits, &value, sizeof( bits ) );
	Put( p, bits );
}

struct transform_t {
	const float *origin;
	float		 cosine;
	float		 sine;

	void Rotate( unsigned char *p, bool point ) const {
		const float x = ReadLittleFloat32( p );
		const float y = ReadLittleFloat32( p + 4 );
		PutFloat( p, cosine * x - sine * y + ( point ? origin[ 0 ] : 0 ) );
		PutFloat( p + 4, sine * x + cosine * y + ( point ? origin[ 1 ] : 0 ) );
		if ( point ) {
			PutFloat( p + 8, ReadLittleFloat32( p + 8 ) + origin[ 2 ] );
		}
	}

	void Plane( unsigned char *p ) const {
		Rotate( p, false );
		float distance = ReadLittleFloat32( p + 12 );
		for ( int i = 0; i < 3; ++i ) {
			distance += ReadLittleFloat32( p + 4 * i ) * origin[ i ];
		}
		PutFloat( p + 12, distance );
	}

	void Surface( unsigned char *p, bspSurfaceType_t type ) const {
		// dsurface_t stores the flare position here, with color in vecs[0].
		Rotate( p + 92, true );
		if ( type == MST_PATCH ) {
			// The first two vectors are opposite LOD bounds, not directions.
			Rotate( p + 104, true );
			Rotate( p + 116, true );
		} else if ( type == MST_PLANAR ) {
			Rotate( p + 104, false );
			Rotate( p + 116, false );
		}
		Rotate( p + 128, false );
	}
};

// The world needs one contiguous model range. Insert the child world
// immediately after it, then append the remaining child records.
struct splice_t {
	int parentCount;
	int insert;
	int first;
	int count;

	bool World( int index ) const {
		return index >= first && index < first + count;
	}

	int Index( int index, bool child ) const {
		if ( !child ) {
			return index < insert ? index : index + count;
		}
		if ( World( index ) ) {
			return insert + index - first;
		}
		return parentCount + index + ( index < first ? count : 0 );
	}

	bool ModelRange( unsigned char *p, bool child ) const {
		const int start = ReadLittleInt32( p );
		const int n		= ReadLittleInt32( p + 4 );
		// An inline model cannot straddle the insertion or alias a child
		// world surface: the latter would be in two coordinate spaces.
		if ( n &&
			 ( child ? count && start < first + count && start + n > first : start < insert && start + n > insert ) ) {
			return false;
		}
		Put( p, Index( start, child ) );
		return true;
	}
};

// A compiler may share planes, brush sides or draw vertices between
// submodels. Only duplicate a span when the two spaces overlap.
struct spaces_t {
	int parentCount;
	int childCount;
	int begin[ 2 ] = { INT32_MAX, INT32_MAX };
	int end[ 2 ]   = { };

	void Include( bool world, int start, int count ) {
		if ( count > 0 ) {
			if ( start < begin[ world ] ) {
				begin[ world ] = start;
			}
			if ( start + count > end[ world ] ) {
				end[ world ] = start + count;
			}
		}
	}

	int Extra( ) const {
		return begin[ 0 ] < end[ 1 ] && begin[ 1 ] < end[ 0 ] ? end[ 1 ] - begin[ 1 ] : 0;
	}

	int Index( int index, bool world ) const {
		return world && Extra( ) ? parentCount + childCount + ( index - begin[ 1 ] ) : parentCount + index;
	}

	bool World( int i ) const {
		return Extra( ) ? i >= childCount : i >= begin[ 1 ] && i < end[ 1 ];
	}
};

inline void RebasePage( unsigned char *p, int count, int base ) {
	for ( int slot = 0; slot < 4; ++slot ) {
		unsigned char *field = p + 36 + slot * 4;
		const int	   page	 = ReadLittleInt32( field );
		if ( page >= 0 ) {
			// A map without baked pages can contain unused zeroes. They
			// must never start sampling another map's page zero.
			Put( field, count ? page + base : -1 );
		}
	}
}

} // namespace submapGeometry

inline bool MergeSubmapGeometry( const bspView_t &parent, const bspView_t &child, const float origin[ 3 ], float yaw,
								 const char *entities, int entityBytes, idList<unsigned char> &out,
								 const bspSettings_t &limits ) {
	using namespace submapGeometry;
	bspModel_t main;
	bspModel_t sub;
	if ( !parent.ReadModel( 0, main ) || !child.ReadModel( 0, sub ) || !origin || !entities || entityBytes <= 0 ||
		 entityBytes > 4 * 1024 * 1024 || !bspView_t::FloatIsFinite( yaw ) ||
		 !bspView_t::FloatIsFinite( origin[ 0 ] ) || !bspView_t::FloatIsFinite( origin[ 1 ] ) ||
		 !bspView_t::FloatIsFinite( origin[ 2 ] ) ) {
		return false;
	}
	const double	  degrees	= fmod( double( yaw ), 360.0 );
	const double	  radians	= degrees * ( 3.14159265358979323846 / 180.0 );
	const transform_t transform = {
		origin, degrees == 90 || degrees == -90 || degrees == 270 || degrees == -270 ? 0.0f : float( cos( radians ) ),
		degrees == 180 || degrees == -180 ? 0.0f : float( sin( radians ) ) };
	const splice_t surfaces = { parent.RecordCount( LUMP_SURFACES ), main.firstSurface + main.surfaceCount,
								sub.firstSurface, sub.surfaceCount };
	const splice_t brushes	= { parent.RecordCount( LUMP_BRUSHES ), main.firstBrush + main.brushCount, sub.firstBrush,
								sub.brushCount };
	spaces_t	   vertices = { parent.RecordCount( LUMP_VERTICES ), child.RecordCount( LUMP_VERTICES ) };
	spaces_t	   sides	= { parent.RecordCount( LUMP_BRUSH_SIDES ), child.RecordCount( LUMP_BRUSH_SIDES ) };
	spaces_t	   planes	= { parent.RecordCount( LUMP_PLANES ), child.RecordCount( LUMP_PLANES ) };
	uint64_t	   work		= limits.maximumReferences;
	for ( int i = 0; i < child.RecordCount( LUMP_SURFACES ); ++i ) {
		bspSurface_t surface;
		if ( !work || !child.ReadSurface( i, surface ) ) {
			return false;
		}
		--work;
		vertices.Include( surfaces.World( i ), surface.firstVertex, surface.vertexCount );
	}
	for ( int i = 0; i < child.RecordCount( LUMP_BRUSHES ); ++i ) {
		bspBrush_t brush;
		if ( !child.ReadBrush( i, brush ) || uint64_t( brush.sideCount ) > work ) {
			return false;
		}
		work -= brush.sideCount;
		const bool world = brushes.World( i );
		sides.Include( world, brush.firstSide, brush.sideCount );
		for ( int j = 0; j < brush.sideCount; ++j ) {
			bspBrushSide_t side;
			if ( !child.ReadBrushSide( brush.firstSide + j, side ) ) {
				return false;
			}
			planes.Include( world, side.plane, 1 );
		}
	}

	// Keep the parent's spatial tree, visibility and light grid, including
	// world bounds. The native map compiler builds its own spatial partition.
	int		 offsets[ LUMP_COUNT ];
	int		 sizes[ LUMP_COUNT ];
	uint64_t bytes = 152;
	for ( int i = 0; i < LUMP_COUNT; ++i ) {
		const lumpKind_t kind = static_cast<lumpKind_t>( i );
		const bool		 append =
			kind == LUMP_SHADERS || kind == LUMP_PLANES || ( kind >= LUMP_MODELS && kind <= LUMP_LIGHTMAPS );
		uint64_t size = kind == LUMP_ENTITIES ? entityBytes : parent.LumpBytes( kind );
		if ( append ) {
			size += child.LumpBytes( kind );
		}
		if ( kind == LUMP_MODELS ) {
			size -= 40; // model zero was folded into the parent
		} else if ( kind == LUMP_VERTICES ) {
			size += uint64_t( vertices.Extra( ) ) * 80;
		} else if ( kind == LUMP_BRUSH_SIDES ) {
			size += uint64_t( sides.Extra( ) ) * 12;
		} else if ( kind == LUMP_PLANES ) {
			size += uint64_t( planes.Extra( ) ) * 16;
		}
		const uint64_t records = uint64_t( parent.RecordCount( kind ) ) + ( append ? child.RecordCount( kind ) : 0 );
		if ( kind != LUMP_ENTITIES && kind != LUMP_VISIBILITY ) {
			if ( records > work ) {
				return false;
			}
			work -= records;
		}
		bytes = ( bytes + 3 ) & ~uint64_t( 3 );
		if ( bytes + size > INT32_MAX || bytes + size > limits.memoryLimit ) {
			return false;
		}
		offsets[ i ] = int( bytes );
		sizes[ i ]	 = int( size );
		bytes += size;
	}
	const uint64_t held = uint64_t( parent.FileBytes( ) ) + child.FileBytes( );
	if ( held + bytes > limits.memoryLimit || ( limits.cancelled && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	idList<unsigned char> merged;
	merged.SetNum( int( bytes ) );
	unsigned char *data = merged.Ptr( );
	memset( data, 0, size_t( bytes ) );
	memcpy( data, "RBSP", 4 );
	Put( data + 4, 1 );
	for ( int i = 0; i < LUMP_COUNT; ++i ) {
		const lumpKind_t kind = static_cast<lumpKind_t>( i );
		Put( data + 8 + i * 8, offsets[ i ] );
		Put( data + 12 + i * 8, sizes[ i ] );
		unsigned char *dst = data + offsets[ i ];
		if ( kind == LUMP_ENTITIES ) {
			memcpy( dst, entities, entityBytes );
			continue;
		}
		const int parentBytes = parent.LumpBytes( kind );
		memcpy( dst, parent.LumpData( kind ), parentBytes );
		if ( kind == LUMP_BRUSHES || kind == LUMP_SURFACES ) {
			const splice_t &range  = kind == LUMP_BRUSHES ? brushes : surfaces;
			const int		stride = kind == LUMP_BRUSHES ? 12 : 148;
			memmove( dst + ( range.insert + range.count ) * stride, dst + range.insert * stride,
					 parentBytes - range.insert * stride );
			for ( int j = 0; j < child.RecordCount( kind ); ++j ) {
				memcpy( dst + range.Index( j, true ) * stride, child.LumpData( kind ) + j * stride, stride );
			}
		} else if ( sizes[ i ] > parentBytes ) {
			const int skip		 = kind == LUMP_MODELS ? 40 : 0;
			const int childBytes = child.LumpBytes( kind ) - skip;
			memcpy( dst + parentBytes, child.LumpData( kind ) + skip, childBytes );
			if ( sizes[ i ] > parentBytes + childBytes ) {
				const spaces_t &space  = kind == LUMP_PLANES ? planes : kind == LUMP_VERTICES ? vertices : sides;
				const int		stride = kind == LUMP_PLANES ? 16 : kind == LUMP_VERTICES ? 80 : 12;
				memcpy( dst + parentBytes + childBytes, child.LumpData( kind ) + space.begin[ 1 ] * stride,
						space.Extra( ) * stride );
			}
		}
	}

	unsigned char *models = data + offsets[ LUMP_MODELS ];
	Put( models + 28, main.surfaceCount + sub.surfaceCount );
	Put( models + 36, main.brushCount + sub.brushCount );
	for ( int i = 1; i < sizes[ LUMP_MODELS ] / 40; ++i ) {
		const bool local = i >= parent.RecordCount( LUMP_MODELS );
		if ( !surfaces.ModelRange( models + 40 * i + 24, local ) ||
			 !brushes.ModelRange( models + 40 * i + 32, local ) ) {
			return false;
		}
	}
	for ( int kind = LUMP_LEAF_SURFACES; kind <= LUMP_LEAF_BRUSHES; ++kind ) {
		const splice_t &range = kind == LUMP_LEAF_SURFACES ? surfaces : brushes;
		for ( int i = 0; i < sizes[ kind ]; i += 4 ) {
			unsigned char *field = data + offsets[ kind ] + i;
			Put( field, range.Index( ReadLittleInt32( field ), false ) );
		}
	}
	for ( int i = 0; i < sizes[ LUMP_FOGS ] / 72; ++i ) {
		unsigned char *field = data + offsets[ LUMP_FOGS ] + i * 72 + 64;
		const int	   brush = ReadLittleInt32( field );
		if ( brush >= 0 ) {
			Put( field, brushes.Index( brush, i >= parent.RecordCount( LUMP_FOGS ) ) );
		}
	}
	const int shaders = parent.RecordCount( LUMP_SHADERS );
	for ( int i = 0; i < child.RecordCount( LUMP_BRUSHES ); ++i ) {
		unsigned char *p = data + offsets[ LUMP_BRUSHES ] + brushes.Index( i, true ) * 12;
		Put( p, sides.Index( ReadLittleInt32( p ), brushes.World( i ) ) );
		Put( p + 8, shaders + ReadLittleInt32( p + 8 ) );
	}
	for ( int i = 0; i < sizes[ LUMP_BRUSH_SIDES ] / 12; ++i ) {
		unsigned char *p	 = data + offsets[ LUMP_BRUSH_SIDES ] + i * 12;
		const bool	   local = i >= sides.parentCount;
		if ( local ) {
			Put( p, planes.Index( ReadLittleInt32( p ), sides.World( i - sides.parentCount ) ) );
			Put( p + 4, shaders + ReadLittleInt32( p + 4 ) );
		}
		const int face = ReadLittleInt32( p + 8 );
		if ( face >= 0 ) {
			const int total = local ? child.RecordCount( LUMP_SURFACES ) : surfaces.parentCount;
			Put( p + 8, face < total ? surfaces.Index( face, local ) : -1 );
		}
	}
	for ( int i = 0; i < planes.childCount + planes.Extra( ); ++i ) {
		if ( planes.World( i ) ) {
			transform.Plane( data + offsets[ LUMP_PLANES ] + ( planes.parentCount + i ) * 16 );
		}
	}
	for ( int i = 0; i < vertices.childCount + vertices.Extra( ); ++i ) {
		if ( vertices.World( i ) ) {
			unsigned char *p = data + offsets[ LUMP_VERTICES ] + ( vertices.parentCount + i ) * 80;
			transform.Rotate( p, true );
			transform.Rotate( p + 52, false );
		}
	}
	const int pages = parent.RecordCount( LUMP_LIGHTMAPS );
	if ( !pages && child.RecordCount( LUMP_LIGHTMAPS ) ) {
		for ( int i = 0; i < surfaces.parentCount; ++i ) {
			RebasePage( data + offsets[ LUMP_SURFACES ] + surfaces.Index( i, false ) * 148, 0, 0 );
		}
	}
	for ( int i = 0; i < child.RecordCount( LUMP_SURFACES ); ++i ) {
		const bool			   world = surfaces.World( i );
		unsigned char		  *p	 = data + offsets[ LUMP_SURFACES ] + surfaces.Index( i, true ) * 148;
		const bspSurfaceType_t type	 = static_cast<bspSurfaceType_t>( ReadLittleInt32( p + 8 ) );
		Put( p, shaders + ReadLittleInt32( p ) );
		if ( type != MST_FLARE && ReadLittleInt32( p + 4 ) >= 0 ) {
			Put( p + 4, parent.RecordCount( LUMP_FOGS ) + ReadLittleInt32( p + 4 ) );
		}
		Put( p + 12, vertices.Index( ReadLittleInt32( p + 12 ), world && ReadLittleInt32( p + 16 ) > 0 ) );
		Put( p + 20, parent.RecordCount( LUMP_INDICES ) + ReadLittleInt32( p + 20 ) );
		// Draw indices are already relative to the surface's first vertex.
		RebasePage( p, child.RecordCount( LUMP_LIGHTMAPS ), pages );
		if ( world ) {
			transform.Surface( p, type );
		}
	}
	bspSettings_t remaining		= limits;
	remaining.maximumReferences = work;
	remaining.memoryLimit -= size_t( held );
	bspView_t result;
	if ( !result.Open( data, merged.Num( ), remaining ) ) {
		return false;
	}
	out.Swap( merged );
	return true;
}

} // namespace q3converter
