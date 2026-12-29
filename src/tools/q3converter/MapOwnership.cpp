// Copyright (C) 2026 JKX
#include "MapOwnership.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace q3converter {
namespace {
float SampleDistance( const bspPlane_t &plane, const idVec3 &sample ) {
	return plane.normal[ 0 ] * sample[ 0 ] + plane.normal[ 1 ] * sample[ 1 ] + plane.normal[ 2 ] * sample[ 2 ] -
		   plane.distance;
}

// Match the converter's projected 1/16-unit Raven vertex snap allowance.
float SampleTolerance( const bspPlane_t &plane ) {
	return ( fabsf( plane.normal[ 0 ] ) + fabsf( plane.normal[ 1 ] ) + fabsf( plane.normal[ 2 ] ) ) / 16.0f + 0.0005f;
}

// A sample on a seam may also touch the adjacent wall. For an inferred
// planar link require the entire draw record to lie on this oriented plane.
bool SameFace( const bspView_t &bsp, const bspSurface_t &face, const bspPlane_t &plane ) {
	for ( int i = 0; i < face.vertexCount; ++i ) {
		bspVertex_t v;
		if ( !bsp.ReadVertex( face.firstVertex + i, v ) )
			return false;
		float distance = -plane.distance, facing = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			distance += plane.normal[ axis ] * v.xyz[ axis ];
			facing += plane.normal[ axis ] * v.normal[ axis ];
		}
		if ( fabsf( distance ) > SampleTolerance( plane ) || facing < 0.99f )
			return false;
	}
	return face.vertexCount >= 3;
}

int DrawShader( const char *line ) {
	const char *suffix = strrchr( line, '_' );
	int			shader;
	char		tail[ 12 ];
	if ( suffix && sscanf( suffix, "_m%d%11s", &shader, tail ) == 2 && !strcmp( tail, "/material\"" ) )
		return shader;
	return -1;
}
}

bool mapOwnership_t::Init( const bspView_t &bsp, const char *mapText, int mapBytes ) {
	source = NULL;
	if ( !bsp.ReadModel( 0, world ) || !mapText || mapBytes <= 0 )
		return false;
	sides.Clear( );
	faces.Clear( );
	exports.Clear( );
	sides.SetGranularity( 4096 );
	faces.SetGranularity( 4096 );
	exports.SetGranularity( 1024 );
	linked.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
	for ( int i = 0; i < linked.Num( ); ++i )
		linked[ i ] = false;
	byBrush.SetNum( bsp.RecordCount( LUMP_BRUSHES ) );
	byShader.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
	for ( int i = 0; i < byBrush.Num( ); ++i )
		byBrush[ i ] = -2; // No original brush marker in this export.
	for ( int i = 0; i < byShader.Num( ); ++i )
		byShader[ i ] = -1;
	for ( int i = world.firstBrush; i < world.firstBrush + world.brushCount; ++i ) {
		bspBrush_t brush;
		if ( !bsp.ReadBrush( i, brush ) )
			return false;
		for ( int j = 0; j < brush.sideCount; ++j ) {
			bspBrushSide_t side;
			if ( !bsp.ReadBrushSide( brush.firstSide + j, side ) || side.shader < 0 || side.shader >= byShader.Num( ) )
				return false;
			sourceSide_t owner = { i, j, side.surface, byShader[ side.shader ], { } };
			bspSurface_t face;
			if ( side.surface > 0 && bsp.ReadSurface( side.surface, face ) && face.shader == side.shader )
				linked[ side.surface ] = true;
			if ( !bsp.ReadPlane( side.plane, owner.plane ) )
				return false;
			byShader[ side.shader ] = sides.Append( owner );
		}
	}

	// Read only the converter's generated records. A nonblocking source
	// brush can have no world primitive and several later draw fragments.
	int			brush = -1, render = -1, active = -1;
	const char *end = mapText + mapBytes;
	for ( const char *cursor = mapText; cursor < end; ) {
		const char *nl	   = static_cast<const char *>( memchr( cursor, '\n', end - cursor ) );
		int			length = int( ( nl ? nl : end ) - cursor );
		if ( length && cursor[ length - 1 ] == '\r' )
			--length;
		char line[ 2048 ];
		if ( length >= int( sizeof( line ) ) ) {
			if ( active >= 0 )
				return false;
			cursor = nl ? nl + 1 : end;
			continue;
		}
		memcpy( line, cursor, length );
		line[ length ] = '\0';
		cursor		   = nl ? nl + 1 : end;
		int number;
		if ( sscanf( line, "// source brush %d", &number ) == 1 ) {
			if ( number < 0 || number >= byBrush.Num( ) )
				return false;
			brush = number;
			if ( byBrush[ brush ] == -2 )
				byBrush[ brush ] = -1;
		} else if ( sscanf( line, "\"name\" \"q3_render_brush_%d", &number ) == 1 ) {
			render = number;
		} else if ( sscanf( line, "// draw surface %d", &number ) == 1 ) {
			brush = render;
		} else if ( !strcmp( line, "brushDef3" ) && brush >= 0 && brush < byBrush.Num( ) ) {
			const exportedBrush_t record = { faces.Num( ), 0, byBrush[ brush ], render >= 0 };
			active						 = exports.Append( record );
			byBrush[ brush ]			 = active;
			brush						 = -1;
		} else if ( active >= 0 && line[ 0 ] == '(' ) {
			exportedSide_t face;
			float		  *normal = face.plane.normal;
			if ( sscanf( line, "( %f %f %f %f", &normal[ 0 ], &normal[ 1 ], &normal[ 2 ], &face.plane.distance ) != 4 )
				return false;
			face.plane.distance = -face.plane.distance;
			face.shader			= DrawShader( line );
			faces.Append( face );
			++exports[ active ].count;
		} else if ( line[ 0 ] == '}' ) {
			active = -1;
			brush  = -1;
		} else if ( !strcmp( line, "// end nonblocking source brush" ) ) {
			render = -1;
		}
	}
	source = &bsp;
	return true;
}

bool mapOwnership_t::Contains( int brush, const idVec3 &point ) const {
	bspBrush_t hull;
	if ( !source->ReadBrush( brush, hull ) )
		return false;
	for ( int i = 0; i < hull.sideCount; ++i ) {
		bspBrushSide_t side;
		bspPlane_t	   plane;
		if ( !source->ReadBrushSide( hull.firstSide + i, side ) || !source->ReadPlane( side.plane, plane ) ||
			 SampleDistance( plane, point ) > SampleTolerance( plane ) )
			return false;
	}
	return true;
}

void mapOwnership_t::CheckExport( const sourceSide_t &side, int shader, const idVec3 &point,
								  mapOwner_t &result ) const {
	// A coalesced sibling need not have its own comment. Require the
	// textured plane AND containment by the actual emitted fragment.
	for ( int i = byBrush[ side.brush ]; i >= 0; i = exports[ i ].next ) {
		const exportedBrush_t &brush = exports[ i ];
		result.renderOnly |= brush.renderOnly;
		bool textured = false;
		for ( int j = 0; j < brush.count; ++j ) {
			const exportedSide_t &face = faces[ brush.first + j ];
			if ( SampleDistance( face.plane, point ) > SampleTolerance( face.plane ) ) {
				textured = false;
				break;
			}
			if ( face.shader != shader || fabsf( face.plane.distance - side.plane.distance ) > 0.001f )
				continue;
			bool same = true;
			for ( int axis = 0; axis < 3; ++axis )
				same &= fabsf( face.plane.normal[ axis ] - side.plane.normal[ axis ] ) < 0.00001f;
			textured |= same;
		}
		if ( textured && brush.count >= 4 ) {
			result.exported = true;
			return;
		}
	}
}

// A welded corner can put the sample off a linked side. Require a real
// supporting edge and compatible facing before projecting back to that side.
static bool WeldedSide( const coverageTriangle_t &triangle, const bspPlane_t &plane ) {
	int onPlane = 0;
	for ( const auto &vertex : triangle.points ) {
		const float offset = fabsf( SampleDistance( plane, vertex ) );
		if ( offset > 0.5f )
			return false;
		if ( offset <= SampleTolerance( plane ) )
			++onPlane;
	}
	if ( onPlane < 2 )
		return false;
	double lengthSquared = 0, facing = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const int	 j = ( axis + 1 ) % 3, k = ( axis + 2 ) % 3;
		const auto	&p		   = triangle.points;
		const double component = ( double( p[ 2 ][ j ] ) - p[ 0 ][ j ] ) * ( double( p[ 1 ][ k ] ) - p[ 0 ][ k ] ) -
								 ( double( p[ 2 ][ k ] ) - p[ 0 ][ k ] ) * ( double( p[ 1 ][ j ] ) - p[ 0 ][ j ] );
		lengthSquared += component * component;
		facing += component * plane.normal[ axis ];
	}
	return facing > 0 && facing * facing * 1.01 >= lengthSquared;
}

mapOwner_t mapOwnership_t::Resolve( int surface, const idVec3 &sample, const coverageTriangle_t &triangle ) const {
	mapOwner_t	 result;
	bspSurface_t face;
	if ( !source || surface < world.firstSurface || surface >= world.firstSurface + world.surfaceCount ||
		 !source->ReadSurface( surface, face ) || face.shader < 0 || face.shader >= byShader.Num( ) ||
		 ( face.type != MST_PLANAR && face.type != MST_TRIANGLE_SOUP ) )
		return result;
	for ( int i = 0; i < 3; ++i )
		if ( !bspView_t::FloatIsFinite( sample[ i ] ) )
			return result;
	// One indexed surface can span several brush sides. Conversely a side
	// links at most one draw record, even when the compiler split the face.
	int	   best = -1, bestRank = 0;
	idVec3 contact;
	for ( int i = byShader[ face.shader ]; i >= 0; i = sides[ i ].next ) {
		const sourceSide_t &side	  = sides[ i ];
		const bool			direct	  = side.surface == surface && surface != 0;
		const float			distance  = SampleDistance( side.plane, sample );
		const bool			projected = fabsf( distance ) > SampleTolerance( side.plane );
		const int			rank	  = direct ? ( projected ? 2 : 3 ) : 1;
		if ( rank < bestRank ||
			 ( projected && ( !direct || fabsf( distance ) > 0.5f || !WeldedSide( triangle, side.plane ) ) ) ||
			 ( !direct && face.type == MST_PLANAR && !SameFace( *source, face, side.plane ) ) )
			continue;
		idVec3 point;
		for ( int j = 0; j < 3; ++j )
			point[ j ] = sample[ j ] - ( projected ? distance * side.plane.normal[ j ] : 0.0f );
		if ( !Contains( side.brush, point ) )
			continue;
		if ( rank > bestRank )
			result.matches = 0;
		if ( ++result.matches == 1 ) {
			result.brush	 = side.brush;
			result.side		 = side.side;
			result.direct	 = direct;
			result.projected = projected;
			result.plane	 = side.plane;
			memcpy( contact, point, sizeof( point ) );
			bestRank = rank;
			best	 = i;
		}
	}
	if ( result.matches == 1 && byBrush[ result.brush ] != -2 ) {
		CheckExport( sides[ best ], face.shader, contact, result );
		result.candidate = result.exported ? "dmap" : "converter";
	}
	return result;
}
}
