#include "src/tools/q3converter/Q3Bsp.h"
#include "src/tools/q3converter/Q3Geometry.h"
#include "src/tools/q3converter/RavenFlags.h"

using namespace q3converter;

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "Q3BspTest: %s\n", message );
		++failures;
	}
}

static void PutInt( unsigned char *at, int value ) {
	const uint32_t bits = uint32_t( value );
	for ( int i = 0; i < 4; ++i ) {
		at[ i ] = static_cast<unsigned char>( ( bits >> ( i * 8 ) ) & 255 );
	}
}

static void PutFloat( unsigned char *at, float value ) {
	uint32_t bits;
	memcpy( &bits, &value, sizeof( bits ) );
	PutInt( at, int32_t( bits ) );
}

struct fixture_t {
	idList<unsigned char> lumps[ LUMP_COUNT ];

	unsigned char *Allocate( lumpKind_t kind, int bytes ) {
		lumps[ kind ].SetNum( bytes );
		memset( lumps[ kind ].Ptr( ), 0, bytes );
		return lumps[ kind ].Ptr( );
	}

	fixture_t( ) {
		unsigned char *p = Allocate( LUMP_SHADERS, 72 );
		memcpy( p, "textures/test/lamp", 19 );
		PutInt( p + 64, int( raven::SURF_SKY ) );
		PutInt( p + 68, int( raven::CONTENTS_SOLID ) );
		p = Allocate( LUMP_PLANES, 16 );
		PutFloat( p, 1.0f );
		p = Allocate( LUMP_NODES, 36 );
		PutInt( p + 4, -1 );
		PutInt( p + 8, -1 );
		p = Allocate( LUMP_LEAVES, 48 );
		PutInt( p + 36, 1 );
		Allocate( LUMP_LEAF_SURFACES, 4 );
		p = Allocate( LUMP_MODELS, 40 );
		PutInt( p + 28, 1 );
		p = Allocate( LUMP_VERTICES, 80 * 3 );
		for ( int i = 0; i < 3; ++i ) {
			PutFloat( p + i * 80, float( i ) );
			PutFloat( p + i * 80 + 60, 1.0f );
			PutInt( p + i * 80 + 28, 0x7fc00000 );
			p[ i * 80 + 64 ] = static_cast<unsigned char>( 17 + i );
			p[ i * 80 + 65 ] = 128;
			p[ i * 80 + 66 ] = 255;
			p[ i * 80 + 67 ] = 255;
		}
		p = Allocate( LUMP_INDICES, 12 );
		PutInt( p + 4, 1 );
		PutInt( p + 8, 2 );
		p = Allocate( LUMP_SURFACES, 148 );
		PutInt( p + 4, -1 );
		PutInt( p + 8, 1 );
		PutInt( p + 16, 3 );
		PutInt( p + 24, 3 );
		for ( int slot = 1; slot < 4; ++slot ) {
			p[ 28 + slot ] = 255;
			p[ 32 + slot ] = 255;
			PutInt( p + 36 + slot * 4, -1 );
		}
		p = Allocate( LUMP_LIGHTMAPS, 49152 );
		memset( p, 37, 49152 );
		p = Allocate( LUMP_LIGHT_GRID, 30 );
		for ( int i = 0; i < 30; ++i ) {
			p[ i ] = static_cast<unsigned char>( i + 1 );
		}
		Allocate( LUMP_LIGHT_ARRAY, 2 );
		p = Allocate( LUMP_VISIBILITY, 9 );
		PutInt( p, 1 );
		PutInt( p + 4, 1 );
		p[ 8 ] = 1;
	}

	idList<unsigned char> Build( ) const {
		int total = 152;
		for ( int i = 0; i < LUMP_COUNT; ++i ) {
			total += lumps[ i ].Num( );
		}
		idList<unsigned char> result;
		result.SetNum( total );
		memset( result.Ptr( ), 0, total );
		memcpy( result.Ptr( ), "RBSP", 4 );
		PutInt( result.Ptr( ) + 4, 1 );
		int offset = 152;
		for ( int i = 0; i < LUMP_COUNT; ++i ) {
			PutInt( result.Ptr( ) + 8 + i * 8, offset );
			PutInt( result.Ptr( ) + 12 + i * 8, lumps[ i ].Num( ) );
			if ( lumps[ i ].Num( ) != 0 ) {
				memcpy( result.Ptr( ) + offset, lumps[ i ].Ptr( ), lumps[ i ].Num( ) );
			}
			offset += lumps[ i ].Num( );
		}
		return result;
	}
};

static void ExpectError( const idList<unsigned char> &bytes, bspError_t error, const char *label,
						 const bspSettings_t &settings = bspSettings_t( ) ) {
	bspView_t view;
	Check( !view.Open( bytes.Ptr( ), bytes.Num( ), settings ), label );
	Check( view.Diagnostic( ).error == error, label );
	Check( !view.IsValid( ) && view.LumpData( LUMP_LIGHTMAPS ) == NULL && view.RecordCount( LUMP_SURFACES ) == 0,
		   "failure exposed a partial BSP" );
}

static void TestValidAndRetainedLighting( ) {
	fixture_t					fixture;
	idList<unsigned char>		bytes	 = fixture.Build( );
	const idList<unsigned char> original = bytes;
	bspView_t					view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ), "valid RBSP rejected" );
	Check( view.Diagnostic( ).treeDepth == 1, "tree depth not recorded" );
	Check( view.ClusterCount( ) == 1 && view.VisibilityRowBytes( ) == 1, "PVS identity not retained" );
	Check( view.RecordCount( LUMP_VERTICES ) == 3 && view.RecordCount( LUMP_SURFACES ) == 1,
		   "geometry record counts changed" );
	bspVertex_t	 vertex;
	bspSurface_t surface;
	Check( view.ReadVertex( 1, vertex ) && vertex.xyz[ 0 ] == 1.0f && vertex.normal[ 2 ] == 1.0f &&
			   vertex.color[ 0 ][ 0 ] == 18,
		   "vertex attributes changed" );
	Check( view.ReadSurface( 0, surface ) && surface.lightStyles[ 1 ] == 255 && surface.lightPages[ 1 ] == -1,
		   "lighting styles/pages changed" );
	Check( !view.ReadVertex( -1, vertex ) && !view.ReadVertex( 3, vertex ), "invalid vertex access accepted" );
	Check( !view.ReadSurface( 1, surface ), "invalid surface access accepted" );
	Check( view.LumpBytes( LUMP_LIGHTMAPS ) == 49152 &&
			   memcmp( view.LumpData( LUMP_LIGHTMAPS ), fixture.lumps[ LUMP_LIGHTMAPS ].Ptr( ), 49152 ) == 0,
		   "lightmap bytes changed" );
	Check( memcmp( view.LumpData( LUMP_LIGHT_GRID ), fixture.lumps[ LUMP_LIGHT_GRID ].Ptr( ), 30 ) == 0,
		   "grid bytes changed" );
	Check( memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0, "reader modified its input" );
	Check( raven::CONTENTS_PLAYERCLIP == 0x10 && raven::CONTENTS_OPAQUE == 0x8000 && raven::SURF_NODRAW == 0x200000,
		   "Raven flags reverted to Q3 numbers" );
	bytes[ 0 ] = 'I';
	Check( !view.Open( bytes.Ptr( ), bytes.Num( ) ), "reused view retained stale validity" );
	Check( view.Open( original.Ptr( ), original.Num( ) ), "failed view could not reopen valid input" );
}

static void TestMalformedDirectory( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	Check( !view.Open( bytes.Ptr( ), 151 ) && view.Diagnostic( ).error == BSP_BAD_HEADER, "truncated header accepted" );
	PutInt( bytes.Ptr( ) + 4, 2 );
	ExpectError( bytes, BSP_UNSUPPORTED_FORMAT, "unsupported version" );
	bytes = fixture.Build( );
	PutInt( bytes.Ptr( ) + 8 + LUMP_VERTICES * 8, -1 );
	ExpectError( bytes, BSP_BAD_LUMP_RANGE, "negative lump" );
	bytes = fixture.Build( );
	PutInt( bytes.Ptr( ) + 12 + LUMP_VERTICES * 8, 0x7fffffff );
	ExpectError( bytes, BSP_BAD_LUMP_RANGE, "overflowing lump" );
	bytes = fixture.Build( );
	PutInt( bytes.Ptr( ) + 12 + LUMP_VERTICES * 8, 239 );
	ExpectError( bytes, BSP_BAD_RECORD_SIZE, "partial vertex" );
	bytes = fixture.Build( );
	PutInt( bytes.Ptr( ) + 8 + LUMP_PLANES * 8, 152 );
	ExpectError( bytes, BSP_OVERLAPPING_LUMPS, "overlapping lumps" );
}

static void TestReferencesAndLighting( ) {
	fixture_t fixture;
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 24, 0x7fffffff );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "overflowing model surface range" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_INDICES ].Ptr( ), 3 );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "surface-relative index" );
	fixture								   = fixture_t( );
	fixture.lumps[ LUMP_LIGHT_ARRAY ][ 0 ] = 1;
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "grid-array index" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_VERTICES ].Ptr( ) + 20, 0x7fc00000 );
	ExpectError( fixture.Build( ), BSP_BAD_FLOAT, "active lightmap NaN" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 36, 1 );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "lightmap page index" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 8, 2 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 140, 2 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 144, 3 );
	ExpectError( fixture.Build( ), BSP_BAD_SURFACE, "even patch width" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_VISIBILITY ].Ptr( ) + 4, 0 );
	ExpectError( fixture.Build( ), BSP_BAD_VISIBILITY, "PVS stride" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ), 1 );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "PVS cluster index" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ) + 8, 1 );
	ExpectError( fixture.Build( ), BSP_BAD_BOUNDS, "reversed leaf bounds" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 8, 4 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 4, 0 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 16, 0 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 24, 0 );
	idList<unsigned char> flare = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( flare.Ptr( ), flare.Num( ) ), "unused Raven flare fog field rejected" );
	bspSurface_t surface;
	Check( view.ReadSurface( 0, surface ) && surface.fog == 0 && surface.type == 4, "unused flare field was changed" );
}

static bool Cancel( void *context ) {
	int *remaining = static_cast<int *>( context );
	--*remaining;
	return *remaining <= 0;
}

static void TestTreeAndBudgets( ) {
	fixture_t	   fixture;
	unsigned char *nodes = fixture.Allocate( LUMP_NODES, 36 * 3 );
	for ( int i = 0; i < 3; ++i ) {
		PutInt( nodes + i * 36 + 4, -1 );
		PutInt( nodes + i * 36 + 8, -1 );
	}
	PutInt( nodes + 4, 2 );
	PutInt( nodes + 2 * 36 + 4, 1 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && view.Diagnostic( ).treeDepth == 3,
		   "valid backward-numbered BSP tree rejected" );
	bspSettings_t settings;
	settings.maximumDepth = 2;
	ExpectError( bytes, BSP_DEPTH_LIMIT, "tree depth limit", settings );
	settings			 = bspSettings_t( );
	settings.memoryLimit = size_t( bytes.Num( ) ) + sizeof( bspView_t ) + 1024;
	ExpectError( bytes, BSP_MEMORY_LIMIT, "tree scratch memory", settings );
	settings.memoryLimit = 100;
	ExpectError( bytes, BSP_MEMORY_LIMIT, "input memory", settings );
	settings				   = bspSettings_t( );
	settings.maximumReferences = 1;
	ExpectError( bytes, BSP_WORK_LIMIT, "reference work limit", settings );
	settings		   = bspSettings_t( );
	int remaining	   = 3;
	settings.cancelled = Cancel;
	settings.context   = &remaining;
	ExpectError( bytes, BSP_CANCELLED, "cancellation", settings );
	PutInt( nodes + 2 * 36 + 4, 0 );
	ExpectError( fixture.Build( ), BSP_BAD_TREE, "node cycle" );
	PutInt( nodes + 2 * 36 + 4, -1 );
	ExpectError( fixture.Build( ), BSP_BAD_TREE, "disconnected node" );
	PutInt( nodes + 4, int32_t( 0x80000000u ) );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "minimum-int child" );
}

static void TestSurfaceGeometry( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ), "geometry source rejected" );
	surfaceMesh_t		 mesh;
	geometrySettings_t	 settings;
	geometryDiagnostic_t diagnostic;
	Check( DecodeSurface( view, 0, settings, mesh, diagnostic ), "triangle mesh decode failed" );
	Check( mesh.valid && mesh.vertices.Num( ) == 3 && mesh.indices.Num( ) == 3, "triangle geometry counts changed" );
	Check( mesh.indices[ 0 ] == 0 && mesh.indices[ 1 ] == 1 && mesh.indices[ 2 ] == 2,
		   "authored index winding changed" );
	Check( mesh.vertices[ 1 ].xyz[ 0 ] == 1.0f && mesh.vertices[ 1 ].color[ 0 ][ 0 ] == 18.0f / 255.0f,
		   "triangle attributes changed" );
	Check( mesh.source.lightStyles[ 1 ] == 255 && diagnostic.sanitizedUnusedLightCoordinates == 3,
		   "source style/unused coordinate handling changed" );
	Check( !DecodeSurface( view, 1, settings, mesh, diagnostic ) && !mesh.valid && mesh.vertices.Num( ) == 0,
		   "bad surface retained partial output" );
	settings.limits.memoryLimit = size_t( bytes.Num( ) );
	Check( !DecodeSurface( view, 0, settings, mesh, diagnostic ) && diagnostic.error == GEOMETRY_MEMORY_LIMIT,
		   "mesh memory budget ignored" );
	settings						  = geometrySettings_t( );
	settings.limits.maximumReferences = 1;
	Check( !DecodeSurface( view, 0, settings, mesh, diagnostic ) && diagnostic.error == GEOMETRY_WORK_LIMIT,
		   "mesh work budget ignored" );
	settings				  = geometrySettings_t( );
	int remaining			  = 1;
	settings.limits.cancelled = Cancel;
	settings.limits.context	  = &remaining;
	Check( !DecodeSurface( view, 0, settings, mesh, diagnostic ) && diagnostic.error == GEOMETRY_CANCELLED,
		   "mesh cancellation ignored" );
	fixture = fixture_t( );
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, int( raven::SURF_NODRAW ) );
	bytes = fixture.Build( );
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ), "nodraw source rejected" );
	Check( DecodeSurface( view, 0, geometrySettings_t( ), mesh, diagnostic ) && !mesh.renderable &&
			   mesh.vertices.Num( ) == 3,
		   "nodraw geometry lost its reference attributes" );
}

static void TestPatchGeometry( ) {
	fixture_t	   fixture;
	unsigned char *vertices = fixture.Allocate( LUMP_VERTICES, 9 * 80 );
	for ( int y = 0; y < 3; ++y ) {
		for ( int x = 0; x < 3; ++x ) {
			unsigned char *p = vertices + ( y * 3 + x ) * 80;
			PutFloat( p, float( x ) );
			PutFloat( p + 4, float( y ) );
			PutFloat( p + 8, x == 1 && y == 1 ? 4.0f : 0.0f );
			PutFloat( p + 12, float( x ) / 2.0f );
			PutFloat( p + 16, float( y ) / 2.0f );
			PutFloat( p + 20, float( x ) / 4.0f );
			PutFloat( p + 24, float( y ) / 4.0f );
			PutFloat( p + 60, 1.0f );
			p[ 64 ] = x == 1 && y == 1 ? 255 : 0;
			p[ 67 ] = 255;
		}
	}
	unsigned char *surface = fixture.lumps[ LUMP_SURFACES ].Ptr( );
	PutInt( surface + 8, 2 );
	PutInt( surface + 16, 9 );
	PutInt( surface + 24, 0 );
	PutInt( surface + 140, 3 );
	PutInt( surface + 144, 3 );
	idList<unsigned char>		bytes	 = fixture.Build( );
	const idList<unsigned char> original = bytes;
	bspView_t					view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ), "patch source rejected" );
	geometrySettings_t settings;
	settings.patchSubdivisions = 2;
	surfaceMesh_t		 mesh;
	geometryDiagnostic_t diagnostic;
	Check( DecodeSurface( view, 0, settings, mesh, diagnostic ), "patch decode failed" );
	Check( mesh.vertices.Num( ) == 9 && mesh.indices.Num( ) == 24, "patch tessellation counts changed" );
	Check( mesh.vertices[ 4 ].xyz[ 0 ] == 1.0f && mesh.vertices[ 4 ].xyz[ 1 ] == 1.0f &&
			   mesh.vertices[ 4 ].xyz[ 2 ] == 1.0f,
		   "Bezier center position changed" );
	Check( mesh.vertices[ 4 ].st[ 0 ] == 0.5f && mesh.vertices[ 4 ].lightSt[ 0 ][ 0 ] == 0.25f,
		   "Bezier UV interpolation changed" );
	Check( mesh.vertices[ 4 ].color[ 0 ][ 0 ] == 0.25f && mesh.vertices[ 4 ].normal[ 2 ] == 1.0f,
		   "Bezier color/normal interpolation changed" );
	Check( mesh.indices[ 0 ] == 0 && mesh.indices[ 1 ] == 3 && mesh.indices[ 2 ] == 1, "patch winding reversed" );
	Check( diagnostic.referencesProcessed == 42 && memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0,
		   "patch work identity or input preservation failed" );
	settings.patchSubdivisions = 0;
	Check( !DecodeSurface( view, 0, settings, mesh, diagnostic ) && diagnostic.error == GEOMETRY_BAD_SETTINGS,
		   "invalid tessellation accepted" );
}

static void TestCollisionGeometry( ) {
	fixture_t	   fixture;
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 6 * 16 );
	for ( int i = 0; i < 6; ++i ) {
		PutFloat( planes + i * 16 + ( i / 2 ) * 4, i & 1 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, 32.0f );
	}
	unsigned char *sides = fixture.Allocate( LUMP_BRUSH_SIDES, 7 * 12 );
	for ( int i = 0; i < 7; ++i ) {
		PutInt( sides + i * 12, i % 6 );
		PutInt( sides + i * 12 + 8, -1 );
	}
	unsigned char *shaders = fixture.Allocate( LUMP_SHADERS, 2 * 72 );
	memcpy( shaders, "textures/test/collision", sizeof( "textures/test/collision" ) );
	PutInt( shaders + 68, int32_t( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE | raven::CONTENTS_TRANSLUCENT |
								   raven::CONTENTS_DETAIL ) );
	memcpy( shaders + 72, "noshader", sizeof( "noshader" ) );
	PutInt( sides + 5 * 12 + 4, 1 );
	unsigned char *brush = fixture.Allocate( LUMP_BRUSHES, 12 );
	PutInt( brush + 4, 7 );
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 36, 1 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ), "collision source rejected" );
	collisionHull_t		 hull;
	geometryDiagnostic_t diagnostic;
	Check( DecodeBrush( view, 0, geometrySettings_t( ), hull, diagnostic ), "collision decode failed" );
	Check( hull.valid && hull.sides.Num( ) == 7 && hull.sides[ 6 ].sourceSide == 6,
		   "collision duplicate/side identity lost" );
	Check( hull.sides[ 1 ].plane.normal[ 0 ] == -1.0f && hull.sides[ 1 ].plane.distance == 32.0f,
		   "collision plane convention changed" );
	Check( hull.sides[ 5 ].compilerBevel && diagnostic.compilerBevelSides == 1, "compiler bevel not distinguished" );
	Check( hull.policy.blocksPlayers && hull.policy.blocksActors && hull.policy.blocksShots && !hull.policy.occludes &&
			   hull.policy.sourceDetail,
		   "transparent solid promoted to opaque or lost collision" );
	const collisionPolicy_t opaque = CollisionPolicy( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE );
	const collisionPolicy_t player = CollisionPolicy( raven::CONTENTS_PLAYERCLIP );
	const collisionPolicy_t shot   = CollisionPolicy( raven::CONTENTS_SHOTCLIP );
	Check( opaque.occludes && player.blocksPlayers && !player.blocksActors && !player.occludes,
		   "opaque/player-clip policy changed" );
	Check( shot.blocksShots && !shot.blocksPlayers && !shot.occludes, "shot clip promoted to solid" );
	geometrySettings_t settings;
	settings.limits.memoryLimit = size_t( bytes.Num( ) );
	Check( !DecodeBrush( view, 0, settings, hull, diagnostic ) && diagnostic.error == GEOMETRY_MEMORY_LIMIT &&
			   hull.sides.Num( ) == 0,
		   "collision memory failure left partial data" );
}

static int InspectFile( const char *name, bool geometry ) {
	FILE *file = fopen( name, "rb" );
	if ( file == NULL ) {
		return 2;
	}
	if ( fseek( file, 0, SEEK_END ) != 0 ) {
		fclose( file );
		return 2;
	}
	const long length = ftell( file );
	if ( length < 0 || length > 512 * 1024 * 1024 || fseek( file, 0, SEEK_SET ) != 0 ) {
		fclose( file );
		return 2;
	}
	idList<unsigned char> bytes;
	bytes.SetNum( int( length ) );
	const bool read = fread( bytes.Ptr( ), 1, size_t( length ), file ) == size_t( length );
	fclose( file );
	if ( !read ) {
		return 2;
	}
	bspView_t  view;
	const bool ok = view.Open( bytes.Ptr( ), bytes.Num( ) );
	uint64_t   triangles		  = 0;
	uint64_t   peakBytes		  = view.Diagnostic( ).workingBytes + uint64_t( bytes.Num( ) );
	uint64_t   references		  = 0;
	int		   hullCount		  = 0;
	int		   flareCount		  = 0;
	int		   nonDrawingSurfaces = 0;
	int		   portalBrushes	  = 0;
	if ( ok && geometry ) {
		geometrySettings_t	 settings;
		surfaceMesh_t		 mesh;
		geometryDiagnostic_t diagnostic;
		for ( int i = 0; i < view.RecordCount( LUMP_SURFACES ); ++i ) {
			settings.limits.maximumReferences = 64u * 1024u * 1024u - references;
			if ( !DecodeSurface( view, i, settings, mesh, diagnostic ) ) {
				printf( "{\"ok\":false,\"geometryError\":%d,\"surface\":%d}\n", int( diagnostic.error ), i );
				return 1;
			}
			references += diagnostic.referencesProcessed;
			triangles += uint64_t( mesh.indices.Num( ) / 3 );
			if ( mesh.source.type == 4 ) {
				++flareCount;
			} else if ( !mesh.renderable ) {
				++nonDrawingSurfaces;
			}
			if ( diagnostic.requiredBytes > peakBytes ) {
				peakBytes = diagnostic.requiredBytes;
			}
		}
		mesh.Clear( );
		collisionHull_t hull;
		for ( int i = 0; i < view.RecordCount( LUMP_BRUSHES ); ++i ) {
			settings.limits.maximumReferences = 64u * 1024u * 1024u - references;
			if ( !DecodeBrush( view, i, settings, hull, diagnostic ) ) {
				printf( "{\"ok\":false,\"geometryError\":%d,\"brush\":%d}\n", int( diagnostic.error ), i );
				return 1;
			}
			references += diagnostic.referencesProcessed;
			++hullCount;
			if ( hull.areaPortal ) {
				++portalBrushes;
			}
			if ( diagnostic.requiredBytes > peakBytes ) {
				peakBytes = diagnostic.requiredBytes;
			}
		}
	}
	printf( "{\"ok\":%s,\"error\":%d,\"lump\":%d,\"record\":%d,\"nodes\":%d,\"surfaces\":%d,\"vertices\":%d,"
			"\"lightmapPages\":%d,\"gridRecords\":%d,\"clusters\":%d,\"depth\":%d,\"scratchBytes\":%zu,"
			"\"geometry\":%s,\"triangles\":%llu,\"hulls\":%d,\"flares\":%d,\"nonDrawingSurfaces\":%d,\"portalBrushes\":"
			"%d,\"geometryPeakBytes\":%llu,\"geometryReferences\":%llu}\n",
			ok ? "true" : "false", int( view.Diagnostic( ).error ), view.Diagnostic( ).lump, view.Diagnostic( ).record,
			view.RecordCount( LUMP_NODES ), view.RecordCount( LUMP_SURFACES ), view.RecordCount( LUMP_VERTICES ),
			view.RecordCount( LUMP_LIGHTMAPS ), view.RecordCount( LUMP_LIGHT_GRID ), view.ClusterCount( ),
			view.Diagnostic( ).treeDepth, view.Diagnostic( ).workingBytes, geometry ? "true" : "false",
			static_cast<unsigned long long>( triangles ), hullCount, flareCount, nonDrawingSurfaces, portalBrushes,
			static_cast<unsigned long long>( peakBytes ), static_cast<unsigned long long>( references ) );
	return ok ? 0 : 1;
}

int main( int argc, char **argv ) {
	if ( argc == 2 ) {
		return InspectFile( argv[ 1 ], false );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--geometry" ) == 0 ) {
		return InspectFile( argv[ 2 ], true );
	}
	TestValidAndRetainedLighting( );
	TestMalformedDirectory( );
	TestReferencesAndLighting( );
	TestTreeAndBudgets( );
	TestSurfaceGeometry( );
	TestPatchGeometry( );
	TestCollisionGeometry( );
	if ( failures == 0 ) {
		printf( "Native RBSP fixtures passed\n" );
	}
	return failures == 0 ? 0 : 1;
}
