// Copyright (C) 2026 JKX
// Offline comparison of Raven world faces with their compiled render triangles.
#include "MapCoverage.h"
#include "MapOwnership.h"
#include "Q3Entities.h"
#include "Q3MapList.h"
#include "RavenFlags.h"
#include <ctype.h>
#include <errno.h>

namespace q3converter {
namespace {
bool Load( const char *path, idList<char> &bytes, int limit ) {
	FILE *file = fopen( path, "rb" );
	if ( !file ) {
		return false;
	}
	long length = fseek( file, 0, SEEK_END ) == 0 ? ftell( file ) : -1;
	bool ok		= length > 0 && length <= limit && fseek( file, 0, SEEK_SET ) == 0;
	if ( ok ) {
		bytes.SetNum( int( length ) + 1 );
		ok					   = fread( bytes.Ptr( ), 1, length, file ) == size_t( length );
		bytes[ int( length ) ] = 0;
	}
	fclose( file );
	return ok;
}

// Read only the model section of the text PROC. The area graph, shadow
// volumes and light data are not drawn world surfaces.
class procReader_t {
	const char *cursor;

	bool Space( ) {
		for ( ;; ) {
			while ( isspace( ( unsigned char )*cursor ) )
				++cursor;
			if ( cursor[ 0 ] != '/' || cursor[ 1 ] != '*' )
				return *cursor != 0;
			cursor = strstr( cursor + 2, "*/" );
			if ( !cursor )
				return false;
			cursor += 2;
		}
	}

	bool Take( const char *word ) {
		if ( !Space( ) || strncmp( cursor, word, strlen( word ) ) )
			return false;
		cursor += strlen( word );
		return true;
	}

	bool String( char ( &out )[ 512 ] ) {
		if ( !Take( "\"" ) )
			return false;
		const char *end = strchr( cursor, '"' );
		if ( !end || end - cursor >= 512 )
			return false;
		memcpy( out, cursor, end - cursor );
		out[ end - cursor ] = 0;
		cursor				= end + 1;
		return true;
	}

	bool Number( unsigned &out, unsigned limit ) {
		if ( !Space( ) || !isdigit( ( unsigned char )*cursor ) )
			return false;
		char *end;
		errno			= 0;
		unsigned long n = strtoul( cursor, &end, 10 );
		if ( errno || n > limit )
			return false;
		out	   = unsigned( n );
		cursor = end;
		return true;
	}

	bool Vertex( float *xyz ) {
		if ( !Take( "(" ) )
			return false;
		int n = 0;
		while ( Space( ) && *cursor != ')' ) {
			char *end;
			float value = strtof( cursor, &end );
			if ( end == cursor || !std::isfinite( value ) || n >= 12 )
				return false;
			if ( n < 3 )
				xyz[ n ] = value;
			++n;
			cursor = end;
		}
		return cursor && ( n == 8 || n == 12 ) && Take( ")" );
	}

	// The native material bank identifies a shader by its BSP table slot.
	static int Material( const char *path, int shaderCount ) {
		const char *suffix = strrchr( path, '_' );
		if ( !suffix || suffix[ 1 ] != 'm' || !isdigit( ( unsigned char )suffix[ 2 ] ) )
			return -1;
		char *end;
		long  slot = strtol( suffix + 2, &end, 10 );
		return slot >= 0 && slot < shaderCount && !strcmp( end, "/material" ) ? int( slot ) : -1;
	}

public:
	idList<procNode_t> areas;

	struct material_t {
		char name[ 512 ];
		int	 triangles;
	};

	idList<material_t> materials;

	bool ReadNodes( ) {
		if ( !cursor )
			return false;
		if ( !strncmp( cursor, "interAreaPortals", 16 ) ) {
			cursor = strchr( cursor, '}' );
			if ( !cursor )
				return false;
			++cursor;
		}
		if ( !Space( ) || strncmp( cursor, "nodes", 5 ) )
			return cursor && ( !*cursor || !strncmp( cursor, "shadowModel", 11 ) );
		unsigned count;
		if ( !Take( "nodes" ) || !Take( "{" ) || !Number( count, 1u << 21 ) )
			return false;
		areas.SetNum( count );
		for ( unsigned i = 0; i < count; ++i ) {
			procNode_t &node = areas[ i ];
			if ( !Take( "(" ) )
				return false;
			for ( double &f : node.plane ) {
				if ( !Space( ) )
					return false;
				char *end;
				f = strtod( cursor, &end );
				if ( end == cursor || !std::isfinite( f ) )
					return false;
				cursor = end;
			}
			if ( !Take( ")" ) )
				return false;
			for ( int &child : node.child ) {
				if ( !Space( ) )
					return false;
				char *end;
				long  n = strtol( cursor, &end, 10 );
				if ( end == cursor || n < -65536 || ( n > 0 && ( n <= long( i ) || n >= long( count ) ) ) )
					return false;
				child  = int( n );
				cursor = end;
			}
		}
		return Take( "}" );
	}

	unsigned crc = 0;

	bool ReadValidationTree( const char *text ) {
		cursor = text;
		unsigned version;
		unsigned geometry;
		if ( areas.Num( ) || !Take( "validationTree" ) || !Number( version, 1 ) || version != 1 ||
			 !Number( geometry, UINT_MAX ) || geometry != crc || !Space( ) || !ReadNodes( ) || !areas.Num( ) ||
			 Space( ) || !cursor ) {
			return false;
		}
		for ( int i = 0; i < areas.Num( ); ++i ) {
			for ( int child : areas[ i ].child ) {
				if ( child < -1 ) {
					return false;
				}
			}
		}
		return true;
	}

	bool Read( const char *text, int shaderCount, idList<coverageTriangle_t> &targets ) {
		cursor = text;
		if ( !Take( "PROC" ) || !Take( "\"4\"" ) || !Number( crc, UINT_MAX ) )
			return false;
		targets.SetGranularity( 16384 );

		struct position_t {
			float xyz[ 3 ];
		};

		idList<position_t> vertices;
		bool			   area = false;
		while ( Space( ) ) {
			if ( strncmp( cursor, "model", 5 ) ) {
				if ( strncmp( cursor, "interAreaPortals", 16 ) && strncmp( cursor, "nodes", 5 ) &&
					 strncmp( cursor, "shadowModel", 11 ) )
					return false;
				break;
			}
			char	 name[ 512 ];
			unsigned surfaces, sky;
			if ( !Take( "model" ) || !Take( "{" ) || !String( name ) || !Number( surfaces, 65536 ) || !Space( ) )
				return false;
			if ( *cursor != '{' && *cursor != '}' && !Number( sky, 1 ) )
				return false;
			const bool world = !strncmp( name, "_area", 5 );
			area |= world;
			const bool draw = world || !strncmp( name, "q3_render_brush_", 16 );
			for ( unsigned s = 0; s < surfaces; ++s ) {
				unsigned count, indices;
				if ( !Take( "{" ) || !String( name ) || !Number( count, 1u << 20 ) || !Number( indices, 1u << 24 ) ||
					 indices % 3 || ( indices && !count ) )
					return false;
				int material = draw ? Material( name, shaderCount ) : -1;
				if ( world && !shaderCount && indices ) {
					for ( int k = 0; k < materials.Num( ); ++k ) {
						if ( !strcmp( materials[ k ].name, name ) ) {
							materials[ k ].triangles += indices / 3;
							break;
						}
					}
				}
				vertices.SetNum( count );
				for ( unsigned i = 0; i < count; ++i )
					if ( !Vertex( vertices[ i ].xyz ) )
						return false;
				for ( unsigned i = 0; i < indices; i += 3 ) {
					coverageTriangle_t tri;
					tri.material = material;
					for ( int c = 0; c < 3; ++c ) {
						unsigned index;
						if ( !Number( index, count - 1 ) )
							return false;
						memcpy( tri.points[ c ], vertices[ index ].xyz, sizeof( tri.points[ c ] ) );
					}
					if ( material >= 0 ) {
						if ( targets.Num( ) >= 4000000 )
							return false;
						targets.Append( tri );
					}
				}
				if ( !Take( "}" ) )
					return false;
			}
			if ( !Take( "}" ) )
				return false;
		}
		return cursor && area && ( !shaderCount || targets.Num( ) > 0 ) && ReadNodes( );
	}
};

// A one-area PROC can omit its tree entirely. Raven's negative cluster
// marks opaque leaves and provides the original visibility boundary.
bool SourceAreas( const bspView_t &bsp, idList<procNode_t> &areas ) {
	areas.SetNum( bsp.RecordCount( LUMP_NODES ) );
	for ( int i = 0; i < areas.Num( ); ++i ) {
		bspNode_t  node;
		bspPlane_t plane;
		if ( !bsp.ReadNode( i, node ) || !bsp.ReadPlane( node.plane, plane ) )
			return false;
		for ( int j = 0; j < 3; ++j )
			areas[ i ].plane[ j ] = plane.normal[ j ];
		areas[ i ].plane[ 3 ] = -plane.distance;
		for ( int j = 0; j < 2; ++j ) {
			int n = node.children[ j ];
			if ( n < 0 ) {
				bspLeaf_t leaf;
				if ( !bsp.ReadLeaf( -( n + 1 ), leaf ) )
					return false;
				n = leaf.cluster < 0 ? 0 : -1;
			} else if ( n <= i || n >= areas.Num( ) )
				return false;
			areas[ i ].child[ j ] = n;
		}
	}
	return true;
}

bool LoadExclusions( const char *path, bool hasSun, const bspView_t &bsp, idList<bool> &skip ) {
	FILE *file = fopen( path, "rb" );
	if ( !file )
		return false;
	char line[ 2048 ];
	bool ok = fgets( line, sizeof( line ), file ) && !strncmp( line, "surface\ttype\tmaterial\t", 22 );
	while ( ok && fgets( line, sizeof( line ), file ) ) {
		int			 id, kind, triangles;
		char		 material[ 65 ], status[ 64 ];
		bspSurface_t face;
		bspShader_t	 shader;
		ok = sscanf( line, "%d\t%d\t%64[^\t]\t%d\t%*d\t%*d\t%*d\t%*s\t%63s", &id, &kind, material, &triangles,
					 status ) == 5 &&
			 bsp.ReadSurface( id, face ) && bsp.ReadShader( face.shader, shader ) && !strcmp( shader.name, material ) &&
			 int( face.type ) == kind && face.indexCount / 3 == triangles;
		if ( ok && ( !strcmp( status, "non-drawing" ) || ( hasSun && !strcmp( status, "replaced-by-sun" ) ) ) )
			skip[ id ] = true;
	}
	ok = ok && !ferror( file );
	fclose( file );
	return ok;
}

// Detail solids need not split the area tree. Check the original leaf's
// brush list and require strict interior containment, never mere contact.
bool Buried( const bspView_t &bsp, const double *point, uint64_t &work, const coverageTriangle_t &triangle,
			 bool &opposed ) {
	double normal[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		const int	u = ( i + 1 ) % 3, v = ( i + 2 ) % 3;
		const auto &p = triangle.points;
		normal[ i ]	  = ( double( p[ 2 ][ u ] ) - p[ 0 ][ u ] ) * ( double( p[ 1 ][ v ] ) - p[ 0 ][ v ] ) -
						( double( p[ 2 ][ v ] ) - p[ 0 ][ v ] ) * ( double( p[ 1 ][ u ] ) - p[ 0 ][ u ] );
	}
	opposed = false;
	// At a BSP split, query the leaf immediately in front of the draw.
	const double length = sqrt( normal[ 0 ] * normal[ 0 ] + normal[ 1 ] * normal[ 1 ] + normal[ 2 ] * normal[ 2 ] );
	if ( !( length > 0 ) )
		return false;
	int index = 0;
	while ( index >= 0 ) {
		bspNode_t  node;
		bspPlane_t plane;
		if ( !work || !bsp.ReadNode( index, node ) || !bsp.ReadPlane( node.plane, plane ) )
			return false;
		--work;
		double d = -plane.distance;
		for ( int j = 0; j < 3; j++ )
			d += ( point[ j ] + normal[ j ] * ( 0.001 / length ) ) * plane.normal[ j ];
		index = node.children[ d < 0 ];
	}
	bspLeaf_t leaf;
	if ( !bsp.ReadLeaf( -( index + 1 ), leaf ) )
		return false;
	for ( int i = 0; i < leaf.brushCount; i++ ) {
		int			id;
		bspBrush_t	brush;
		bspShader_t shader;
		if ( !work || !bsp.ReadLeafBrush( leaf.firstBrush + i, id ) || !bsp.ReadBrush( id, brush ) ||
			 !bsp.ReadShader( brush.shader, shader ) )
			return false;
		--work;
		if ( ( shader.contents & ( raven::CONTENTS_SOLID | raven::CONTENTS_TRANSLUCENT ) ) != raven::CONTENTS_SOLID ||
			 brush.sideCount < 4 )
			continue;
		bool inside = true;
		bool contact = false;
		bool deep	 = true;
		for ( int j = 0; j < brush.sideCount; j++ ) {
			bspBrushSide_t side;
			bspPlane_t	   plane;
			if ( !work || !bsp.ReadBrushSide( brush.firstSide + j, side ) || !bsp.ReadPlane( side.plane, plane ) )
				return false;
			--work;
			double d = -plane.distance;
			for ( int k = 0; k < 3; k++ )
				d += point[ k ] * plane.normal[ k ];
			// Facing into a flush opaque neighbour is different from lying
			// inside it. Keep the finding and identify the blocking plane.
			// Require clearance from all the remaining sides so that mere
			// contact at a corner or along an edge cannot explain a gap.
			if ( !contact && fabs( d ) <= 0.0005 ) {
				bool   flush  = true;
				double facing = 0;
				for ( int k = 0; k < 3; ++k ) {
					double offset = -plane.distance;
					for ( int axis = 0; axis < 3; ++axis )
						offset += double( triangle.points[ k ][ axis ] ) * plane.normal[ axis ];
					flush &= fabs( offset ) <= 0.0005;
					facing += normal[ k ] * plane.normal[ k ];
				}
				if ( flush && facing < 0 ) {
					contact = true;
					continue;
				}
			}
			deep &= d < -0.125;
			if ( d >= -0.0005 ) {
				inside = false;
				break;
			}
		}
		if ( inside && !contact && deep )
			return true;
		if ( inside && contact )
			opposed = true;
	}
	return false;
}

struct audit_t {
	int	   surfaces = 0, triangles = 0, excluded = 0, findings = 0, unresolved = 0;
	double missing = 0;

	bool Compare( FILE *report, const bspView_t &bsp, const mapOwnership_t &owners, const mapCoverage_t &coverage,
				  const idList<bool> &skip, const bspSettings_t &limits, uint64_t &work,
				  const idList<procNode_t> &areas, bool compiled ) {
		bspModel_t world;
		if ( !bsp.ReadModel( 0, world ) )
			return false;
		fprintf( report, "surface\tmaterial\tbrush\tside\ttriangle\tarea\tmissing\tradius\tx\ty\tz\tstatus\tpriority\tn"
						 "eighbor\tdistance\tprojected\n" );
		for ( int i = world.firstSurface; i < world.firstSurface + world.surfaceCount; ++i ) {
			bspSurface_t face;
			bspShader_t	 shader;
			if ( !bsp.ReadSurface( i, face ) || !bsp.ReadShader( face.shader, shader ) )
				return false;
			const bool brushMesh = face.type == MST_TRIANGLE_SOUP && owners.HasBrushLink( i );
			if ( ( face.type != MST_PLANAR && !brushMesh ) || !face.indexCount || skip[ i ] ||
				 ( shader.surfaceFlags & ( raven::SURF_NODRAW | raven::SURF_SKY ) ) ||
				 ( shader.contents & raven::CONTENTS_FOG ) ) {
				++excluded;
				continue;
			}
			if ( face.indexCount % 3 || strpbrk( shader.name, "\t\r\n" ) )
				return false;
			++surfaces;
			for ( int t = 0; t < face.indexCount; t += 3 ) {
				coverageTriangle_t triangle;
				triangle.material = face.shader;
				for ( int v = 0; v < 3; ++v ) {
					int			index;
					bspVertex_t vertex;
					if ( !bsp.ReadIndex( face.firstIndex + t + v, index ) || index < 0 || index >= face.vertexCount ||
						 !bsp.ReadVertex( face.firstVertex + index, vertex ) )
						return false;
					memcpy( triangle.points[ v ], vertex.xyz, sizeof( vertex.xyz ) );
				}
				++triangles;
				coverageResult_t hit;
				if ( !coverage.Measure( triangle, limits, work, hit, ( shader.contents & raven::CONTENTS_WATER ) != 0,
										&areas ) ) {
					fprintf( stderr, "Incomplete coverage at surface %d triangle %d\n", i, t / 3 );
					return false;
				}
				// Ignore rounding strips at snapped edges. Retain the area of
				// the full uncovered union for every significant triangle.
				bool opposed;
				if ( hit.missingArea < 1 || hit.radius < 0.125 || Buried( bsp, hit.point, work, triangle, opposed ) )
					continue;
				idVec3			 point = { float( hit.point[ 0 ] ), float( hit.point[ 1 ] ), float( hit.point[ 2 ] ) };
				const mapOwner_t owner = owners.Resolve( i, point, triangle );
				coverageNeighbor_t neighbor;
				if ( !coverage.Inspect( triangle, hit.point, owner.exported ? &owner.plane : nullptr,
										( shader.contents & raven::CONTENTS_WATER ) != 0, limits, work, neighbor,
										compiled ? &areas : nullptr ) )
					return false;
				if ( opposed && neighbor.distance < 0 ) {
					neighbor.kind	  = "opposing-solid";
					neighbor.distance = 0;
				}
				const char *priority = hit.radius < 1 ? "narrow" : neighbor.distance >= 0 ? "nearby" : "inspect";
				++findings;
				if ( !strcmp( owner.candidate, "uncertain" ) )
					++unresolved;
				missing += hit.missingArea;
				fprintf( report, "%d\t%s\t%d\t%d\t%d\t%.8f\t%.8f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\t%s\t%s\t%.6f\t%d\n", i,
						 shader.name, owner.brush, owner.side, t / 3, hit.sourceArea, hit.missingArea, hit.radius,
						 hit.point[ 0 ], hit.point[ 1 ], hit.point[ 2 ], owner.candidate, priority, neighbor.kind,
						 neighbor.distance, int( owner.projected ) );
			}
		}
		return work && !ferror( report );
	}
};

int Fail( const char *reason, const char *path ) {
	fprintf( stderr, "mapvalidator: %s (%s)\n", reason, path );
	return 1;
}

// Hand-built test rooms have no original BSP. Only test material presence
// there. The outer and buried sides of a closed room are intentionally absent.
int CheckMaterials( const char *map, const char *proc ) {
	idList<char> text;
	if ( !Load( map, text, 256 << 20 ) )
		return Fail( "cannot read map", map );
	procReader_t reader;
	char		*line = text.Ptr( );
	while ( line && *line ) {
		char *next = strchr( line, '\n' );
		if ( next )
			*next++ = 0;
		if ( *line == '(' ) {
			const char				*start	  = strchr( line, '"' );
			const char				*end	  = start ? strchr( start + 1, '"' ) : nullptr;
			procReader_t::material_t material = { };
			if ( !end || end - start < 2 || end - start > 512 )
				return Fail( "invalid brush material", map );
			memcpy( material.name, start + 1, end - start - 1 );
			int i = 0;
			while ( i < reader.materials.Num( ) && strcmp( reader.materials[ i ].name, material.name ) )
				++i;
			if ( i == reader.materials.Num( ) ) {
				if ( i >= 4096 )
					return Fail( "too many materials", map );
				reader.materials.Append( material );
			}
		}
		line = next;
	}
	idList<coverageTriangle_t> unused;
	if ( !reader.materials.Num( ) || !Load( proc, text, 512 << 20 ) || !reader.Read( text.Ptr( ), 0, unused ) )
		return Fail( "cannot compare materials", proc );
	int missing = 0;
	for ( int i = 0; i < reader.materials.Num( ); i++ ) {
		printf( "%s %d triangles\n", reader.materials[ i ].name, reader.materials[ i ].triangles );
		if ( !reader.materials[ i ].triangles )
			++missing;
	}
	return missing ? 1 : 0;
}

#include "MapLogic.inl"

int Validate( int argc, char **argv ) {
	if ( argc > 1 && !strcmp( argv[ 1 ], "--logic" ) ) {
		if ( argc == 10 )
			return ValidateLogic( argv );
		fprintf( stderr, "Usage: mapvalidator --logic title mapname source.bsp export.map linked.script|- programs.txt "
						 "report.tsv declarations.def\n" );
		return 2;
	}
	if ( argc == 4 && !strcmp( argv[ 1 ], "--materials" ) )
		return CheckMaterials( argv[ 2 ], argv[ 3 ] );
	const char *tree = nullptr;
	if ( argc > 2 && !strcmp( argv[ 1 ], "--tree" ) ) {
		tree = argv[ 2 ];
		argc -= 2;
		argv += 2;
	}
	if ( argc != 5 && argc != 6 ) {
		fprintf( stderr, "Usage: mapvalidator [--tree map.nodes] source.bsp export.map compiled.proc report.tsv "
						 "[surface-receipt.tsv]\n" );
		fprintf( stderr, "       mapvalidator --materials room.map room.proc\n" );
		return 2;
	}
	bspSettings_t limits;
	limits.maximumReferences = 1000000000;
	uint64_t	 work		 = limits.maximumReferences;
	idList<char> data;
	bspView_t	 bsp;
	if ( !Load( argv[ 1 ], data, 256 << 20 ) ||
		 !bsp.Open( reinterpret_cast<const unsigned char *>( data.Ptr( ) ), data.Num( ) - 1, limits ) )
		return Fail( "invalid or unreadable RBSP", argv[ 1 ] );
	idList<bool> skip;
	skip.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
	for ( int i = 0; i < skip.Num( ); ++i )
		skip[ i ] = false;
	idList<char>   text;
	mapOwnership_t owners;
	if ( !Load( argv[ 2 ], text, 256 << 20 ) || !owners.Init( bsp, text.Ptr( ), text.Num( ) - 1 ) )
		return Fail( "invalid or unreadable native map", argv[ 2 ] );
	const bool hasSun = strstr( text.Ptr( ), "\"name\" \"q3_sun_0\"\n\"parallel\" \"1\"" ) ||
						strstr( text.Ptr( ), "\"name\" \"q3_sun_0\"\r\n\"parallel\" \"1\"" );
	if ( argc == 6 && !LoadExclusions( argv[ 5 ], hasSun, bsp, skip ) )
		return Fail( "incompatible surface receipt", argv[ 5 ] );
	text.Clear( );
	procReader_t			   reader;
	idList<coverageTriangle_t> targets;
	if ( !bsp.RecordCount( LUMP_SHADERS ) || !Load( argv[ 3 ], text, 512 << 20 ) ||
		 !reader.Read( text.Ptr( ), bsp.RecordCount( LUMP_SHADERS ), targets ) )
		return Fail( "invalid PROC or no world material matches", argv[ 3 ] );
	text.Clear( );
	if ( tree && ( !Load( tree, text, 256 << 20 ) || !reader.ReadValidationTree( text.Ptr( ) ) ) )
		return Fail( "invalid or mismatched single-area tree", tree );
	text.Clear( );
	mapCoverage_t coverage;
	const bool	  compiled = reader.areas.Num( ) != 0;
	if ( !compiled && !SourceAreas( bsp, reader.areas ) )
		return Fail( "invalid BSP area tree", argv[ 1 ] );
	if ( !coverage.Build( targets, limits, work ) )
		return Fail( "cannot index PROC geometry", argv[ 3 ] );
	FILE *report = fopen( argv[ 4 ], "wbx" );
	if ( !report )
		return Fail( "report already exists or cannot be created", argv[ 4 ] );
	audit_t	   audit;
	const bool ok = audit.Compare( report, bsp, owners, coverage, skip, limits, work, reader.areas, compiled );
	if ( fclose( report ) != 0 || !ok ) {
		remove( argv[ 4 ] );
		return Fail( "audit incomplete", argv[ 4 ] );
	}
	printf( "mapvalidator surfaces=%d triangles=%d excluded=%d findings=%d unresolved=%d missing=%.6f\n",
			audit.surfaces, audit.triangles, audit.excluded, audit.findings, audit.unresolved, audit.missing );
	return 0;
}
}
}

int main( int argc, char **argv ) {
	return q3converter::Validate( argc, argv );
}
