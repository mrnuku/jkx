// Copyright (C) 2026 JKX
#include "Q3Lwo.h"
#include "RavenFlags.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
namespace {
static const int CACHE_BYTES = 16384;

struct material_t {
	char name[ 320 ];
	int	 shader;

	bool operator<( const material_t &other ) const {
		const int order = strcmp( name, other.name );
		return order != 0 ? order > 0 : shader > other.shader;
	}
};

struct surface_t {
	int source;
	int shader;
	int vertices;
	int indices;
};

// A codec buffer, not an alternate filesystem: all I/O goes through idFile.
class lwoWriter_t {
public:
	lwoWriter_t( idFile &target, uint64_t maximum ) : file( target ), limit( maximum ) {
	}

	bool	 ok		   = true;
	uint64_t committed = 0;

	uint64_t Total( ) const {
		return committed + uint64_t( used );
	}

	void Bytes( const void *data, int count ) {
		if ( !ok || count < 0 || uint64_t( count ) > limit - Total( ) ) {
			ok = false;
			return;
		}
		const unsigned char *source = static_cast<const unsigned char *>( data );
		while ( count > 0 && ok ) {
			const int available = CACHE_BYTES - used;
			const int copied	= count < available ? count : available;
			memcpy( cache + used, source, copied );
			used += copied;
			source += copied;
			count -= copied;
			if ( used == CACHE_BYTES ) {
				Flush( );
			}
		}
	}

	void Flush( ) {
		if ( ok && used != 0 ) {
			const int written = file.Write( cache, used );
			if ( written > 0 ) {
				committed += uint64_t( written );
			}
			ok	 = written == used;
			used = 0;
		}
	}

	void U16( unsigned int value ) {
		const unsigned char bytes[ 2 ] = { static_cast<unsigned char>( value >> 8 ),
										   static_cast<unsigned char>( value ) };
		Bytes( bytes, 2 );
	}

	void U32( uint32_t value ) {
		const unsigned char bytes[ 4 ] = {
			static_cast<unsigned char>( value >> 24 ), static_cast<unsigned char>( value >> 16 ),
			static_cast<unsigned char>( value >> 8 ), static_cast<unsigned char>( value ) };
		Bytes( bytes, 4 );
	}

	void Float( float value ) {
		uint32_t bits;
		memcpy( &bits, &value, 4 );
		U32( bits );
	}

	void Index( uint32_t value ) {
		if ( value < 0xff00 ) {
			U16( value );
		} else {
			U32( value | 0xff000000u );
		}
	}

	void ID( const char *name ) {
		Bytes( name, 4 );
	}

	void String( const char *value ) {
		int length = 0;
		while ( value[ length ] != '\0' ) {
			++length;
		}
		Bytes( value, length + 1 );
		if ( ( length + 1 ) & 1 ) {
			const unsigned char zero = 0;
			Bytes( &zero, 1 );
		}
	}

	void Chunk( const char *id, uint64_t size ) {
		ID( id );
		U32( uint32_t( size ) );
	}

private:
	idFile		 &file;
	uint64_t	  limit;
	int			  used = 0;
	unsigned char cache[ CACHE_BYTES ];
};

static int StringBytes( const char *value ) {
	int length = 0;
	while ( value[ length ] != '\0' ) {
		++length;
	}
	return ( length + 2 ) & ~1;
}

static bool MaterialName( const char *prefix, const char *name, char *out ) {
	int used = 0;
	for ( int source = 0; source < 2; ++source ) {
		const char *text = source == 0 ? prefix : name;
		if ( text == NULL ) {
			return false;
		}
		for ( int i = 0; text[ i ] != '\0'; ++i ) {
			if ( used >= 319 ) {
				return false;
			}
			const unsigned char c = static_cast<unsigned char>( text[ i ] );
			out[ used++ ]		  = c == '\\' ? '/' : char( idGameDirPolicy::LowerASCII( c ) );
		}
	}
	out[ used ] = '\0';
	char segment[ 256 ];
	int	 start = 0;
	for ( int i = 0; i <= used; ++i ) {
		if ( out[ i ] == '/' || out[ i ] == '\0' ) {
			const int count = i - start;
			if ( count < 1 || count > 255 ) {
				return false;
			}
			memcpy( segment, out + start, count );
			segment[ count ] = '\0';
			if ( !idGameDirPolicy::IsPortableSegment( segment ) ) {
				return false;
			}
			start = i + 1;
		}
	}
	return used != 0;
}

static int CompareMaterials( const material_t *a, const material_t *b ) {
	return strcmp( a->name, b->name );
}

static uint64_t IndexBytes( uint64_t count ) {
	const uint64_t shortCount = count < 0xff00 ? count : 0xff00;
	return shortCount * 2 + ( count - shortCount ) * 4;
}

// Collapse an affine 3x3 control grid. SpriteQuad checks the resulting full
// UV rectangle, and the deform regenerates its canonical UV orientation.
static bool SpritePatch( const bspView_t &bsp, const bspSurface_t &surface ) {
	if ( surface.patchWidth != 3 || surface.patchHeight != 3 ) {
		return false;
	}
	bspVertex_t control[ 9 ];
	for ( int i = 0; i < 9; ++i ) {
		if ( !bsp.ReadVertex( surface.firstVertex + i, control[ i ] ) ) {
			return false;
		}
	}
	for ( int i = 0; i < 9; ++i ) {
		const float u	= float( i % 3 ) * .5f;
		const int	row = i / 3;
		const float v	= float( row ) * .5f;
		for ( int axis = 0; axis < 2; ++axis ) {
			const double origin = control[ 0 ].st[ axis ];
			const double expected =
				origin + u * ( control[ 2 ].st[ axis ] - origin ) + v * ( control[ 6 ].st[ axis ] - origin );
			if ( control[ i ].st[ axis ] != expected ) {
				return false;
			}
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			const double origin = control[ 0 ].xyz[ axis ];
			const double expected =
				origin + u * ( control[ 2 ].xyz[ axis ] - origin ) + v * ( control[ 6 ].xyz[ axis ] - origin );
			const double delta = control[ i ].xyz[ axis ] - expected;
			if ( !( delta >= -.001 && delta <= .001 ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool SpriteQuad( const surfaceMesh_t &mesh ) {
	if ( mesh.vertices.Num( ) != 4 || mesh.indices.Num( ) != 6 ) {
		return false;
	}
	unsigned int corners = 0;
	unsigned int cornerBits[ 4 ];
	for ( int i = 0; i < 4; ++i ) {
		const meshVertex_t &vertex = mesh.vertices[ i ];
		const float			u	   = vertex.st[ 0 ];
		const float			v	   = vertex.st[ 1 ];
		if ( ( u != 0 && u != 1 ) || ( v != 0 && v != 1 ) ) {
			return false;
		}
		cornerBits[ i ] = 1u << ( int( u ) + 2 * int( v ) );
		corners |= cornerBits[ i ];
		for ( int other = 0; other < i; ++other ) {
			const meshVertex_t &previous = mesh.vertices[ other ];
			if ( vertex.xyz[ 0 ] == previous.xyz[ 0 ] && vertex.xyz[ 1 ] == previous.xyz[ 1 ] &&
				 vertex.xyz[ 2 ] == previous.xyz[ 2 ] ) {
				return false;
			}
		}
	}
	unsigned int triangles[ 2 ];
	for ( int i = 0; i < 2; ++i ) {
		const unsigned int a = cornerBits[ mesh.indices[ i * 3 ] ];
		const unsigned int b = cornerBits[ mesh.indices[ i * 3 + 1 ] ];
		const unsigned int c = cornerBits[ mesh.indices[ i * 3 + 2 ] ];
		if ( a == b || a == c || b == c ) {
			return false;
		}
		triangles[ i ] = a | b | c;
	}
	const unsigned int shared = triangles[ 0 ] & triangles[ 1 ];
	return corners == 15 && ( shared == 6 || shared == 9 );
}

static bool Decode( const bspView_t &bsp, int index, uint64_t overhead, const lwoSettings_t &settings,
					surfaceMesh_t &mesh, lwoReport_t &report ) {
	geometrySettings_t geometry = settings.geometry;
	geometry.limits.memoryLimit -= size_t( overhead );
	geometry.limits.maximumReferences -= report.references;
	bspSurface_t source;
	const bool	 sprite = settings.spriteMaterials != NULL && bsp.ReadSurface( index, source ) &&
						  settings.spriteMaterials[ source.shader ];
	if ( sprite && source.type == MST_PATCH ) {
		if ( !SpritePatch( bsp, source ) ) {
			report.error				= LWO_BAD_SPRITE;
			report.geometry.sourceIndex = index;
			return false;
		}
		geometry.patchSubdivisions = 1;
	}
	if ( !DecodeSurface( bsp, index, geometry, mesh, report.geometry ) ) {
		report.error = LWO_GEOMETRY_ERROR;
		return false;
	}
	if ( settings.facets && settings.facets->offsets[ index ] >= 0 ) {
		const int offset = settings.facets->offsets[ index ];
		if ( mesh.indices.Num( ) % 3 || offset > settings.facets->include.Num( ) - mesh.indices.Num( ) / 3 ) {
			report.error = LWO_BAD_MODEL;
			return false;
		}
		int count = 0;
		for ( int j = 0; j < mesh.indices.Num( ); j += 3 ) {
			if ( !settings.facets->include[ offset + j / 3 ] )
				continue;
			for ( int k = 0; k < 3; ++k )
				mesh.indices[ count++ ] = mesh.indices[ j + k ];
		}
		mesh.indices.SetNum( count, false );
	}
	if ( sprite && mesh.renderable && !SpriteQuad( mesh ) ) {
		report.error = LWO_BAD_SPRITE;
		return false;
	}
	report.references += report.geometry.referencesProcessed;
	const uint64_t peak = report.geometry.requiredBytes + overhead;
	if ( peak > report.peakMemoryBytes ) {
		report.peakMemoryBytes = peak;
	}
	return true;
}

static bool ContinueWrite( const lwoSettings_t &settings, lwoReport_t &report, lwoWriter_t &out, int work ) {
	if ( ( work & 1023 ) != 0 ) {
		return true;
	}
	if ( !out.ok ) {
		report.error		= LWO_WRITE_ERROR;
		report.bytesWritten = out.committed;
		return false;
	}
	if ( settings.geometry.limits.cancelled != NULL &&
		 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
		report.error		  = LWO_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_CANCELLED;
		report.bytesWritten	  = out.committed;
		return false;
	}
	return true;
}

static int SortLwoTags( idList<material_t> &tags, idList<int> &shaderTags, int tagCapacity ) {
	const int tagCount = tags.Num( );
	// Native heap primitives make the sorting storage explicit and bounded;
	// no platform qsort scratch allocation or STL comparator is involved.
	idList<material_t> heap;
	heap.Resize( tagCapacity );
	for ( int i = 0; i < tagCount; ++i ) {
		heap.HeapAdd( tags[ i ] );
	}
	for ( int i = 0; i < tagCount; ++i ) {
		tags[ i ] = heap[ 0 ];
		heap.HeapPop( );
	}
	heap.Clear( );
	int unique = 0;
	for ( int i = 0; i < tagCount; ++i ) {
		const int shader = tags[ i ].shader;
		if ( unique == 0 || CompareMaterials( &tags[ i ], &tags[ unique - 1 ] ) != 0 ) {
			tags[ unique++ ] = tags[ i ];
		}
		shaderTags[ shader ] = unique - 1;
	}
	tags.SetNum( unique, false );
	return unique;
}

static bool WritePreparedLwo( const bspView_t *bsp, const idList<surfaceMesh_t> *staticMeshes,
							  const idList<surface_t> &surfaces, const idList<material_t> &tags,
							  const idList<int> &shaderTags, uint64_t overhead, uint64_t polygonIndexBytes,
							  idFile &file, const lwoSettings_t &settings, lwoReport_t &report );

} // namespace

bool WriteLwoModel( const bspView_t &bsp, int modelIndex, idFile &file, const lwoSettings_t &settings,
					lwoReport_t &report ) {
	report = lwoReport_t( );
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) ||
		 ( settings.nativeSurfaces != NULL && settings.nativeSurfaces->Num( ) != bsp.RecordCount( LUMP_SURFACES ) ) ||
		 ( settings.siblingOwners == NULL ) != ( settings.siblingMaterials == NULL ) ||
		 ( settings.siblingOwners != NULL && settings.siblingOwners->Num( ) != bsp.RecordCount( LUMP_SURFACES ) ) ) {
		report.error = LWO_BAD_MODEL;
		return false;
	}
	const int	   shaderCount = bsp.RecordCount( LUMP_SHADERS );
	if ( ( settings.spriteMaterials != NULL && settings.materialNames == NULL ) ||
		 ( settings.materialNames != NULL && settings.materialNameCount != shaderCount ) ||
		 ( settings.materialNames == NULL && settings.materialNameCount != 0 ) ) {
		report.error = LWO_BAD_MATERIAL;
		return false;
	}
	const int	   tagCapacity = shaderCount < 65535 ? shaderCount : 65535;
	const uint64_t overhead	   = sizeof( lwoWriter_t ) + 4096 + uint64_t( model.surfaceCount ) * sizeof( surface_t ) +
								 uint64_t( shaderCount ) * sizeof( int ) +
								 uint64_t( tagCapacity ) * sizeof( material_t ) * 2;
	if ( overhead + uint64_t( bsp.FileBytes( ) ) + sizeof( bspView_t ) + 1024 > settings.geometry.limits.memoryLimit ) {
		report.error = LWO_MEMORY_LIMIT;
		return false;
	}
	idList<surface_t>  surfaces;
	idList<material_t> tags;
	idList<int>		   shaderTags;
	surfaces.SetNum( model.surfaceCount );
	tags.SetNum( tagCapacity );
	shaderTags.SetNum( shaderCount );
	for ( int i = 0; i < shaderCount; ++i ) {
		shaderTags[ i ] = -1;
	}
	int			  count				= 0;
	int			  tagCount			= 0;
	uint64_t	  polygonIndexBytes = 0;
	surfaceMesh_t mesh;
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		if ( settings.nativeSurfaces != NULL && ( *settings.nativeSurfaces )[ model.firstSurface + i ] ) {
			continue;
		}
		if ( !Decode( bsp, model.firstSurface + i, overhead, settings, mesh, report ) ) {
			return false;
		}
		if ( settings.triangleSoupOnly && mesh.source.type != MST_TRIANGLE_SOUP ) {
			continue;
		}
		if ( mesh.source.type == MST_FLARE ) {
			++report.flares;
			continue;
		}
		const bool fogBoundary =
			settings.omitFogBoundaries && ( mesh.shader.contents & raven::CONTENTS_FOG ) != 0 &&
			( settings.materialNames == NULL || settings.materialNames[ mesh.source.shader ] == NULL );
		if ( !mesh.renderable || mesh.indices.Num( ) == 0 || fogBoundary ||
			 ( settings.requiredShader >= 0 && mesh.source.shader != settings.requiredShader ) ||
			 ( settings.requiredShaderNamePart != NULL &&
			   strstr( mesh.shader.name, settings.requiredShaderNamePart ) == NULL ) ) {
			++report.nonDrawingSurfaces;
			continue;
		}
		if ( shaderTags[ mesh.source.shader ] < 0 ) {
			if ( tagCount == tagCapacity ) {
				report.error = LWO_FORMAT_LIMIT;
				return false;
			}
			material_t &tag = tags[ tagCount ];
			memset( tag.name, 0, sizeof( tag.name ) );
			const char *prefix = settings.materialNames != NULL ? "" : settings.materialPrefix;
			const char *name =
				settings.materialNames != NULL ? settings.materialNames[ mesh.source.shader ] : mesh.shader.name;
			if ( !MaterialName( prefix, name, tag.name ) ) {
				report.error = LWO_BAD_MATERIAL;
				return false;
			}
			tag.shader				 = mesh.source.shader;
			shaderTags[ tag.shader ] = tagCount++;
		}
		surface_t &surface = surfaces[ count++ ];
		surface.source	   = mesh.sourceSurface;
		surface.shader	   = mesh.source.shader;
		surface.vertices   = mesh.vertices.Num( );
		surface.indices	   = mesh.indices.Num( );
		for ( int j = 0; j < mesh.indices.Num( ); ++j ) {
			polygonIndexBytes += report.vertices + uint64_t( mesh.indices[ j ] ) < 0xff00 ? 2 : 4;
		}
		report.vertices += uint64_t( surface.vertices );
		report.triangles += uint64_t( surface.indices / 3 );
		if ( report.vertices > 2000000 || report.triangles > 2000000 ) {
			report.error = LWO_FORMAT_LIMIT;
			return false;
		}
	}
	mesh.Clear( );
	surfaces.SetNum( count, false );
	tags.SetNum( tagCount, false );
	report.materials = SortLwoTags( tags, shaderTags, tagCapacity );
	if ( count == 0 ) {
		report.error = LWO_BAD_MODEL;
		return false;
	}
	return WritePreparedLwo( &bsp, NULL, surfaces, tags, shaderTags, overhead, polygonIndexBytes, file, settings,
							 report );
}

namespace {
static bool WritePreparedLwo( const bspView_t *bsp, const idList<surfaceMesh_t> *staticMeshes,
							  const idList<surface_t> &surfaces, const idList<material_t> &tags,
							  const idList<int> &shaderTags, uint64_t overhead, uint64_t polygonIndexBytes,
							  idFile &file, const lwoSettings_t &settings, lwoReport_t &report ) {
	const int	  unique = tags.Num( );
	const int	  count	 = surfaces.Num( );
	surfaceMesh_t mesh;
	uint64_t tagBytes	  = 0;
	uint64_t surfaceBytes = 0;
	for ( int i = 0; i < unique; ++i ) {
		tagBytes += StringBytes( tags[ i ].name );
		surfaceBytes += 8 + StringBytes( tags[ i ].name ) + 32;
	}
	const uint64_t vx			= IndexBytes( report.vertices );
	const uint64_t uvBytes		= 10 + vx + report.vertices * 8;
	const uint64_t colorBytes	= 12 + vx + report.vertices * 16;
	const uint64_t normalBytes	= 14 + vx + report.vertices * 12;
	const uint64_t polygonBytes = 4 + report.triangles * 2 + polygonIndexBytes;
	const uint64_t groupBytes	= 4 + IndexBytes( report.triangles ) + report.triangles * 2;
	uint32_t	   siblingCount = 0;
	if ( settings.siblingOwners != NULL ) {
		for ( int i = 0; i < surfaces.Num( ); ++i ) {
			if ( ( *settings.siblingOwners )[ surfaces[ i ].source ] == 1 &&
				 settings.siblingMaterials[ surfaces[ i ].shader ] != SIBLING_UV_UNSUPPORTED ) {
				++siblingCount;
			}
		}
	}
	const uint64_t siblingBytes = siblingCount > 0 ? 8 + uint64_t( siblingCount ) * 16 : 0;
	const uint64_t total		= siblingBytes + 12 + 7 * 8 + tagBytes + report.vertices * 12 + uvBytes + colorBytes +
								  normalBytes + polygonBytes + groupBytes + surfaceBytes;
	if ( total > settings.outputLimit || total > 0xffffffffu ) {
		report.error = LWO_FORMAT_LIMIT;
		return false;
	}
	lwoWriter_t out( file, settings.outputLimit );
	out.Chunk( "FORM", total - 8 );
	out.ID( "LWO2" );
	out.Chunk( "TAGS", tagBytes );
	for ( int i = 0; i < unique; ++i ) {
		out.String( tags[ i ].name );
	}
	const char *const chunks[ 6 ] = { "PNTS", "VMAP", "VMAP", "VMAP", "POLS", "PTAG" };
	const uint64_t	  sizes[ 6 ] = { report.vertices * 12, uvBytes, colorBytes, normalBytes, polygonBytes, groupBytes };
	for ( int pass = 0; pass < 6; ++pass ) {
		out.Chunk( chunks[ pass ], sizes[ pass ] );
		if ( pass >= 1 && pass <= 3 ) {
			out.ID( pass == 1 ? "TXUV" : pass == 2 ? "RGBA" : "NORM" );
			out.U16( pass == 1 ? 2 : pass == 2 ? 4 : 3 );
			out.String( pass == 1 ? "uv" : pass == 2 ? "color" : "normal" );
		} else if ( pass == 4 || pass == 5 ) {
			out.ID( pass == 4 ? "FACE" : "SURF" );
		}
		uint32_t base = 0;
		uint32_t face = 0;
		for ( int i = 0; i < count; ++i ) {
			const surface_t &surface = surfaces[ i ];
			if ( bsp != NULL && !Decode( *bsp, surface.source, overhead, settings, mesh, report ) ) {
				report.bytesWritten = out.committed;
				return false;
			}
			const surfaceMesh_t &draw = staticMeshes != NULL ? ( *staticMeshes )[ surface.source ] : mesh;
			if ( pass < 4 ) {
				for ( int j = 0; j < draw.vertices.Num( ); ++j ) {
					if ( !ContinueWrite( settings, report, out, j ) ) {
						return false;
					}
					const meshVertex_t &v = draw.vertices[ j ];
					if ( pass != 0 ) {
						out.Index( base + j );
					}
					if ( pass == 0 || pass == 3 ) {
						const float *point = pass == 0 ? v.xyz : v.normal;
						out.Float( point[ 0 ] );
						out.Float( point[ 2 ] );
						out.Float( point[ 1 ] );
					} else if ( pass == 1 ) {
						out.Float( v.st[ 0 ] );
						out.Float( 1.0f - v.st[ 1 ] );
					} else {
						for ( int channel = 0; channel < 4; ++channel ) {
							const float color = v.color[ 0 ][ channel ];
							out.Float( color < 0.0f ? 0.0f : color > 1.0f ? 1.0f : color );
						}
					}
				}
			} else {
				for ( int j = 0; j < draw.indices.Num( ); j += 3 ) {
					if ( !ContinueWrite( settings, report, out, j ) ) {
						return false;
					}
					if ( pass == 4 ) {
						out.U16( 3 );
						for ( int corner = 0; corner < 3; ++corner ) {
							out.Index( base + draw.indices[ j + corner ] );
						}
					} else {
						out.Index( face );
						out.U16( shaderTags[ surface.shader ] );
					}
					++face;
				}
			}
			base += uint32_t( draw.vertices.Num( ) );
			if ( !out.ok ) {
				report.error		= LWO_WRITE_ERROR;
				report.bytesWritten = out.committed;
				return false;
			}
		}
	}
	for ( int i = 0; i < unique; ++i ) {
		out.Chunk( "SURF", StringBytes( tags[ i ].name ) + 32 );
		out.String( tags[ i ].name );
		out.String( "" );
		out.ID( "COLR" );
		out.U16( 14 );
		out.Float( 1 );
		out.Float( 1 );
		out.Float( 1 );
		out.Index( 0 );
		out.ID( "SMAN" );
		out.U16( 4 );
		out.Float( 3.14159265f );
	}
	// Optional converter metadata. A direct scene export retains the full mesh.
	if ( siblingCount > 0 ) {
		out.Chunk( "Q3SG", uint64_t( siblingCount ) * 16 );
		uint32_t first = 0;
		for ( int i = 0; i < surfaces.Num( ); ++i ) {
			const surface_t &s	   = surfaces[ i ];
			const uint32_t	 faces = s.indices / 3;
			if ( ( *settings.siblingOwners )[ s.source ] == 1 &&
				 settings.siblingMaterials[ s.shader ] != SIBLING_UV_UNSUPPORTED ) {
				out.U32( s.source );
				out.U32( first );
				out.U32( faces );
				out.U32( settings.siblingMaterials[ s.shader ] == SIBLING_UV_REPEAT ? 1 : 0 );
			}
			first += faces;
		}
	}
	if ( out.Total( ) != total ) {
		report.error = LWO_FORMAT_LIMIT;
		return false;
	}
	out.Flush( );
	report.bytesWritten = out.committed;
	report.error		= out.ok ? LWO_OK : LWO_WRITE_ERROR;
	return out.ok;
}
} // namespace

bool WriteLwoStaticMeshes( const idList<surfaceMesh_t> &meshes, idFile &file, const lwoSettings_t &settings,
						   lwoReport_t &report ) {
	report			= lwoReport_t( );
	const int count = meshes.Num( );
	if ( count < 1 || count > 1024 || settings.spriteMaterials != NULL ||
		 ( settings.materialNames != NULL && settings.materialNameCount != count ) ||
		 ( settings.materialNames == NULL && settings.materialNameCount != 0 ) ) {
		report.error = LWO_BAD_MODEL;
		return false;
	}
	uint64_t memory = sizeof( lwoWriter_t ) + 4096 +
					  uint64_t( count ) *
						  ( sizeof( surfaceMesh_t ) + sizeof( surface_t ) + 2 * sizeof( material_t ) + sizeof( int ) );
	for ( int i = 0; i < count; ++i ) {
		memory += uint64_t( meshes[ i ].vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
				  uint64_t( meshes[ i ].indices.NumAllocated( ) ) * sizeof( int );
	}
	report.peakMemoryBytes = memory;
	if ( memory > settings.geometry.limits.memoryLimit ) {
		report.error = LWO_MEMORY_LIMIT;
		return false;
	}
	idList<surface_t>  surfaces;
	idList<material_t> tags;
	idList<int>		   shaderTags;
	surfaces.SetNum( count );
	tags.SetNum( count );
	shaderTags.SetNum( count );
	uint64_t polygonIndexBytes = 0;
	uint64_t work			   = settings.geometry.limits.maximumReferences;
	for ( int i = 0; i < count; ++i ) {
		const surfaceMesh_t &mesh = meshes[ i ];
		if ( !mesh.valid || !mesh.renderable || mesh.vertices.Num( ) < 1 || mesh.indices.Num( ) < 3 ||
			 mesh.indices.Num( ) % 3 != 0 ) {
			report.error = LWO_BAD_MODEL;
			return false;
		}
		const uint64_t references = uint64_t( mesh.vertices.Num( ) ) * 5 + uint64_t( mesh.indices.Num( ) ) * 3;
		if ( references > work ) {
			report.error		  = LWO_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_WORK_LIMIT;
			return false;
		}
		work -= references;
		report.references += references;
		if ( settings.geometry.limits.cancelled != NULL &&
			 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
			report.error		  = LWO_GEOMETRY_ERROR;
			report.geometry.error = GEOMETRY_CANCELLED;
			return false;
		}
		const char *prefix = settings.materialNames != NULL ? "" : settings.materialPrefix;
		const char *name   = settings.materialNames != NULL ? settings.materialNames[ i ] : mesh.shader.name;
		if ( !MaterialName( prefix, name, tags[ i ].name ) ) {
			report.error = LWO_BAD_MATERIAL;
			return false;
		}
		tags[ i ].shader	   = i;
		surfaces[ i ].source   = i;
		surfaces[ i ].shader   = i;
		surfaces[ i ].vertices = mesh.vertices.Num( );
		surfaces[ i ].indices  = mesh.indices.Num( );
		for ( int j = 0; j < mesh.indices.Num( ); ++j ) {
			const int vertex = mesh.indices[ j ];
			if ( vertex < 0 || vertex >= mesh.vertices.Num( ) ) {
				report.error = LWO_BAD_MODEL;
				return false;
			}
			polygonIndexBytes += report.vertices + uint64_t( vertex ) < 0xff00 ? 2 : 4;
		}
		report.vertices += uint64_t( mesh.vertices.Num( ) );
		report.triangles += uint64_t( mesh.indices.Num( ) / 3 );
		if ( report.vertices > 2000000 || report.triangles > 2000000 ) {
			report.error = LWO_FORMAT_LIMIT;
			return false;
		}
	}
	report.materials = SortLwoTags( tags, shaderTags, count );
	return WritePreparedLwo( NULL, &meshes, surfaces, tags, shaderTags, 0, polygonIndexBytes, file, settings, report );
}

} // namespace q3converter
