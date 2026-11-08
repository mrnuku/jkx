#include "Q3Lwo.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
namespace {
static const int CACHE_BYTES = 16384;

struct material_t {
	char name[ 320 ];
	int	 shader;

	bool operator<( const material_t &other ) const {
		const int order = memcmp( name, other.name, sizeof( name ) );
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
	return memcmp( a->name, b->name, sizeof( a->name ) );
}

static uint64_t IndexBytes( uint64_t count ) {
	const uint64_t shortCount = count < 0xff00 ? count : 0xff00;
	return shortCount * 2 + ( count - shortCount ) * 4;
}

static bool Decode( const bspView_t &bsp, int index, uint64_t overhead, const lwoSettings_t &settings,
					surfaceMesh_t &mesh, lwoReport_t &report ) {
	geometrySettings_t geometry = settings.geometry;
	geometry.limits.memoryLimit -= size_t( overhead );
	geometry.limits.maximumReferences -= report.references;
	if ( !DecodeSurface( bsp, index, geometry, mesh, report.geometry ) ) {
		report.error = LWO_GEOMETRY_ERROR;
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
} // namespace

bool WriteLwoModel( const bspView_t &bsp, int modelIndex, idFile &file, const lwoSettings_t &settings,
					lwoReport_t &report ) {
	report = lwoReport_t( );
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) ) {
		report.error = LWO_BAD_MODEL;
		return false;
	}
	const int	   shaderCount = bsp.RecordCount( LUMP_SHADERS );
	if ( ( settings.materialNames != NULL && settings.materialNameCount != shaderCount ) ||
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
		if ( !Decode( bsp, model.firstSurface + i, overhead, settings, mesh, report ) ) {
			return false;
		}
		if ( mesh.source.type == 4 ) {
			++report.flares;
			continue;
		}
		if ( !mesh.renderable || mesh.indices.Num( ) == 0 ) {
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
	report.materials = unique;
	if ( count == 0 ) {
		report.error = LWO_BAD_MODEL;
		return false;
	}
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
	const uint64_t total		= 12 + 7 * 8 + tagBytes + report.vertices * 12 + uvBytes + colorBytes + normalBytes +
								  polygonBytes + groupBytes + surfaceBytes;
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
			if ( !Decode( bsp, surface.source, overhead, settings, mesh, report ) ) {
				report.bytesWritten = out.committed;
				return false;
			}
			if ( pass < 4 ) {
				for ( int j = 0; j < mesh.vertices.Num( ); ++j ) {
					if ( !ContinueWrite( settings, report, out, j ) ) {
						return false;
					}
					const meshVertex_t &v = mesh.vertices[ j ];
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
				for ( int j = 0; j < mesh.indices.Num( ); j += 3 ) {
					if ( !ContinueWrite( settings, report, out, j ) ) {
						return false;
					}
					if ( pass == 4 ) {
						out.U16( 3 );
						for ( int corner = 0; corner < 3; ++corner ) {
							out.Index( base + mesh.indices[ j + corner ] );
						}
					} else {
						out.Index( face );
						out.U16( shaderTags[ surface.shader ] );
					}
					++face;
				}
			}
			base += uint32_t( mesh.vertices.Num( ) );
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
	if ( out.Total( ) != total ) {
		report.error = LWO_FORMAT_LIMIT;
		return false;
	}
	out.Flush( );
	report.bytesWritten = out.committed;
	report.error		= out.ok ? LWO_OK : LWO_WRITE_ERROR;
	return out.ok;
}
} // namespace q3converter
