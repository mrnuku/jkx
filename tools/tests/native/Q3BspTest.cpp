#include "src/tools/q3converter/Q3Bsp.h"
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

static int InspectFile( const char *name ) {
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
	printf( "{\"ok\":%s,\"error\":%d,\"lump\":%d,\"record\":%d,\"nodes\":%d,\"surfaces\":%d,\"vertices\":%d,"
			"\"lightmapPages\":%d,\"gridRecords\":%d,\"clusters\":%d,\"depth\":%d,\"scratchBytes\":%zu}\n",
			ok ? "true" : "false", int( view.Diagnostic( ).error ), view.Diagnostic( ).lump, view.Diagnostic( ).record,
			view.RecordCount( LUMP_NODES ), view.RecordCount( LUMP_SURFACES ), view.RecordCount( LUMP_VERTICES ),
			view.RecordCount( LUMP_LIGHTMAPS ), view.RecordCount( LUMP_LIGHT_GRID ), view.ClusterCount( ),
			view.Diagnostic( ).treeDepth, view.Diagnostic( ).workingBytes );
	return ok ? 0 : 1;
}

int main( int argc, char **argv ) {
	if ( argc == 2 ) {
		return InspectFile( argv[ 1 ] );
	}
	TestValidAndRetainedLighting( );
	TestMalformedDirectory( );
	TestReferencesAndLighting( );
	TestTreeAndBudgets( );
	if ( failures == 0 ) {
		printf( "Native RBSP fixtures passed\n" );
	}
	return failures == 0 ? 0 : 1;
}
