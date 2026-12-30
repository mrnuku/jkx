// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3Bsp.h"
#include "src/tools/q3converter/Q3Wave.h"
#include "src/tools/q3converter/Q3TargetPrint.h"
#include "src/tools/q3converter/Q3SourceGrid.h"
#include "src/tools/q3converter/Q3Proc.h"
#include "src/tools/q3converter/Q3Geometry.h"
#include "src/tools/q3converter/Q3BespinReceivers.h"
#include "src/tools/q3converter/Q3BespinGroups.h"
#include "src/tools/q3converter/Q3BespinRanking.h"
#include "src/tools/q3converter/Q3BespinShaping.h"
#include "src/tools/q3converter/Q3TriangleTrace.h"
#include "src/tools/q3converter/Q3Lwo.h"
#include "src/tools/q3converter/Q3Md3.h"
#include "src/tools/q3converter/Q3Map.h"
#include "src/tools/q3converter/Q3Encounter.h"
#include "src/tools/q3converter/Q3ArenaNPC.h"
#include "src/tools/q3converter/Q3OutcastHumanoids.h"
#include "src/tools/q3converter/Q3GestureSound.h"
#include "src/tools/q3converter/Q3AnimationFire.h"
#include "src/game/jkx/jk3sp/ai/StudentColor.h"
#include "N18DroidTest.inl"

static_assert( jkx::CultistFlags( 2, 1 ) == 12 );
static_assert( jkx::CultistSaberProfile( 4, false )[ 13 ] == 0 );
static_assert( jkx::CultistSaberProfile( 8, true )[ 19 ] == 0 );
static_assert( jkx::CultistSaberProfile( 3, true )[ 14 ] == 'm' );
static_assert( q3converter::RebornProfile( 13, false )[ 6 ] == 'm' );
static_assert( q3converter::RebornProfile( 13, true )[ 7 ] == 'd' );
#include "src/tools/q3converter/Q3WaypointPolicy.h"
#include "TargetMusicTest.inl"
#include "Q3RackTest.inl"
#include "src/tools/q3converter/Q3ArsenalPickups.h"
#include "src/tools/q3converter/Q3Entities.h"
#include "src/tools/q3converter/Q3Lights.h"
#include "src/tools/q3converter/Q3Icarus.h"
#include "src/tools/q3converter/Q3ScriptRegistry.h"
#include "src/tools/q3converter/Q3Skeletal.h"
#include "src/tools/q3converter/Q3Shader.h"
#include "src/tools/q3converter/Q3RunnerShader.h"
#include "src/tools/q3converter/Q3Surface.h"
#include "src/tools/q3converter/RavenFlags.h"
#include "../../../src/game/jkx/sp/weapon/ArsenalPickup.h"
static_assert( jkx::AmmoParameterSP( 0, 5 ) == 0 );
static_assert( jkx::AmmoParameterSP( 1000, 5 ) == 1000 );
static_assert( jkx::AmmoParameterSP( 1001, 0 ) == 0 );
static_assert( jkx::AmmoParameterSP( -1, 10 ) == 10 );
#include "../../../src/game/jkx/sp/script/LocationPolicy.h"
#include <math.h>

using namespace q3converter;

// Include the odd-length Outcast flyby cue and a file with metadata after data.
static_assert( Pcm8Extent( 11950, 11941, 11905, 0 ) );
static_assert( Pcm8Extent( 28472, 28464, 28354, 0 ) );
static_assert( !Pcm8Extent( 11950, 11941, 11905, 1 ) );
static_assert( !Pcm8Extent( 11950, 11941, 11904, 0 ) );
static_assert( !Pcm8Extent( 11950, 11940, 11905, 0 ) );
static_assert( !Pcm8Extent( 11948, 11940, 11905, 0 ) );

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "Q3BspTest: %s\n", message );
		++failures;
	}
}

#include "MissileTrailTest.inl"
#include "SaberWristTest.inl"

static void TestCinematicFire( ) {
	// _humanoid_t1_sour/animation.cfg, BOTH_CIN_13, 387 frames at 20 fps.
	Check( AnimationCueFrame( 387, 189 ) == 190 && AnimationCueFrame( 387, 220 ) == 221 &&
			   AnimationCueFrame( 387, 240 ) == 241 &&
			   !idStr::Icmp( AnimationFireEvent( false, 0, 0 ), "jkxAnimFirePrimary" ),
		   "Cinematic fire preserves each guaranteed lower primary cue on its own frame" );
	Check( AnimationCueFrame( -387, 189 ) == 198 && AnimationCueFrame( -387, 386 ) == 1 &&
			   !AnimationCueFrame( -387, 387 ) && !AnimationCueFrame( 387, 387 ) && !AnimationCueFrame( 387, -1 ) &&
			   !AnimationCueFrame( 0, 0 ),
		   "Cinematic fire rejects out-of-range offsets and reverses the source clip" );
	Check( !idStr::Icmp( AnimationFireEvent( false, 1, 100 ), "jkxAnimFireAlternate" ) &&
			   !AnimationFireEvent( true, 0, 0 ) && !AnimationFireEvent( false, 1, 50 ) &&
			   !AnimationFireEvent( false, 2, 0 ),
		   "Unconditional lower cues cannot silently replace probabilistic or upper events" );
}

static void TestMissingGestureBanks( ) {
	const char *hand	  = "BOTH_RIGHTHANDCHOPPEDOFF";
	const char *fall	  = "chars/stormtrooper/bodyfall";
	const char *death	  = "chars/shadowtrooper/misc/death";
	const int	offsets[] = { 25, 64, 88, 100 };
	for ( int offset : offsets ) {
		Check( MissingGestureBank( true, "shadowtrooper", hand, offset, death, 1, 3 ) &&
				   !MissingGestureBank( false, "shadowtrooper", hand, offset, death, 1, 3 ),
			   "Shadowtrooper hand-loss exception escaped Outcast" );
	}
	for ( int outcast = 0; outcast <= 1; ++outcast ) {
		Check( MissingGestureBank( outcast != 0, "stormtrooper", hand, 110, fall, 1, 2 ) &&
				   !MissingGestureBank( outcast != 0, "stormtrooper", hand, 110, "chars/stormtrooper/bodyfall_trooper",
										1, 4 ) &&
				   !MissingGestureBank( outcast != 0, "stormtrooper", "BOTH_DEATH1", 110, fall, 1, 2 ),
			   "Missing hand-loss samples must not suppress distinct death sounds" );
	}
	Check( MissingGestureBank( true, "stormpilot", hand, 110, fall, 1, 2 ) &&
			   MissingGestureBank( true, "swamptrooper", hand, 110, fall, 1, 2 ) &&
			   !MissingGestureBank( true, "shadowtrooper", hand, 110, death, 1, 3 ),
		   "Wrong Outcast hand-loss actor or frame" );
}

static void PutInt( unsigned char *at, int value ) {
	const uint32_t bits = uint32_t( value );
	for ( int i = 0; i < 4; ++i ) {
		at[ i ] = static_cast<unsigned char>( ( bits >> ( i * 8 ) ) & 255 );
	}
}

static constexpr bool ArenaWaypointHeaderFixture( ) {
	constexpr unsigned checksum		= 0xfe1234abu;
	unsigned char	   graph[ 524 ] = { '5', 'V', 'N', 'J', 0xab, 0x34, 0x12, 0xfe };
	if ( !q3converter::UseArenaWaypoints( graph, sizeof( graph ), checksum ) ||
		 q3converter::UseArenaWaypoints( graph, sizeof( graph ), 0xab3412feu ) ||
		 !q3converter::UseArenaWaypoints( graph, 8, checksum ) ||
		 q3converter::UseArenaWaypoints( graph, 7, checksum ) ||
		 q3converter::UseArenaWaypoints( nullptr, sizeof( graph ), checksum ) ) {
		return false;
	}
	for ( int i = 0; i < 8; ++i ) {
		graph[ i ] ^= 1;
		if ( q3converter::UseArenaWaypoints( graph, sizeof( graph ), checksum ) ) {
			return false;
		}
		graph[ i ] ^= 1;
	}
	return true;
}

static_assert( ArenaWaypointHeaderFixture( ) );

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
	PutFloat( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 92, 1124 );
	PutFloat( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 100, 957 );
	PutFloat( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 136, -1 );
	idList<unsigned char> flare = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( flare.Ptr( ), flare.Num( ) ), "unused Raven flare fog field rejected" );
	bspSurface_t surface;
	Check( view.ReadSurface( 0, surface ) && surface.fog == 0 && surface.type == 4, "unused flare field was changed" );
	float origin[ 3 ];
	Check( view.ReadFlareOrigin( 0, origin ) && origin[ 0 ] == 1124 && origin[ 2 ] == 954 &&
			   !view.ReadFlareOrigin( -1, origin ),
		   "flare billboard must sit three units along its authored normal" );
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

static void TestBespinReceivers( ) {
	fixture_t fixture;
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, 0 );
	unsigned char *vertices = fixture.lumps[ LUMP_VERTICES ].Ptr( );
	PutFloat( vertices + 160, 0 );
	PutFloat( vertices + 164, 1 );
	for ( int i = 0; i < 3; ++i ) {
		PutFloat( vertices + i * 80 + 60, -1.0f );
	}
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "receiver fixture BSP was rejected" );
	geometrySettings_t		 settings;
	geometryDiagnostic_t	 diagnostic;
	idList<bespinReceiver_t> first;
	idList<bespinReceiver_t> second;
	uint64_t				 work = settings.limits.maximumReferences;
	Check( SampleBespinReceivers( bsp, NULL, 0, 64, settings, work, first, diagnostic ) &&
			   SampleBespinReceivers( bsp, NULL, 0, 64, settings, work, second, diagnostic ) && first.Num( ) == 64 &&
			   second.Num( ) == 64 && diagnostic.referencesProcessed > 64,
		   "deterministic receiver fixture failed to sample its only triangle" );
	for ( int i = 0; i < first.Num( ) && i < second.Num( ); ++i ) {
		const bespinReceiver_t &a = first[ i ];
		const bespinReceiver_t &b = second[ i ];
		Check( a.sourceSurface == 0 && a.normal[ 2 ] == -1 && a.position[ 2 ] == 0 && a.position[ 0 ] >= 0 &&
				   a.position[ 1 ] >= 0 && a.position[ 0 ] + a.position[ 1 ] <= 1 &&
				   memcmp( a.position, b.position, sizeof( a.position ) ) == 0 &&
				   memcmp( a.normal, b.normal, sizeof( a.normal ) ) == 0,
			   "receiver sample changed placement, source or authored normal" );
	}
	const bool omit[] = { false };
	Check( !SampleBespinReceivers( bsp, omit, 1, 64, settings, work, first, diagnostic ) && first.Num( ) == 0,
		   "receiver filter included an ineligible triangle" );
	Check( !SampleBespinReceivers( bsp, omit, 0, 64, settings, work, first, diagnostic ) &&
			   diagnostic.error == GEOMETRY_BAD_SETTINGS,
		   "receiver sampler accepted a mismatched eligibility table" );
	work = 1;
	Check( !SampleBespinReceivers( bsp, NULL, 0, 64, settings, work, first, diagnostic ) &&
			   diagnostic.error == GEOMETRY_WORK_LIMIT,
		   "receiver sampler exceeded the shared work budget" );
	settings.limits.memoryLimit = bytes.Num( );
	Check( !SampleBespinReceivers( bsp, NULL, 0, 64, settings, work, first, diagnostic ) &&
			   diagnostic.error == GEOMETRY_MEMORY_LIMIT,
		   "receiver sampler exceeded the shared memory budget" );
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

static void TestFogVolume( ) {
	fixture_t	   fixture;
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 6 * 16 );
	unsigned char *sides  = fixture.Allocate( LUMP_BRUSH_SIDES, 6 * 12 );
	for ( int i = 0; i < 6; ++i ) {
		PutFloat( planes + i * 16 + ( i / 2 ) * 4, i % 2 == 0 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, float( i + 8 ) );
		PutInt( sides + i * 12, i );
		PutInt( sides + i * 12 + 8, -1 );
	}
	unsigned char *brush = fixture.Allocate( LUMP_BRUSHES, 12 );
	PutInt( brush + 4, 6 );
	unsigned char *fog = fixture.Allocate( LUMP_FOGS, 2 * 72 );
	memcpy( fog, "textures/fog/local", sizeof( "textures/fog/local" ) );
	PutInt( fog + 68, 5 );
	memcpy( fog + 72, "textures/fog/global", sizeof( "textures/fog/global" ) );
	PutInt( fog + 72 + 64, -1 );
	PutInt( fog + 72 + 68, -1 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	fogVolume_t			  volume;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && DecodeFogVolume( view, 0, volume ) && !volume.global &&
			   volume.hasEntryPlane && volume.bounds[ 0 ][ 0 ] == -8 && volume.bounds[ 1 ][ 2 ] == 13 &&
			   volume.entryPlane.normal[ 2 ] == 1 && volume.entryPlane.distance == 13,
		   "local fog bounds or entry plane lost" );
	Check( DecodeFogVolume( view, 1, volume ) && volume.global && !volume.hasEntryPlane,
		   "global fog was treated as a brush" );
	PutInt( fog + 68, -1 );
	bytes = fixture.Build( );
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && DecodeFogVolume( view, 0, volume ) && !volume.global &&
			   !volume.hasEntryPlane && volume.bounds[ 0 ][ 0 ] == -8 && volume.bounds[ 1 ][ 2 ] == 13,
		   "local fog without an entry plane lost its bounds" );
	PutInt( fog + 68, 6 );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "out-of-range fog entry side" );
	PutInt( fog + 68, 5 );
	PutInt( fog + 64, 1 );
	ExpectError( fixture.Build( ), BSP_BAD_REFERENCE, "out-of-range fog brush" );
}

static void TestRunnerSmokeShader( ) {
	const char source[] =
		"gfx/misc/steam\n{\ncull disable\n{\nmap gfx/misc/steam\nblendFunc GL_ONE GL_ONE\nrgbGen vertex\n}\n}\n"
		"gfx/misc/black_smoke\n{\ncull twosided\n{\nmap gfx/effects/black_smoke\n"
		"blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\nrgbGen vertex\n}\n}\n"
		"gfx/scroll\n{\ncull disable\n{\nmap gfx/misc/steam\nblendFunc GL_ONE GL_ONE\n"
		"rgbGen vertex\ntcMod scroll 1 1\n}\n}\n";
	shaderView_t shaders;
	char		 image[ 512 ];
	if ( !shaders.Open( reinterpret_cast<const unsigned char *>( source ), sizeof( source ) - 1 ) ) {
		Check( false, "runner smoke shader fixture did not parse" );
		return;
	}
	Check( SimpleRunnerShader( shaders, "gfx/misc/steam", false, image, sizeof( image ) ) &&
			   !strcmp( image, "gfx/misc/steam" ),
		   "Outcast smoke lost additive steam" );
	Check( SimpleRunnerShader( shaders, "gfx/misc/black_smoke", true, image, sizeof( image ) ) &&
			   !strcmp( image, "gfx/effects/black_smoke" ),
		   "Academy droid smoke lost alpha image alias" );
	Check( !SimpleRunnerShader( shaders, "gfx/misc/black_smoke", false, image, sizeof( image ) ) &&
			   !SimpleRunnerShader( shaders, "gfx/misc/steam", true, image, sizeof( image ) ) &&
			   !SimpleRunnerShader( shaders, "gfx/scroll", false, image, sizeof( image ) ) &&
			   !SimpleRunnerShader( shaders, "gfx/missing", false, image, sizeof( image ) ),
		   "runner sprite silently changed a blend or texture stage" );
}

static void TestShaderFogParameters( ) {
	const char	 source[] = "textures/test/water\n{\n"
							"fogparms ( 0.25 0.5 0.75 ) 128\n"
							"{\nmap textures/test/ripple\nsurfaceSprites effect 1 1 1 1\n}\n}\n"
							"textures/test/invalid\n{\nfogparms ( 0.25 1.5 0.75 ) 128\n}\n";
	shaderView_t shaders;
	if ( !shaders.Open( reinterpret_cast<const unsigned char *>( source ), sizeof( source ) - 1 ) ) {
		Check( false, "fog metadata shader fixture did not parse" );
		return;
	}
	float	  color[ 3 ];
	float	  depth	  = 0;
	const int water	  = shaders.FindDirective( 0, -1, "fogparms" );
	const int invalid = shaders.FindDirective( 1, -1, "fogparms" );
	Check( DecodeShaderFogParameters( shaders, water, color, depth ) && color[ 0 ] == 0.25f && color[ 1 ] == 0.5f &&
			   color[ 2 ] == 0.75f && depth == 128.0f,
		   "fog metadata depends on the water draw stages" );
	Check( !DecodeShaderFogParameters( shaders, invalid, color, depth ) &&
			   !DecodeShaderFogParameters( shaders, -1, color, depth ),
		   "missing or invalid fog metadata accepted" );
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
	const collisionPolicy_t bot		= CollisionPolicy( raven::CONTENTS_BOTCLIP );
	const collisionPolicy_t monster = CollisionPolicy( raven::CONTENTS_MONSTERCLIP );
	Check( bot.restrictsBots && !bot.blocksPlayers && !bot.blocksActors && !bot.blocksShots && monster.blocksActors &&
			   !monster.blocksPlayers && !monster.restrictsBots && !monster.blocksShots,
		   "BOTCLIP and MONSTERCLIP must survive as distinct movement filters" );
	Check( opaque.occludes && player.blocksPlayers && !player.blocksActors && !player.occludes,
		   "opaque/player-clip policy changed" );
	Check( shot.blocksShots && !shot.blocksPlayers && !shot.occludes, "shot clip promoted to solid" );
	geometrySettings_t settings;
	settings.limits.memoryLimit = size_t( bytes.Num( ) );
	Check( !DecodeBrush( view, 0, settings, hull, diagnostic ) && diagnostic.error == GEOMETRY_MEMORY_LIMIT &&
			   hull.sides.Num( ) == 0,
		   "collision memory failure left partial data" );
}

class testFile_t : public idFile {
public:
	idList<unsigned char> bytes;
	int					  quota = 16 * 1024 * 1024;

	int Write( const void *buffer, int length ) override {
		const int remaining = quota - bytes.Num( );
		const int copied	= length < remaining ? length : remaining;
		if ( copied <= 0 ) {
			return 0;
		}
		const int old = bytes.Num( );
		if ( old + copied > bytes.NumAllocated( ) ) {
			int reserved = bytes.NumAllocated( ) * 2 + 16384;
			if ( reserved < old + copied ) {
				reserved = old + copied;
			}
			bytes.Resize( reserved );
		}
		bytes.SetNum( old + copied, false );
		memcpy( bytes.Ptr( ) + old, buffer, copied );
		return copied;
	}
};

static void TestSpriteExport( ) {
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
	const char	 *materials[ 1 ] = { "textures/fixture/sprite" };
	const bool	  sprites[ 1 ]	 = { true };
	lwoSettings_t settings;
	settings.materialNames	   = materials;
	settings.materialNameCount = 1;
	settings.spriteMaterials   = sprites;
	lwoReport_t			  report;
	testFile_t			  curved;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  view;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && !WriteLwoModel( view, 0, curved, settings, report ) &&
			   report.error == LWO_BAD_SPRITE && curved.bytes.Num( ) == 0,
		   "curved sprite patch was flattened" );
	PutFloat( vertices + 4 * 80 + 8, 0 );
	bytes = fixture.Build( );
	testFile_t flat;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && WriteLwoModel( view, 0, flat, settings, report ) &&
			   report.vertices == 4 && report.triangles == 2,
		   "flat sprite patch did not export one native quad" );
	for ( int i = 0; i < 9; ++i ) {
		PutFloat( vertices + i * 80 + 16, 1.0f - float( i / 3 ) * 0.5f );
	}
	bytes = fixture.Build( );
	testFile_t reflectedUv;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && WriteLwoModel( view, 0, reflectedUv, settings, report ) &&
			   report.vertices == 4 && report.triangles == 2,
		   "affine flipped UVs blocked native sprite quad export" );
	PutFloat( vertices + 4 * 80 + 16, 0.25f );
	bytes = fixture.Build( );
	testFile_t warpedUv;
	Check( view.Open( bytes.Ptr( ), bytes.Num( ) ) && !WriteLwoModel( view, 0, warpedUv, settings, report ) &&
			   report.error == LWO_BAD_SPRITE && warpedUv.bytes.Num( ) == 0,
		   "non-affine sprite UVs were flattened" );
}


static uint32_t Big32( const unsigned char *p ) {
	return ( uint32_t( p[ 0 ] ) << 24 ) | ( uint32_t( p[ 1 ] ) << 16 ) | ( uint32_t( p[ 2 ] ) << 8 ) | p[ 3 ];
}

static float BigFloat( const unsigned char *p ) {
	const uint32_t bits = Big32( p );
	float		   result;
	memcpy( &result, &bits, 4 );
	return result;
}

static const unsigned char *Chunk( const testFile_t &file, const char *id, int ordinal = 0 ) {
	int offset = 12;
	while ( offset + 8 <= file.bytes.Num( ) ) {
		const uint32_t length = Big32( file.bytes.Ptr( ) + offset + 4 );
		if ( length > uint32_t( file.bytes.Num( ) - offset - 8 ) ) {
			return NULL;
		}
		if ( memcmp( file.bytes.Ptr( ) + offset, id, 4 ) == 0 && ordinal-- == 0 ) {
			return file.bytes.Ptr( ) + offset + 8;
		}
		offset += 8 + int( length ) + int( length & 1 );
	}
	return NULL;
}

static bool CancelAfterWrite( void *context ) {
	return static_cast<testFile_t *>( context )->bytes.Num( ) != 0;
}

static idList<unsigned char> EntityFixture( const char *text, int length ) {
	fixture_t	   fixture;
	unsigned char *entities = fixture.Allocate( LUMP_ENTITIES, length );
	memcpy( entities, text, length );
	return fixture.Build( );
}

static void TestDuelistSpawners( ) {
	{
		static const char	  text[] = R"map({ classname worldspawn }
{ classname NPC_Rodian spawnflags 17 }
{ classname NPC_Rodian spawnflags 1 NPC_type GranBoxer }
{ classname NPC_Gran spawnflags 3 }
{ classname NPC_Gran spawnflags 16 }
{ classname NPC_Weequay }
{ classname NPC_Prisoner }
{ classname NPC_Trandoshan }
{ classname NPC_spawner NPC_type Weequay4 }
{ classname NPC_spawner NPC_type unknown }
{ classname NPC_Weequay NPC_type unavailable }
{ classname NPC_ImpWorker }
{ classname NPC_Rebel }
{ classname NPC_BespinCop }
{ classname NPC_Tie_Pilot NPC_type Gran }
{ classname NPC_Ugnaught }
{ classname NPC_Imperial spawnflags 2 }
{ classname NPC_Imperial spawnflags 3 }
{ classname NPC_ImpWorker NPC_type ImpWorker3 }
)map";
		idList<unsigned char> bytes	 = EntityFixture( text, sizeof( text ) );
		bspView_t			  bsp;
		entityView_t		  entities;
		const char			 *expected[] = { NULL,
											 "rodian2",
											 "granboxer",
											 "granshooter",
											 "gran_pair",
											 "weequay_group",
											 "prisoner_pair",
											 "trandoshan",
											 "weequay4",
											 NULL,
											 NULL,
											 "impworker_group",
											 "rebel_pair",
											 "bespincop_pair",
											 "stormpilot",
											 "ugnaught_pair",
											 "impcommander",
											 "impofficer",
											 "impworker3" };
		Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) &&
				   entities.Count( ) == int( sizeof( expected ) / sizeof( expected[ 0 ] ) ),
			   "Outcast humanoid BSP fixture" );
		for ( int i = 1; i < entities.Count( ); ++i ) {
			bool		unsupported;
			const char *role = OutcastHumanoidSpawner( entities, i, *entities.Find( i, "classname" ), unsupported );
			Check( unsupported == ( i == 10 ) && ( expected[ i ] ? role && !strcmp( role, expected[ i ] ) : !role ),
				   "Outcast named and generic humanoid selection" );
		}
	}

	const struct studentFixture_t {
		const char *family;
		int			count;
		int			first;
		int			last;
	} palettes[] = { { "JEDI_HF", 8, 0xa53015, 0xd8a0ff },	{ "jedi_hm", 8, 0xfcf3b4, 0x8a0000 },
					 { "jedi_kdm", 9, 0x5578ff, 0xa7caff }, { "jedi_rm", 9, 0x7f99ff, 0x8a8800 },
					 { "jedi_tf", 6, 0xffeb64, 0xffffff },	{ "jedi_zf", 8, 0xcc1315, 0x259bb5 } };

	for ( const studentFixture_t &expected : palettes ) {
		const jkx::studentPalette_t *palette = jkx::StudentPaletteJK3SP( expected.family );
		Check( palette && palette->count == expected.count, "student palette draw range" );
		const jkx::studentColor_t &first = palette->colors[ 0 ];
		const jkx::studentColor_t &last	 = palette->colors[ expected.count - 1 ];
		Check( ( first.r << 16 | first.g << 8 | first.b ) == expected.first &&
				   ( last.r << 16 | last.g << 8 | last.b ) == expected.last,
			   "student palette endpoints" );
	}
	Check( !jkx::StudentPaletteJK3SP( "jedi_hf1" ) && !jkx::StudentPaletteJK3SP( "" ),
		   "student palette requires a customRGBA family, not the NPC type" );
	const char			  text[] = R"map(
{ classname worldspawn }
{ classname NPC_Reborn spawnflags 15 }
{ classname NPC_Reborn spawnflags 8 NPC_type RebornFencer }
{ classname NPC_ShadowTrooper }
{ classname NPC_Jedi }
{ classname NPC_Jedi spawnflags 3 }
{ classname NPC_Jedi spawnflags 7 }
{ classname NPC_Tavion_New spawnflags 3 }
{ classname NPC_Kyle spawnflags 1 }
{ classname NPC_Luke NPC_type Desann }
{ classname NPC_spawner NPC_type rebornacrobat }
{ classname NPC_Reborn NPC_type unsupported }
{ classname NPC_Alora spawnflags 1 }
{ classname NPC_Cultist_Destroyer NPC_type reborn }
{ classname NPC_Tavion_New spawnflags 2 NPC_type tavion_scepter }
{ classname NPC_Tavion_New spawnflags 1 }
{ classname NPC_Tavion_New NPC_type tavion_sith_sword }
{ classname NPC_spawner NPC_type Tavion_Scepter }
{ classname NPC_Jedi spawnflags 4 NPC_type tavion_scepter }
{ classname NPC_Kothos NPC_type VKothos }
{ classname NPC_Kothos spawnflags 1 NPC_type DKothos }
{ classname NPC_Rosh_Penin spawnflags 3 }
{ classname NPC_spawner NPC_type VKothos }
{ classname NPC_spawner NPC_type DKothos }
{ classname NPC_spawner NPC_type Rosh_Dark }
{ classname NPC_Jedi spawnflags 7 NPC_type Jedi_TF2 }
)map";
	idList<unsigned char> bytes	 = EntityFixture( text, sizeof( text ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "Jedi spawner fixture" );
	const char *outcast[]  = { NULL,
							   "rebornforceuser",
							   "rebornfencer",
							   "shadow_pair",
							   "jedi_pair",
							   "jeditrainer",
							   "jeditrainer",
							   NULL,
							   NULL,
							   "luke",
							   "rebornacrobat",
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL };
	const char *campaign[] = { NULL,
							   "rebornforceuser",
							   "rebornfencer",
							   "shadow_pair",
							   "jedi_pair",
							   "jedimaster",
							   "student",
							   "tavion_scepter",
							   "kyle_boss",
							   "luke",
							   "rebornacrobat",
							   NULL,
							   "alora_dual",
							   "cultist_destroyer",
							   "tavion_sith_sword",
							   "tavion_scepter",
							   "tavion_new",
							   "tavion_scepter",
							   "tavion_scepter",
							   "dkothos",
							   "vkothos",
							   "rosh_dark",
							   "vkothos",
							   "dkothos",
							   "rosh_dark",
							   "jedi_tf2" };
	const char *arena[]	   = { NULL,
							   "rebornforceuser",
							   "rebornfencer",
							   "shadowtrooper2",
							   "jedi",
							   "jedimaster",
							   "jedi_hf1",
							   "tavion_scepter",
							   "kyle",
							   "luke",
							   "rebornacrobat",
							   NULL,
							   "alora_dual",
							   "cultist",
							   "tavion_sith_sword",
							   "tavion_scepter",
							   "tavion_new",
							   "tavion_scepter",
							   "tavion_scepter",
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   NULL,
							   "jedi_tf2" };
	Check( entities.Count( ) == int( sizeof( arena ) / sizeof( arena[ 0 ] ) ), "duelist spawner coverage" );
	static_assert( sizeof( outcast ) == sizeof( arena ) && sizeof( campaign ) == sizeof( arena ) );
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t &type = *entities.Find( i, "classname" );
		const char			 *jk2  = DuelistSpawner( entities, i, type, false, false ).role;
		const char			 *jk3  = AcademySpecialist( entities, i, type, false ).role;
		const arenaNPC_t	  mp   = ArenaNPCRole( entities, i );
		Check( !DuelistSpawner( entities, i, type, false, true ).role, "no Outcast MP NPC" );
		Check( jk2 && outcast[ i ] ? ArenaDroidMatches( jk2, outcast[ i ] ) : jk2 == outcast[ i ], "JK2 Jedi" );
		Check( jk3 && campaign[ i ] ? ArenaDroidMatches( jk3, campaign[ i ] ) : jk3 == campaign[ i ], "JK3 Jedi" );
		Check( mp.role && arena[ i ] ? ArenaDroidMatches( mp.role, arena[ i ] ) : mp.role == arena[ i ], "arena Jedi" );
		Check( mp.randomStudent == ( i == 6 ), "random students must honor explicit types before flags" );
		if ( i == 3 || i == 4 ) {
			Check( mp.alternate && ArenaDroidMatches( mp.alternate, i == 3 ? "shadowtrooper" : "jedi2" ), "draw zero" );
		}
	}
}

#include "DroidProfileXL.inl"
#include "MouseXL.inl"

static void TestArenaInfantry( ) {
	const char			  text[] = R"map(
{ classname worldspawn }
{ classname info_player_deathmatch origin "0 0 24" }
{ classname NPC_Stormtrooper NPC_type snowtrooper fullName "Guard One" spawnscript "scenes/start" parm16 tail origin "64 0 24"
  angerscript "scenes/anger" deathscript "scenes/end" blockedscript "scenes/blocked" mindtrickscript "scenes/mind"
  ffirescript "scenes/ffire" ffdeathscript "scenes/ffdeath" lostenemyscript "scenes/lost" }
{ classname NPC_StormtrooperOfficer spawnscript bs_cinematic attackscript "scenes/shot" painscript "scenes/hit" awakescript "scenes/wake" fleescript bs_wait parm2 fire origin "128 0 24" }
{ classname NPC_StormtrooperOfficer spawnflags 14 origin "192 0 24" }
{ classname NPC_SwampTrooper spawnflags 1 origin "256 0 24" }
{ classname NPC_Tusken spawnflags 1 origin "320 0 24" }
{ classname NPC_Tusken spawnflags 1 NPC_type Tusken origin "384 0 24" }
{ classname NPC_Snowtrooper NPC_type tusken origin "448 0 24" }
{ classname NPC_spawner NPC_type STCommander origin "512 0 24" angles "10 90 5" script_targetname guard_spawn parm13 late }
{ classname NPC_spawner NPC_type unsupported origin "576 0 24" }
{ classname NPC_Noghri origin "640 0 24" }
{ classname NPC_Noghri NPC_type STOfficerAlt origin "704 0 24" }
{ classname NPC_Monster_Howler NPC_type rancor origin "768 0 24" }
{ classname NPC_spawner NPC_type Howler origin "832 0 24" }
{ classname NPC_MineMonster origin "896 0 24" }
{ classname NPC_Tie_Pilot NPC_type snowtrooper origin "960 0 24" }
{ classname NPC_spawner NPC_type StormPilot origin "1024 0 24" }
{ classname NPC_Gran origin "1088 0 24" }
{ classname NPC_Gran spawnflags 3 origin "1152 0 24" }
{ classname NPC_Gran spawnflags 2 origin "1216 0 24" }
{ classname NPC_Rodian spawnflags 2 origin "1280 0 24" }
{ classname NPC_Rodian spawnflags 1 origin "1344 0 24" }
{ classname NPC_Rodian spawnflags 1 NPC_type GranBoxer origin "1408 0 24" }
{ classname NPC_Gran spawnflags 3 NPC_type Rodian origin "1472 0 24" }
{ classname NPC_spawner NPC_type Gran2 origin "1536 0 24" }
{ classname NPC_Droid_Mouse NPC_type gonk origin "1600 0 24" }
{ classname NPC_Droid_R2D2 spawnflags 1 origin "1664 0 24" }
{ classname NPC_Droid_R5D2 spawnflags 0 origin "1728 0 24" }
{ classname NPC_Droid_Gonk origin "1792 0 24" }
{ classname NPC_Droid_Probe NPC_type gonk origin "1856 0 24" }
{ classname NPC_spawner NPC_type remote_sp origin "1920 0 24" }
{ classname NPC_Droid_Remote origin "1984 0 24" }
{ classname NPC_Droid_Seeker NPC_type probe origin "2048 0 24" }
{ classname NPC_Droid_Sentry origin "2112 0 24" }
{ classname NPC_Droid_Interrogator origin "2176 0 24" }
)map";
	idList<unsigned char> bytes	 = EntityFixture( text, sizeof( text ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "arena infantry fixture" );
	{
		static const char	  aliases[] = R"map({ classname worldspawn }
{ classname NPC_MineMonster NPC_type stormtrooper }
{ classname NPC_Monster_Glider NPC_type probe }
{ classname NPC_Monster_Rancor spawnflags 1 }
{ classname NPC_Monster_Mutant_Rancor }
{ classname NPC_Monster_Sand_Creature spawnflags 1 }
{ classname NPC_Monster_Sand_Creature }
{ classname NPC_Monster_Wampa }
{ classname NPC_spawner NPC_type Rancor spawnflags 6160 }
)map";
		idList<unsigned char> data		= EntityFixture( aliases, sizeof( aliases ) );
		bspView_t			  source;
		entityView_t		  actors;
		Check( source.Open( data.Ptr( ), data.Num( ) ) && actors.Open( source ), "creature fixture" );
		const char *expected[] = { "minemonster",		 "glider",		  "mutant_rancor", "mutant_rancor",
								   "sand_creature_fast", "sand_creature", "wampa",		   "rancor" };
		for ( int i = 1; i <= 8; ++i ) {
			const arenaNPC_t profile = AcademySpecialist( actors, i, *actors.Find( i, "classname" ), false );
			Check( profile.role && CampaignBeast( profile.role ) &&
					   ArenaDroidMatches( profile.role, expected[ i - 1 ] ),
				   "campaign beast alias" );
			if ( i <= 3 ) {
				const arenaNPC_t arena = ArenaNPCRole( actors, i );
				Check( arena.role && ArenaDroidMatches( arena.role, i == 3 ? "rancor" : expected[ i - 1 ] ),
					   "arena creature alias" );
			}
		}
	}
	const char *const droids[] = { "mouse", "r2d2_imp", "r5d2", "gonk" };
	for ( int i = 26; i < 30; ++i ) {
		const entityString_t &type = *entities.Find( i, "classname" );
		const arenaNPC_t	  sp   = AcademySpecialist( entities, i, type, false );
		const arenaNPC_t	  mp   = ArenaNPCRole( entities, i );
		Check( sp.role && ArenaDroidMatches( sp.role, droids[ i - 26 ] ), "campaign droid alias" );
		Check( mp.role && ArenaDroidMatches( mp.role, droids[ i - 26 ] ), "arena droid alias" );
	}
	const arenaNPC_t probe	= ArenaNPCRole( entities, 30 );
	const arenaNPC_t remote = ArenaNPCRole( entities, 31 );
	Check( probe.role && ArenaDroidMatches( probe.role, "probe" ), "arena probe overrides NPC_type" );
	Check( remote.role && ArenaDroidMatches( remote.role, "remote_sp" ), "explicit practice remote" );
	const arenaNPC_t seeker = ArenaNPCRole( entities, 32 );
	Check( seeker.role && ArenaDroidMatches( seeker.role, "remote" ),
		   "retail remote alias belongs to seeker behavior" );
	const char *const flying[] = { "seeker", "sentry", "interrogator" };
	for ( int i = 33; i < 36; ++i ) {
		const arenaNPC_t npc = ArenaNPCRole( entities, i );
		Check( npc.role && ArenaDroidMatches( npc.role, flying[ i - 33 ] ),
			   "arena flying specialist overrides NPC_type" );
	}
	const char *const roles[] = { "gran",	 "granshooter", "granboxer", "rodian",
								  "rodian2", "granboxer",	"rodian",	 "gran2" };
	for ( int i = 0; i < int( sizeof( roles ) / sizeof( roles[ 0 ] ) ); ++i ) {
		const arenaNPC_t npc = ArenaNPCRole( entities, 18 + i );
		Check( npc.role && ArenaDroidMatches( npc.role, roles[ i ] ) &&
				   ( i == 0 ? npc.alternate && ArenaDroidMatches( npc.alternate, "gran2" ) : !npc.alternate ),
			   "arena Gran or Rodian flag priority, random profile or explicit override" );
	}
	mapStart_t	  start = { 1, { 0, 0, 24 }, { 1, 0, 0, 0, 1, 0, 0, 0, 1 } };
	mapSettings_t settings;
	settings.entities		   = &entities;
	settings.starts			   = &start;
	settings.startCount		   = 1;
	settings.multiplayerArena  = true;
	settings.academyScene	   = true;
	settings.campaignModelStem = "fixture";
	settings.assetNamespace	   = "jk3";
	testFile_t	map;
	mapReport_t report;
	Check( WriteMap( bsp, 0, map, settings, report ), "arena infantry map export" );
	map.bytes.Append( 0 );
	const char *out = reinterpret_cast<const char *>( map.bytes.Ptr( ) );
	Check( strstr( out, "\"spawnscript\" \"jk3::icarus_npc_spawn_2\"" ) &&
			   strstr( out, "\"fullName\" \"Guard One\"" ) && strstr( out, "\"source_parm16\" \"tail\"" ) &&
			   strstr( out, "\"attack_function\" \"jk3::icarus_npc_attack_3\"" ) &&
			   strstr( out, "\"awakescript\" \"jk3::icarus_npc_awake_3\"" ) &&
			   strstr( out, "\"actor_pain_function\" \"jk3::icarus_npc_pain_3\"" ) &&
			   strstr( out, "\"fleescript\" \"bs_wait\"" ) && strstr( out, "\"source_parm2\" \"fire\"" ) &&
			   strstr( out, "\"spawnscript\" \"bs_cinematic\"" ),
		   "Arena NPC lost its linked spawn handler or behavior order" );
	Check( strstr( out, "\"anger_function\" \"jk3::icarus_npc_anger_2\"" ) &&
			   strstr( out, "\"death_function\" \"jk3::icarus_npc_death_2\"" ) &&
			   strstr( out, "\"blocked_function\" \"jk3::icarus_npc_blocked_2\"" ) &&
			   strstr( out, "\"mindtrick_function\" \"jk3::icarus_npc_mindtrick_2\"" ) &&
			   strstr( out, "\"ffire_function\" \"jk3::icarus_npc_ffire_2\"" ) &&
			   strstr( out, "\"ffdeath_function\" \"jk3::icarus_npc_ffdeath_2\"" ) &&
			   strstr( out, "\"lostenemyscript\" \"jk3::icarus_npc_lostenemy_2\"" ) &&
			   strstr( out, "\"scriptName_SET_LOSTENEMYSCRIPT\" \"scenes/lost\"" ) &&
			   strstr( out, "\"scriptName_SET_PAINSCRIPT\" \"scenes/hit\"" ) &&
			   !strstr( out, "scriptName_SET_MINDTRICKSCRIPT" ),
		   "Arena NPC precache dropped a behavior or exposed a write-only name" );
	Check( strstr( out, "\"source_script_targetname\" \"guard_spawn\"" ) &&
			   strstr( out, "\"npc_spawn_angles\" \"10 90 5\"" ) && strstr( out, "\"source_parm13\" \"late\"" ),
		   "Arena NPC lost its explicit script alias, spawn angles or late-bound parameters" );
	Check( strstr( out, "jk3_fixture_npc_stormtrooper_spawner" ) &&
			   strstr( out, "\"def_npc_alt\" \"jk3_fixture_npc_stormtrooper2\"" ) &&
			   strstr( out, "jk3_fixture_npc_stofficer_spawner" ) &&
			   strstr( out, "jk3_fixture_npc_rockettrooper_spawner" ),
		   "arena stormtrooper variant or officer flag priority" );
	Check( strstr( out, "jk3_fixture_npc_swamptrooper2_spawner" ) &&
			   strstr( out, "jk3_fixture_npc_tuskensniper_spawner" ) &&
			   strstr( out, "jk3_fixture_npc_tusken_spawner" ) &&
			   strstr( out, "jk3_fixture_npc_snowtrooper_spawner" ) &&
			   strstr( out, "jk3_fixture_npc_stcommander_spawner" ) && !strstr( out, "q3_npc_10" ),
		   "arena infantry flag, authored override or generic profile filter" );
	Check( strstr( out, "jk3_fixture_npc_noghri_spawner" ) && strstr( out, "jk3_fixture_npc_stofficeralt_spawner" ),
		   "Noghri default or explicit NPC_type" );
	const char *pilot = strstr( out, "jk3_fixture_npc_stormpilot_spawner" );
	Check( strstr( out, "jk3_fixture_npc_gran_spawner" ) &&
			   strstr( out, "\"def_npc_alt\" \"jk3_fixture_npc_gran2\"" ) &&
			   strstr( out, "jk3_fixture_npc_rodian_spawner" ) && strstr( out, "jk3_fixture_npc_rodian2_spawner" ),
		   "arena Gran and Rodian spawners must reference converted actor definitions" );
	Check( pilot && strstr( pilot + 1, "jk3_fixture_npc_stormpilot_spawner" ),
		   "Tie pilot alias must override NPC_type and the profile must also work on generic spawners" );
	const char *howler = strstr( out, "jk3_fixture_npc_howler_spawner" );
	Check( howler && strstr( howler + 1, "jk3_fixture_npc_howler_spawner" ) &&
			   !strstr( out, "jk3_fixture_npc_rancor_spawner" ) && strstr( out, "jk3_fixture_npc_minemonster_spawner" ),
		   "arena Howler and Mine Monster aliases must resolve before the media check" );
}

static void TestSpectatorStart( ) {
	const char *cases[] = {
		"{ classname worldspawn } { classname info_player_intermission_red origin \"10 20 30\" }",
		"{ classname worldspawn } { classname info_player_intermission origin \"3 4 5\" angle 90 target missing }",
		"{ classname worldspawn } { classname target_position targetname Aim origin \"1 2 3\" } "
		"{ classname info_player_intermission origin \"3 4 5\" angles \"10 20 -30\" target old target aim } "
		"{ classname info_player_intermission origin \"9 9 9\" } "
		"{ classname target_position targetname aim targetname other origin \"6 6 6\" } "
		"{ classname info_notnull targetname AIM origin \"4 5 -6\" }" };
	for ( int i = 0; i < 3; ++i ) {
		idList<unsigned char> bytes = EntityFixture( cases[ i ], int( strlen( cases[ i ] ) ) + 1 );
		bspView_t			  bsp;
		entityView_t		  entities;
		Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "spectator start fixture" );
		for ( int variant = 0; variant < 4; ++variant ) {
			mapSettings_t settings;
			settings.entities		  = &entities;
			settings.multiplayerArena = ( variant & 1 ) != 0;
			settings.academyScene	  = variant >= 2;
			settings.jk2Campaign	  = variant == 0;
			testFile_t	file;
			mapReport_t report;
			Check( WriteMap( bsp, 0, file, settings, report ), "spectator start conversion" );
			file.bytes.Append( 0 );
			const char *map = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			if ( !settings.multiplayerArena || !i ) {
				Check( !strstr( map, "\"spectator_" ), "campaign or team camera became a generic spectator start" );
				continue;
			}
			Check( strstr( map, "\"spectator_origin\" \"3 4 5\"" ) && !strstr( map, "\"spectator_origin\" \"9" ),
				   "first generic spectator position changed" );
			if ( i == 1 ) {
				Check( strstr( map, "\"spectator_angles\" \"0 90 0\"" ) &&
						   strstr( map, "\"spectator_target_count\" \"0\"" ),
					   "missing target lost the intermission yaw" );
			} else {
				Check( strstr( map, "\"spectator_angles\" \"10 20 -30\"" ) &&
						   strstr( map, "\"spectator_target_origin_1\" \"1 2 3\"" ) &&
						   strstr( map, "\"spectator_target_origin_2\" \"4 5 -6\"" ) &&
						   strstr( map, "\"spectator_target_count\" \"2\"" ),
					   "spectator targets lost their BSP order or last field values" );
			}
		}
	}
}

static void TestOutcastArenaStarts( ) {
	const char source[]			= "{ classname worldspawn }\n"
								  "{ classname info_player_imperial nohumans 1 spawnflags 1 target first target second }\n"
								  "{ classname info_player_rebel nobots 1 }\n"
								  "{ classname team_CTF_redplayer nobots 1 }\n"
								  "{ classname team_CTF_blueplayer }\n"
								  "{ classname team_CTF_redspawn }\n"
								  "{ classname team_CTF_bluespawn }\n";
	idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "Outcast arena starts" );
	mapStart_t starts[ 6 ] = { };
	for ( int i = 1; i <= 6; ++i ) {
		starts[ i - 1 ].sourceEntity = i;
		Check( PlayerStartClass( entities, i, false, true ) && !PlayerStartClass( entities, i, false, false ) &&
				   !PlayerStartClass( entities, i, true, false ) &&
				   ( PlayerStartClass( entities, i, true, true ) != NULL ) == ( i >= 3 ),
			   "Saga or CTF start scope" );
	}
	mapSettings_t settings;
	settings.entities		  = &entities;
	settings.multiplayerArena = true;
	settings.starts			  = starts;
	settings.startCount		  = 6;
	testFile_t	file;
	mapReport_t report;
	Check( WriteMap( bsp, 0, file, settings, report ) && report.playerStarts == 6, "Outcast arena export" );
	file.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( map, "\"info_player_deathmatch\"\n\"arena_start\" \"info_player_imperial\"" ) &&
			   strstr( map, "\"q3_source_entity\" \"1\"\n\"nohumans\" \"1\"" ) &&
			   strstr( map, "\"spawn_target\" \"second\"\n\"q3_spawnflags\" \"1\"" ) &&
			   strstr( map, "\"info_player_deathmatch\"\n\"arena_start\" \"info_player_rebel\"" ) &&
			   strstr( map, "\"q3_source_entity\" \"2\"\n\"nobots\" \"1\"" ),
		   "Outcast non-Saga alias, restrictions or spawn target" );
	Check( strstr( map, "\"team\" \"marine\"\n\"arena_start\" \"team_CTF_redplayer\"" ) &&
			   strstr( map, "\"team\" \"strogg\"\n\"arena_start\" \"team_CTF_blueplayer\"" ) &&
			   strstr( map, "\"team\" \"marine\"\n\"arena_start\" \"team_CTF_redspawn\"" ) &&
			   strstr( map, "\"team\" \"strogg\"\n\"arena_start\" \"team_CTF_bluespawn\"" ) &&
			   !strstr( map, "\"q3_source_entity\" \"3\"\n\"nobots\"" ),
		   "Outcast CTF initial, repeat and participant policy" );
}

static void TestEntities( ) {
	const char text[] = "// provenance\n{ \"classname\" \"worldspawn\" \"key\" \"first\" \"KEY\" \"second\" }\n"
						"/* start */ { classname info_player_start \"origin\" \"1 -2.5 3e1\" \"angle\" \"90\" "
						"\"spawnscript\" \"scripts\\test\\start\" \"targetname\" \"start\" \"empty\" \"\" "
						"\"message\" \"line\nraw\377\" }\n";
	idList<unsigned char>		bytes	 = EntityFixture( text, sizeof( text ) );
	const idList<unsigned char> original = bytes;
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "entity fixture invalid" );
	entityView_t entities;
	Check( entities.Open( bsp ) && entities.Count( ) == 2 && entities.PairCount( ) == 10,
		   "entity records or ordered pairs lost" );
	char				  value[ 128 ];
	const entityString_t *key = entities.Find( 0, "kEy" );
	Check( key != NULL && entities.CopyString( *key, value, sizeof( value ) ) && strcmp( value, "first" ) == 0,
		   "duplicate first-match lookup changed" );
	Check( entities.Pair( 0, 2 ) != NULL && entities.Equal( entities.Pair( 0, 2 )->value, "SECOND" ),
		   "duplicate pair or stable order lost" );
	key = entities.Find( 1, "spawnscript" );
	Check( key != NULL && entities.CopyString( *key, value, sizeof( value ) ) &&
			   strcmp( value, "scripts\\test\\start" ) == 0,
		   "source backslashes interpreted as escapes" );
	Check( entities.CopyAssetPath( 1, "spawnscript", value, sizeof( value ) ) &&
			   !strcmp( value, "scripts/test/start" ) && !entities.CopyAssetPath( 1, "spawnscript", value, 4 ) &&
			   !entities.CopyAssetPath( 1, "message", value, sizeof( value ) ) &&
			   entities.CopyAssetPath( 1, "absent", value, sizeof( value ) ) && !*value,
		   "asset key normalization or validation" );
	float origin[ 3 ] = { 0, 0, 0 };
	bool  found;
	Check( entities.Vector( 1, "origin", origin, found ) && found && origin[ 0 ] == 1 && origin[ 1 ] == -2.5f &&
			   origin[ 2 ] == 30,
		   "typed origin decode failed" );
	float angle = 0;
	Check( entities.Scalar( 1, "angle", angle, found ) && found && angle == 90, "typed angle decode failed" );
	Check( entities.Vector( 1, "absent", origin, found ) && !found && origin[ 0 ] == 1,
		   "absent field changed caller defaults" );
	key = entities.Find( 1, "origin" );
	Check( key != NULL && !entities.CopyString( *key, value, 2 ), "short string buffer silently truncated" );
	Check( entities.Entity( -1 ) == NULL && entities.Pair( 1, 100 ) == NULL && entities.Find( 9, "origin" ) == NULL,
		   "invalid entity index exposed data" );
	mapSettings_t mapSettings;
	mapSettings.entities   = &entities;
	mapStart_t start	   = { 1, { 1, -2.5f, 30 }, { 0, 1, 0, -1, 0, 0, 0, 0, 1 } };
	mapSettings.starts	   = &start;
	mapSettings.startCount = 1;
	testFile_t	map;
	mapReport_t report;
	Check( WriteMap( bsp, 0, map, mapSettings, report ) && report.playerStarts == 1 &&
			   report.sourceEntities == 2,
		   "native start export failed" );
	map.bytes.Append( 0 );
	const char *mapText = reinterpret_cast<const char *>( map.bytes.Ptr( ) );
	Check( strstr( mapText, "\"q3_source_entity\" \"1\"" ) != NULL &&
			   strstr( mapText, "\"rotation\" \"0 1 0 -1 0 0 0 0 1\"" ) != NULL &&
			   strstr( mapText, "\"origin\" \"1 -2.5 30\"" ) != NULL,
		   "source start identity/pose changed" );
	Check( strstr( mapText, "\"classname\" \"info_player_start\"" ) != NULL, "single-player spawn lost" );
	const char mixed[] =
		"{ classname worldspawn gravity 625 tier_storyinfo 0 enableDust 1 enableBreath 0 }\n"
		"{ classname info_player_start spawnflags 65 target spawn_hook }\n"
		"{ classname info_player_deathmatch nobots 1 }\n{ classname info_player_duel nohumans 1 }\n"
		"{ classname info_player_duel1 }\n{ classname info_player_duel2 }\n"
		"{ classname team_CTF_redplayer }\n{ classname team_CTF_bluespawn }\n{ classname "
		"info_player_start_red nobots 0 }\n{ classname info_player_start_blue nohumans -1 }\n"
		"{ classname info_player_siegeteam1 startoff 1 idealclass engineer }\n{ classname info_player_siegeteam2 }\n"
		"{ classname target_delay targetname start target gates wait 0 random 0.125 spawnflags 1 }\n"
		"{ classname target_counter targetname gates target finish target2 retry count 3 bounceCount -1 }\n"
		"{ classname target_random target winners }\n{ classname target_give target kit }\n"
		"{ classname target_print message @START wait 700 }\n{ classname func_timer spawnflags 1 }\n"
		"{ classname trigger_always target start }\n"
		"{ classname trigger_entdist target near target2 far ownername pivot NPC_target \"jan rosh\" distance 64 "
		"spawnflags 3 }\n"
		"{ classname trigger_visible target seen random 42 FOV 30 radius 256 spawnflags 128 }\n"
		"{ classname target_change_parm targetname edit parm1 +2 parm16 \"patrol end\" }\n"
		"{ classname target_escapetrig escapetime 7500 }\n"
		"{ classname target_print message @SIEGE_KORR_PRINT_25 }\n"
		"{ classname target_print message @@SIEGE_KORR_PRINT_25 }\n"
		"{ classname target_remove_powerups targetname strip }\n"
		"{ classname target_level_change targetname travel mapname ffa2 tier_storyinfo 8 }\n"
		"{ classname item_shield_sm_instant targetname kit team TEAM_ENEMY spawnflags 4 count -7 "
		"sabertype single_2 saberColor green saberSolo 1 }\n"
		"{ classname misc_model_health_power_converter count 0 chargerate 145 nodrain 1 }\n";
	idList<unsigned char> mixedBytes = EntityFixture( mixed, sizeof( mixed ) );
	bspView_t			  mixedBsp;
	entityView_t		  mixedEntities;
	Check( mixedBsp.Open( mixedBytes.Ptr( ), mixedBytes.Num( ) ) && mixedEntities.Open( mixedBsp ),
		   "mixed start fixture invalid" );
	mapStart_t markers[]	  = { start, start, start, start, start, start, start, start, start, start, start };
	markers[ 1 ].sourceEntity = 2;
	mapSettings_t arena		  = mapSettings;
	arena.entities			  = &mixedEntities;
	arena.starts			  = markers;
	arena.startCount		  = 2;
	mapSettings_t campaign	  = arena;
	campaign.academyScene	  = true;
	campaign.startCount		  = 1;
	idStr::Copynz( markers[ 0 ].spawnGroup, "entry", sizeof( markers[ 0 ].spawnGroup ) );
	idStr::Copynz( markers[ 0 ].campaignTarget, "arrival", sizeof( markers[ 0 ].campaignTarget ) );
	mapScriptRunner_t checkpoint = { };
	checkpoint.sourceEntity		 = 46;
	checkpoint.checkpoint		 = true;
	checkpoint.relayCallback	 = true;
	checkpoint.count			 = -1;
	mapScriptRunner_t runners[ 2 ] = { checkpoint, { } };
	runners[ 1 ].worldSpawn		   = true;
	runners[ 1 ].count			   = 1;
	idStr::Copynz( runners[ 1 ].sourceScript, "scripts/start.ibi", sizeof( runners[ 1 ].sourceScript ) );
	campaign.scriptRunners	   = runners;
	campaign.scriptRunnerCount = 2;
	testFile_t campaignMap;
	Check( WriteMap( mixedBsp, 0, campaignMap, campaign, report ), "Academy campaign start export failed" );
	campaignMap.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( campaignMap.bytes.Ptr( ) ), "\"keep_prev\" \"1\"" ) != NULL,
		   "Academy KEEP_PREV lost when combined with other start flags" );
	const char *academyEntry = reinterpret_cast<const char *>( campaignMap.bytes.Ptr( ) );
	Check( strstr( academyEntry, "\"source_targetname\" \"entry\"" ) &&
			   strstr( academyEntry, "\"spawn_target\" \"arrival\"" ),
		   "Academy start mixed up incoming and outgoing targets" );
	Check( strstr( academyEntry, "\"function\" \"jk3::icarus_runner_0\"\n\"source_script\" \"scripts/start.ibi\"" ) &&
			   strstr( academyEntry, "\"world_spawn\" \"1\"\n}" ),
		   "world script must use a nonspatial campaign runner" );
	Check( strstr( academyEntry, "\"checkpoint\" \"1\"\n\"function\" \"jk3::icarus_runner_46\"" ),
		   "Academy checkpoint did not bind its Use callback" );
	mapSettings_t	  grant	 = campaign;
	mapScriptRunner_t reward = { };
	reward.sourceEntity		 = mixedEntities.Count( ) - 2;
	reward.pickupKind		 = MAP_PICKUP_SHIELD_SMALL;
	idStr::Copynz( reward.targetName, "kit", sizeof( reward.targetName ) );
	grant.scriptRunnerCount = 1;
	grant.scriptRunners		= &reward;
	testFile_t grantMap;
	Check( WriteMap( mixedBsp, 0, grantMap, grant, report ), "target_give pickup conversion failed" );
	grantMap.bytes.Append( 0 );
	const char *grantText = reinterpret_cast<const char *>( grantMap.bytes.Ptr( ) );
	Check( strstr( grantText, "\"source_team\" \"TEAM_ENEMY\"\n\"source_spawnflags\" \"4\"\n\"no_respawn\" \"1\"" ) &&
			   !strstr( grantText, "\"team\" \"TEAM_ENEMY\"" ),
		   "pickup flags or Academy team isolation lost" );
	reward.pickupKind	  = { };
	reward.campaignPickup = true;
	idStr::Copynz( reward.sourceModelClass, "item_medpak_instant", sizeof( reward.sourceModelClass ) );
	idStr::Copynz( reward.placedModel, "models/jk3/medpac.lwo", sizeof( reward.placedModel ) );
	idStr::Copynz( reward.relayTarget, "after", sizeof( reward.relayTarget ) );
	for ( int i = 0; i < 2; ++i ) {
		grant.academyScene = i == 0;
		grant.jk2Campaign  = !grant.academyScene;
		reward.modelFlags  = i == 0 ? 0 : 33;
		testFile_t pickupMap;
		Check( WriteMap( mixedBsp, 0, pickupMap, grant, report ), "campaign medpac export failed" );
		pickupMap.bytes.Append( 0 );
		const char *pickup =
			strstr( reinterpret_cast<const char *>( pickupMap.bytes.Ptr( ) ), "\"classname\" \"campaign_medpac\"" );
		Check( pickup && strstr( pickup, "\"count\" \"-7\"" ) && strstr( pickup, "\"source_targetname\" \"kit\"" ) &&
				   strstr( pickup, "\"source_target\" \"after\"" ),
			   "medpac count or aliases lost" );
		if ( grant.academyScene ) {
			Check( strstr( pickup, "\"source_team\" \"TEAM_ENEMY\"" ) && strstr( pickup, "\"mins\" \"-8 -8 -3\"" ) &&
					   strstr( pickup, "\"start_off\" \"1\"" ) && strstr( pickup, "\"drop_on_release\" \"1\"" ),
				   "Academy named medpac must wait for item_spawn_use" );
		} else {
			Check( !strstr( pickup, "\"source_team\"" ) && strstr( pickup, "\"mins\" \"-8 -8 -4\"" ) &&
					   strstr( pickup, "\"start_off\" \"1\"" ) && strstr( pickup, "\"nodrop\" \"1\"" ),
				   "Outcast suspended invisible medpac flags lost" );
		}
	}
	idStr::Copynz( reward.sourceModelClass, "weapon_saber", sizeof( reward.sourceModelClass ) );
	reward.origin[ 2 ] = 7;
	for ( int i = 0; i < 2; ++i ) {
		grant.academyScene = i == 0;
		grant.jk2Campaign  = !grant.academyScene;
		reward.modelFlags  = i == 0 ? 136 : 33;
		idStr::Copynz( reward.placedModel, i == 0 ? "models/jk3/saber.lwo" : "models/jk2/saber.lwo",
					   sizeof( reward.placedModel ) );
		testFile_t saberMap;
		Check( WriteMap( mixedBsp, 0, saberMap, grant, report ), "campaign saber export failed" );
		saberMap.bytes.Append( 0 );
		const char *pickup =
			strstr( reinterpret_cast<const char *>( saberMap.bytes.Ptr( ) ), "\"classname\" \"campaign_saber\"" );
		Check( pickup && strstr( pickup, "\"mins\" \"-16 -16 -8\"\n\"maxs\" \"16 16 16\"" ) &&
				   strstr( pickup, "\"source_targetname\" \"kit\"" ) && strstr( pickup, "\"source_target\" \"after\"" ),
			   "saber bounds or target aliases lost" );
		if ( grant.academyScene ) {
			Check( strstr( pickup, "\"saberType\" \"single_2\"\n\"saberColor\" \"green\"\n\"saberSolo\" \"1\"" ) &&
					   strstr( pickup, "\"no_touch\" \"1\"" ) && strstr( pickup, "\"start_off\" \"1\"" ),
				   "Academy saber metadata or delayed non-solid pickup lost" );
		} else {
			Check( !strstr( pickup, "\"saberType\"" ) && !strstr( pickup, "\"saberColor\"" ) &&
					   !strstr( pickup, "\"saberSolo\"" ) && strstr( pickup, "\"start_off\" \"1\"" ) &&
					   strstr( pickup, "\"nodrop\" \"1\"" ),
				   "Outcast suspended saber lost flags or imported Academy equipment" );
		}
	}
	const char *const supplies[] = { "item_shield_sm_instant", "item_shield_lrg_instant",
									 "ammo_blaster",		   "ammo_powercell",
									 "ammo_metallic_bolts",	   "ammo_rockets",
									 "ammo_thermal",		   "ammo_tripmine",
									 "ammo_detpack",		   "ammo_force",
									 "ammo_emplaced" };
	const char *const grants[]	 = { "\"inv_armor\" \"25\"",
									 "\"inv_armor\" \"50\"",
									 "\"inv_ammo_blaster\" \"25\"",
									 "\"inv_ammo_powercell\" \"100\"",
									 "\"inv_ammo_metal_bolts\" \"100\"",
									 "\"inv_ammo_rocketlauncher\" \"3\"",
									 "\"inv_ammo_thermal\" \"4\"",
									 "\"inv_ammo_tripmine\" \"3\"",
									 "\"inv_ammo_detpack\" \"3\"",
									 "\"inv_ammo_force\" \"100\"",
									 "\"inv_ammo_emplaced\" \"100\"" };
	reward.modelFlags			 = 0;
	reward.targetName[ 0 ]		 = 0;
	idStr::Copynz( reward.actorUseFunction, "icarus_pickup_7", sizeof( reward.actorUseFunction ) );
	for ( int i = 0; i < int( sizeof( supplies ) / sizeof( supplies[ 0 ] ) ); ++i ) {
		for ( int title = 0; title < 2; ++title ) {
			grant.academyScene = title != 0;
			grant.jk2Campaign  = !grant.academyScene;
			idStr::Copynz( reward.sourceModelClass, supplies[ i ], sizeof( reward.sourceModelClass ) );
			if ( !strcmp( supplies[ i ], "ammo_emplaced" ) ) {
				reward.placedModel[ 0 ] = 0;
			}
			testFile_t emitted;
			Check( WriteMap( mixedBsp, 0, emitted, grant, report ), "campaign supply export failed" );
			emitted.bytes.Append( 0 );
			const char *record =
				strstr( reinterpret_cast<const char *>( emitted.bytes.Ptr( ) ),
						i < 2 ? "\"classname\" \"campaign_shield\"" : "\"classname\" \"campaign_ammo\"" );
			Check( record && strstr( record, grants[ i ] ) && strstr( record, "\"function\" \"icarus_pickup_7\"" ) &&
					   !strstr( record, "\"start_off\"" ) && strstr( record, "\"origin\" \"0 0 8\"" ),
				   supplies[ i ] );
			if ( !strcmp( supplies[ i ], "ammo_emplaced" ) ) {
				Check( record && strstr( record, "\"model\" \"\"" ) && strstr( record, "\"mins\" \"-8 -8 0\"" ) &&
						   strstr( record, "\"maxs\" \"8 8 16\"" ),
					   "tag-only emplaced pickup lost its trigger hull" );
			}
			if ( !i ) {
				Check( record && strstr( record, title ? "\"mins\" \"-8 -8 0\"" : "\"mins\" \"-8 -8 -4\"" ),
					   "small shield bounds must follow the source title" );
			}
		}
	}
	campaign.academyScene = false;
	campaign.jk2Campaign  = true;
	testFile_t outcastMap;
	Check( WriteMap( mixedBsp, 0, outcastMap, campaign, report ), "Outcast campaign start export failed" );
	outcastMap.bytes.Append( 0 );
	const char *outcastEntry = reinterpret_cast<const char *>( outcastMap.bytes.Ptr( ) );
	Check( strstr( outcastEntry, "\"source_targetname\" \"entry\"" ) &&
			   strstr( outcastEntry, "\"spawn_target\" \"arrival\"" ),
		   "Outcast start mixed up incoming and outgoing targets" );
	Check( strstr( outcastEntry, "\"function\" \"icarus_runner_0\"\n\"source_script\" \"scripts/start.ibi\"" ) &&
			   strstr( outcastEntry, "\"world_spawn\" \"1\"\n}" ),
		   "world script must use a nonspatial campaign runner" );
	Check( strstr( outcastEntry, "\"checkpoint\" \"1\"\n\"function\" \"icarus_runner_46\"" ),
		   "Outcast checkpoint did not bind its Use callback" );
	markers[ 0 ].campaignTarget[ 0 ] = '\0';
	arena.multiplayerArena	  = true;
	arena.botLevelFlags		  = 3;
	testFile_t arenaMap;
	Check( WriteMap( mixedBsp, 0, arenaMap, arena, report ) && report.playerStarts == 2,
		   "mixed start export failed" );
	arenaMap.bytes.Append( 0 );
	const char *arenaText = reinterpret_cast<const char *>( arenaMap.bytes.Ptr( ) );
	Check( !strstr( arenaText, "\"source_targetname\" \"entry\"" ), "Campaign entry leaked into Outcast arena" );
	Check( strstr( arenaText, "\"bot_levelFlags\" \"3\"\n\"title\" \"jk2\"\n" ) != NULL,
		   "arena world properties missing" );
	Check( strstr( arenaText, "\"info_player_start\"\n\"name\" \"q3_start_1\"" ) != NULL &&
			   strstr( arenaText, "\"info_player_deathmatch\"\n\"name\" \"q3_start_2\"" ) != NULL,
		   "mixed start classes lost their source identities" );
	arena.academyScene = true;
	arena.startCount   = 11;
	idStr::Copynz( markers[ 9 ].spawnGroup, "stage2", sizeof( markers[ 9 ].spawnGroup ) );
	for ( int i = 2; i < arena.startCount; ++i ) {
		markers[ i ].sourceEntity = i + 1;
		Check( !PlayerStartClass( mixedEntities, i + 1, false, false ), "Arena start leaked into campaign" );
	}
	{
		mapSettings_t		 motion = arena;
		idList<flightClip_t> tracks;
		flightClip_t		 clip = { };
		clip.name				  = "tracks/elevator";
		clip.milliseconds		  = 50;
		clip.frameCount			  = 2;
		clip.samples[ 2 ][ 0 ]	  = 12.5f;
		clip.notes.Append( roffNote_t{ 1, "loop reset" } );
		tracks.Append( clip );
		motion.arenaRoffs			= &tracks;
		mapScriptRunner_t tags[ 3 ] = { };
		motion.scriptRunners		= tags;
		motion.scriptRunnerCount	= 3;
		for ( int i = 0; i < 3; ++i ) {
			tags[ i ].referenceTag = true;
			tags[ i ].sourceEntity = 70 + i;
			idStr::Copynz( tags[ i ].targetName, "floor", sizeof( tags[ i ].targetName ) );
		}
		idStr::Copynz( tags[ 0 ].tagOwner, "lift", sizeof( tags[ 0 ].tagOwner ) );
		testFile_t trackMap;
		Check( WriteMap( mixedBsp, 0, trackMap, motion, report ), "arena motion export" );
		trackMap.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( trackMap.bytes.Ptr( ) );
		Check( strstr( text, "\"roff_0_name\" \"tracks/elevator\"" ) && strstr( text, "\"roff_0_2_pos\" \"12.5" ) &&
				   strstr( text, "\"roff_0_1_note0\" \"loop reset\"" ) && strstr( text, "\"roff_0_1_notes\" \"1\"" ),
			   "world motion bank omitted its name, terminal sample or notes" );
		Check( strstr( text, "\"ref_tag_name\" \"floor\"\n\"ownername\" \"lift\"\n\"name\" \"q3_ref_owned_70\"" ) &&
				   strstr( text, "\"name\" \"q3_ref_tag_floor\"" ) &&
				   strstr( text, "\"name\" \"q3_ref_duplicate_72\"" ),
			   "source owner or duplicate tag registration lost" );
	}
	mapScriptRunner_t changes[ 2 ] = { };
	mapSettings_t	  activation   = arena;
	activation.scriptRunners	   = changes;
	activation.scriptRunnerCount   = 2;
	for ( int i = 0; i < 2; ++i ) {
		changes[ i ].sourceEntity		= i + 100;
		changes[ i ].siegeTarget		= true;
		changes[ i ].changesActiveState = true;
		changes[ i ].activeState		= i != 0;
		idStr::Copynz( changes[ i ].relayTarget, "group", sizeof( changes[ i ].relayTarget ) );
	}
	changes[ 1 ].relayCallback = true;
	testFile_t stateMap;
	Check( WriteMap( mixedBsp, 0, stateMap, activation, report ), "Academy state setter export failed" );
	stateMap.bytes.Append( 0 );
	const char *stateText = reinterpret_cast<const char *>( stateMap.bytes.Ptr( ) );
	Check( strstr( stateText, "\"source_target\" \"group\"\n\"set_active\" \"0\"" ) &&
			   strstr( stateText, "\"source_target\" \"group\"\n\"set_active\" \"1\"" ),
		   "Academy MP lost activation direction on shared targets" );
	Check( strstr( stateText, "\"arena_script\" \"1\"" ) &&
			   strstr( stateText, "\"function\" \"jk3::icarus_runner_101\"" ) &&
			   !strstr( stateText, "jk3::icarus_runner_100" ),
		   "Academy state callbacks must bind only the scripted receiver" );
	changes[ 0 ].changesActiveState = false;
	changes[ 0 ].siegeDecomplete	= true;
	changes[ 0 ].siegeSide			= 2;
	changes[ 0 ].siegeObjective		= 6;
	changes[ 1 ].changesActiveState = false;
	changes[ 1 ].relayCallback		= false;
	changes[ 1 ].siegeEnd			= true;
	idStr::Copynz( changes[ 1 ].targetName, "siegeend", sizeof( changes[ 1 ].targetName ) );
	testFile_t roundMap;
	Check( WriteMap( mixedBsp, 0, roundMap, activation, report ), "Siege round receiver export" );
	roundMap.bytes.Append( 0 );
	const char *roundText = reinterpret_cast<const char *>( roundMap.bytes.Ptr( ) );
	Check( strstr( roundText, "\"decomplete\" \"1\"\n\"side\" \"2\"\n\"objective\" \"6\"" ) &&
			   strstr( roundText, "\"source_targetname\" \"siegeend\"" ) && strstr( roundText, "\"end_round\" \"1\"" ),
		   "Siege reversal or round-end receiver lost its action" );
	mapScriptRunner_t station = { };
	station.sourceEntity	  = mixedEntities.Count( ) - 1;
	station.floorStation	  = MAP_FLOOR_STATION_HEALTH;
	idStr::Copynz( station.sourceModelClass, "misc_model_health_power_converter", sizeof( station.sourceModelClass ) );
	activation.scriptRunners	 = &station;
	activation.scriptRunnerCount = 1;
	testFile_t stationMap;
	Check( WriteMap( mixedBsp, 0, stationMap, activation, report ), "MP station export failed" );
	stationMap.bytes.Append( 0 );
	const char *stationText = reinterpret_cast<const char *>( stationMap.bytes.Ptr( ) );
	Check( strstr( stationText, "\"classname\" \"floor_station\"" ) &&
			   strstr( stationText, "\"station_count\" \"0\"\n\"chargerate\" \"145\"\n\"nodrain\" \"1\"" ),
		   "MP health station lost explicit empty count or recharge metadata" );
	station.sourceModelClass[ 0 ] = '\0';
	station.floorStation		  = MAP_FLOOR_STATION_SHIELD;
	station.floorStationCharge	  = 50;
	idStr::Copynz( station.targetName, "charger", sizeof( station.targetName ) );
	idStr::Copynz( station.scriptTargetName, "shield_unit1", sizeof( station.scriptTargetName ) );
	mapSettings_t outcastStation	 = campaign;
	outcastStation.scriptRunnerCount = 1;
	outcastStation.scriptRunners	 = &station;
	testFile_t legacyStation;
	Check( WriteMap( mixedBsp, 0, legacyStation, outcastStation, report ), "Outcast station export failed" );
	legacyStation.bytes.Append( 0 );
	const char *legacyText = reinterpret_cast<const char *>( legacyStation.bytes.Ptr( ) );
	Check( strstr( legacyText, "\"source_targetname\" \"charger\"\n\"source_script_targetname\" \"shield_unit1\"" ) &&
			   strstr( legacyText, "\"station_count\" \"50\"" ),
		   "Outcast floor unit lost aliases or charge" );
	mapScriptRunner_t faller = { };
	faller.sourceEntity		 = 102;
	faller.faller			 = true;
	faller.fallerInterval	 = 525;
	faller.fallerFudge		 = 125;
	idStr::Copynz( faller.targetName, "start_fall", sizeof( faller.targetName ) );
	activation.scriptRunners	 = &faller;
	activation.scriptRunnerCount = 1;
	testFile_t fallerMap;
	Check( WriteMap( mixedBsp, 0, fallerMap, activation, report ), "faller export failed" );
	fallerMap.bytes.Append( 0 );
	const char *fallerText = reinterpret_cast<const char *>( fallerMap.bytes.Ptr( ) );
	Check(
		strstr( fallerText, "\"classname\" \"misc_faller\"" ) &&
			strstr( fallerText, "\"source_targetname\" \"start_fall\"\n\"interval\" \"525\"\n\"fudgefactor\" \"125\"" ),
		"faller lost trigger identity or millisecond schedule" );
	testFile_t academyMap;
	Check( WriteMap( mixedBsp, 0, academyMap, arena, report ) && report.playerStarts == 11,
		   "Academy multiplayer starts lost" );
	academyMap.bytes.Append( 0 );
	const char *academyText = reinterpret_cast<const char *>( academyMap.bytes.Ptr( ) );
	Check( !strstr( academyText, "\"arena_script\"" ), "unscripted arena requested campaign startup" );
	mapScriptRunner_t receiver = { };
	receiver.worldTarget	   = true;
	receiver.relayCallback	   = true;
	for ( int i = 1; i < mixedEntities.Count( ); ++i ) {
		const entityString_t *type = mixedEntities.Find( i, "classname" );
		if ( type && mixedEntities.Equal( *type, "target_print" ) ) {
			receiver.sourceEntity = i;
			break;
		}
	}
	mapSettings_t scripted	   = arena;
	scripted.scriptRunnerCount = 1;
	scripted.scriptRunners	   = &receiver;
	testFile_t scriptedMap;
	Check( WriteMap( mixedBsp, 0, scriptedMap, scripted, report ), "arena script binding failed" );
	scriptedMap.bytes.Append( 0 );
	const char *bound = reinterpret_cast<const char *>( scriptedMap.bytes.Ptr( ) );
	char		callback[ 80 ];
	idStr::snPrintf( callback, sizeof( callback ), "\"function\" \"jk3::icarus_runner_%d\"", receiver.sourceEntity );
	Check( strstr( bound, "\"arena_script\" \"1\"" ) && strstr( bound, callback ),
		   "arena use script marker and target function must travel together" );
	receiver.sourceEntity = 13;
	receiver.siegeOnly	  = true;
	receiver.arenaSpawn	  = true;
	testFile_t siegeCounter;
	Check( WriteMap( mixedBsp, 0, siegeCounter, scripted, report ), "scripted Siege counter export" );
	siegeCounter.bytes.Append( 0 );
	const char *counter = reinterpret_cast<const char *>( siegeCounter.bytes.Ptr( ) );
	Check( strstr( counter, "\"source_classname\" \"target_counter\"" ) &&
			   strstr( counter, "\"counter_target2\" \"retry\"" ) &&
			   strstr( counter,
					   "\"bounceCount\" \"-1\"\n\"siege_only\" \"1\"\n"
					   "\"spawn_function\" \"jk3::icarus_spawn_13\"\n\"function\" \"jk3::icarus_runner_13\"" ) &&
			   !strstr( counter, "q3_siege_13" ),
		   "Siege counter lost its gate, repeat state or receiver callbacks" );
	receiver.relayCallback = false;
	testFile_t spawnOnly;
	Check( WriteMap( mixedBsp, 0, spawnOnly, scripted, report ), "spawn-only receiver export" );
	spawnOnly.bytes.Append( 0 );
	const char *spawnText = reinterpret_cast<const char *>( spawnOnly.bytes.Ptr( ) );
	Check( strstr( spawnText, "\"arena_script\" \"1\"" ) && strstr( spawnText, "jk3::icarus_spawn_13" ) &&
			   !strstr( spawnText, "icarus_runner_13" ),
		   "spawn-only receiver acquired a second callback" );
	Check( GiveOnlyItem( mixedEntities, "kit" ) && !GiveOnlyItem( mixedEntities, "start" ) &&
			   !GiveOnlyItem( mixedEntities, "unknown" ),
		   "Only target_give items suppress respawn" );
	const char *const maps[] = { outcastEntry, academyEntry, arenaText, academyText };
	Check( academyTargetCount == 119 && AcademyTargetString( "@siege_korr_loc_10" ) == 91150080 &&
			   AcademyTargetString( "@SIEGE_3_KOR_DS_LOST" ) == 91150081 &&
			   AcademyTargetString( "@SIEGE_HOTH_REBEL_OBJ_1_WIN" ) == 91150118 &&
			   AcademyTargetString( "@siege_hoth_loc_1" ) == 91150059 &&
			   AcademyTargetString( "@siege_dese_print_1" ) == 91150000 &&
			   AcademyTargetString( "@SIEGE_HOTH_PRINT_8" ) == 91150018 &&
			   AcademyTargetString( "@SIEGE_KORR_PRINT_26" ) == 0,
		   "Academy StringEd target references changed slots or accepted an unknown entry" );
	for ( const char *map : maps ) {
		Check( strstr( map, "\"message\" \"@@SIEGE_KORR_PRINT_25\"" ) &&
				   strstr( map, map == academyText ? "\"message\" \"#str_91150045\""
												   : "\"message\" \"@SIEGE_KORR_PRINT_25\"" ),
			   "Only Academy MP resolves a single @ target_print token to a native language ID" );
		const bool campaign = map == outcastEntry || map == academyEntry;
		Check( !strstr( map, "target_escapetrig" ) &&
				   ( strstr( map, "\"classname\" \"campaign_trigger\"" ) != NULL ) == campaign &&
				   ( strstr( map, "\"source_classname\" \"target_change_parm\"" ) != NULL ) == campaign,
			   "Campaign triggers or codemp GT_SINGLE_PLAYER escaped into an unsupported mode" );
		if ( campaign ) {
			Check( strstr( map, "\"source_target2\" \"far\"" ) && strstr( map, "\"ownername\" \"pivot\"" ) &&
					   strstr( map, "\"NPC_target\" \"jan rosh\"" ) && strstr( map, "\"distance\" \"64\"" ) &&
					   strstr( map, "\"source_spawnflags\" \"128\"" ) && strstr( map, "\"FOV\" \"30\"" ) &&
					   strstr( map, "\"radius\" \"256\"" ) && strstr( map, "\"source_parm1\" \"+2\"" ) &&
					   strstr( map, "\"source_parm16\" \"patrol end\"" ) && !strstr( map, "\"source_parm2\"" ),
				   "Distance routing, sight aliases or sparse script parameter edits lost" );
		}
		Check( strstr( map, "\"world_target\"\n\"name\" \"q3_relay_12\"" ) &&
				   strstr( map, "\"source_spawnflags\" \"1\"\n\"wait\" \"0\"\n\"random\" \"0.125\"" ) &&
				   strstr( map, "\"message\" \"@START\"\n\"wait\" \"700\"" ) &&
				   strstr( map, "\"source_classname\" \"func_timer\"" ) &&
				   strstr( map, "\"source_classname\" \"trigger_always\"" ),
			   "World targets lost source timing, flags or message" );
		Check( ( strstr( map, "\"source_classname\" \"target_remove_powerups\"" ) != NULL ) ==
				   ( map == arenaText || map == academyText ),
			   "Powerup removal must only spawn in multiplayer" );
		Check( ( strstr( map, "\"source_classname\" \"target_level_change\"" ) != NULL ) == ( map == academyText ) &&
				   ( strstr( map, "\"mapname\" \"ffa2\"" ) != NULL ) == ( map == academyText ) &&
				   !strstr( map, "\"tier_storyinfo\" \"8\"" ),
			   "Academy server travel must stay separate from campaign progression" );
		Check( ( strstr( map, "\"counter_target2\" \"retry\"" ) != NULL ) == ( map != arenaText ) &&
				   ( strstr( map, "\"source_classname\" \"target_random\"" ) != NULL ) == ( map != arenaText ),
			   "Outcast MP must exclude counter and random targets" );
	}
	const char *storyKey = "\"tier_storyinfo\" \"0\"";
	Check( strstr( academyEntry, storyKey ) && !strstr( outcastEntry, storyKey ) && !strstr( arenaText, storyKey ) &&
			   !strstr( academyText, storyKey ),
		   "explicit story reset must survive only in Academy campaign worldspawn" );
	const char *gravityKey	= "\"gravity\" \"625\"";
	Check( strstr( academyEntry, gravityKey ) && strstr( outcastEntry, gravityKey ) &&
			   strstr( arenaText, gravityKey ) && strstr( academyText, gravityKey ),
		   "authored gravity lost in campaign or arena worldspawn" );
	const char *arenaSwitches[] = { "\"enableDust\" \"1\"", "\"enableBreath\" \"0\"" };
	for ( const char *key : arenaSwitches ) {
		Check( strstr( arenaText, key ) && strstr( academyText, key ) && !strstr( academyEntry, key ) &&
				   !strstr( outcastEntry, key ),
			   "arena weather setting lost or leaked into campaign" );
	}
	for ( const char *map : maps ) {
		const bool arenaMap = map == arenaText || map == academyText;
		Check( ( strstr( map, "\"arena_start\" \"info_player_start\"" ) != NULL ) == arenaMap &&
				   ( strstr( map, "\"spawn_target\" \"spawn_hook\"\n\"q3_spawnflags\" \"65\"" ) != NULL ) == arenaMap,
			   "deathmatch alias, initial flag or spawn target crossed session modes" );
	}
	Check( !strstr( academyText, "\"keep_prev\"" ), "Campaign shield policy leaked into multiplayer" );
	Check( !strstr( academyText, "\"source_targetname\" \"entry\"" ), "Campaign entry leaked into Academy arena" );
	Check( strstr( academyText, "\"team\" \"marine\"\n\"arena_start\" \"info_player_siegeteam1\"" ) &&
			   strstr( academyText,
					   "\"q3_source_entity\" \"10\"\n\"startoff\" \"1\"\n\"source_targetname\" \"stage2\"" ) &&
			   strstr( academyText, "\"idealclass\" \"engineer\"" ) &&
			   strstr( academyText, "\"team\" \"strogg\"\n\"arena_start\" \"info_player_siegeteam2\"" ) &&
			   strstr( academyText, "\"q3_source_entity\" \"11\"\n\"origin\"" ),
		   "Siege start group, activation or side" );
	Check( strstr( academyText, "\"title\" \"jk3\"" ) && !strstr( academyText, "player_jaden" ) &&
			   !strstr( academyText, "\"title\" \"jk2\"" ),
		   "Arena leaked campaign or Outcast player identity" );
	Check(
		strstr( arenaText, "\"q3_source_entity\" \"2\"\n\"nobots\" \"1\"" ) &&
			strstr( academyText, "\"q3_source_entity\" \"2\"\n\"nobots\" \"1\"" ) &&
			strstr( academyText, "\"q3_source_entity\" \"3\"\n\"nohumans\" \"1\"" ) &&
			strstr( academyText,
					"\"info_player_start_red\"\n\"name\" \"q3_start_8\"\n\"q3_source_entity\" \"8\"\n\"origin\"" ) &&
			strstr(
				academyText,
				"\"info_player_start_blue\"\n\"name\" \"q3_start_9\"\n\"q3_source_entity\" \"9\"\n\"nohumans\" \"1\"" ),
		"Academy start exclusions or Team FFA identities lost" );
	Check( strstr( academyText, "\"info_player_duel\"\n\"name\" \"q3_start_3\"" ) &&
			   strstr( academyText, "\"info_player_duel1\"\n\"name\" \"q3_start_4\"" ) &&
			   strstr( academyText, "\"info_player_duel2\"\n\"name\" \"q3_start_5\"" ),
		   "Duel role starts lost" );
	Check(
		strstr( academyText, "\"info_player_team\"\n\"team\" \"marine\"\n\"arena_start\" \"team_CTF_redplayer\"" ) &&
			strstr( academyText, "\"info_player_team\"\n\"team\" \"strogg\"\n\"arena_start\" \"team_CTF_bluespawn\"" ),
		"CTF side or initial and repeat start identity lost" );
	const char vehicles[] =
		"{ classname worldspawn }\n{ classname NPC_Vehicle origin \"1 2 32\" NPC_type swoop NPC_type TaunTaun angle 90 "
		"NPC_targetname swoops npc_targetname playerswoop }\n"
		"{ classname NPC_Droid_ATST origin \"4 5 24\" NPC_targetname walker saberColor alternate }\n"
		"{ classname misc_atst_drivable origin \"7 8 24\" health 1200 "
		"}\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" targetname delayed count 0 }\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" NPC_type xwing }\n"
		"{ classname NPC_Vehicle origin \"2 4 48\" NPC_type swoop targetname old targetname relay "
		"NPC_targetname discarded saberColor riders count 2 count -1 health 450 spawnflags 2048 angle 90 }\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" NPC_type tauntaun targetname scripted deathscript die parm16 text "
		"}\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" targetname dormant spawnscript start }\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" NPC_type tauntaun targetname herd count 3 "
		"noVisTime 200 endFrame 800 NPC_target gone target spent closetarget last }\n"
		"{ classname NPC_Vehicle origin \"5 6 80\" NPC_type X-Wing dropTime 0.1255 }\n"
		"{ classname NPC_Vehicle origin \"6 7 80\" NPC_type YT-1300 }\n"
		"{ classname NPC_Vehicle origin \"20 30 180\" NPC_type swoop spawnflags 4112 }\n";
	idList<unsigned char> vehicleBytes = EntityFixture( vehicles, sizeof( vehicles ) );
	bspView_t			  vehicleBsp;
	entityView_t		  vehicleEntities;
	Check( vehicleBsp.Open( vehicleBytes.Ptr( ), vehicleBytes.Num( ) ) && vehicleEntities.Open( vehicleBsp ),
		   "vehicle entities invalid" );
	mapSettings_t course;
	course.entities		= &vehicleEntities;
	course.academyScene = true;
	testFile_t fixture;
	Check( WriteMap( vehicleBsp, 0, fixture, course, report ) && report.vehicleCount == 8 &&
			   report.deferredVehicles == 4,
		   "Academy mount dispatch" );
	fixture.bytes.Append( 0 );
	const char *textVehicles = reinterpret_cast<const char *>( fixture.bytes.Ptr( ) );
	Check( strstr( textVehicles, "\"q3_spawnflags\" \"4112\"\n\"angle\" \"0\"\n\"spawn_on_start\" \"1\"" ),
		   "Unnamed SAFE/DROPTOFLOOR vehicle must pass through spawn checks" );
	Check( strstr( textVehicles, "\"classname\" \"jk3_vehicle_x-wing\"" ) &&
			   strstr( textVehicles, "\"origin\" \"5 6 56\"" ) && !strstr( textVehicles, "jk3_vehicle_yt-1300" ) &&
			   !strstr( textVehicles, "vehicle_drop_time" ),
		   "Academy campaign fighter dispatch, feet or missing rig" );
	Check( strstr( textVehicles, "\"source_targetname\" \"herd\"\n\"vehicle_no_vis_time\" \"800\"\n"
								 "\"vehicle_death_target\" \"gone\"\n\"vehicle_spawn_target\" \"spent\"\n"
								 "\"vehicle_close_target\" \"last\"\n\"count\" \"3\"" ),
		   "Academy campaign vehicle lost visibility interval or final-use target routing" );
	Check( strstr( textVehicles, "\"classname\" \"vehicle_spawner\"\n\"def_vehicle\" \"jk3_vehicle_swoop\"" ) &&
			   strstr( textVehicles, "\"source_targetname\" \"delayed\"\n\"count\" \"1\"" ) &&
			   strstr( textVehicles, "\"q3_spawnflags\" \"2048\"\n\"angle\" \"90\"\n\"source_targetname\" \"relay\"\n"
									 "\"spawn_actor_alias\" \"riders\"\n\"count\" \"-1\"\n\"veh_armor\" \"450\"\n"
									 "\"origin\" \"2 4 24\"" ) &&
			   !strstr( textVehicles, "\"source_targetname\" \"riders\"" ) &&
			   strstr( textVehicles, "\"def_vehicle\" \"jk3_vehicle_tauntaun\"" ) &&
			   !strstr( textVehicles, "\"source_targetname\" \"scripted\"" ) &&
			   !strstr( textVehicles, "\"source_targetname\" \"dormant\"" ),
		   "Academy vehicle activation lost trigger, actor alias, pose, armor or use count" );
	idList<int> linkedVehicles;
	linkedVehicles.Append( 7 );
	linkedVehicles.Append( 8 );
	course.vehicleCallbacks = &linkedVehicles;
	testFile_t callbacks;
	Check( WriteMap( vehicleBsp, 0, callbacks, course, report ) && report.vehicleCount == 10 &&
			   report.deferredVehicles == 2,
		   "Academy vehicle callback dispatch" );
	callbacks.bytes.Append( 0 );
	const char *linkedText = reinterpret_cast<const char *>( callbacks.bytes.Ptr( ) );
	Check( strstr( linkedText,
				   "\"source_targetname\" \"scripted\"\n"
				   "\"vehicle_death_function\" \"jk3::icarus_vehicle_death_7\"\n\"source_parm16\" \"text\"" ) &&
			   strstr( linkedText, "\"source_targetname\" \"dormant\"\n"
								   "\"vehicle_spawn_function\" \"jk3::icarus_vehicle_spawn_8\"" ) &&
			   !strstr( linkedText, "\"spawn_function\"" ),
		   "Academy callbacks must belong to the spawned vehicle" );
	course.vehicleCallbacks			   = NULL;
	const entityString_t *firstName	   = vehicleEntities.Find( 1, "NPC_targetname" );
	Check( firstName && vehicleEntities.Equal( *firstName, "swoops" ) &&
			   strstr( textVehicles, "\"source_targetname\" \"playerswoop\"" ) &&
			   strstr( textVehicles, "\"source_script_targetname\" \"playerswoop\"" ) &&
			   strstr( textVehicles, "\"source_targetname\" \"alternate\"" ),
		   "spawn lookup and final field assignment lost their separate order" );
	Check( strstr( textVehicles, "jk3_vehicle_tauntaun" ) && strstr( textVehicles, "academy_droid_atst" ) &&
			   strstr( textVehicles, "academy_atst_drivable" ) && strstr( textVehicles, "\"origin\" \"1 2 8\"" ) &&
			   strstr( textVehicles, "\"health\" \"1200\"" ),
		   "Academy vehicle bindings or pose" );
	course.academyScene = false;
	course.jk2Campaign	= true;
	testFile_t legacy;
	Check( WriteMap( vehicleBsp, 0, legacy, course, report ) && report.vehicleCount == 2,
		   "Outcast walker dispatch" );
	legacy.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( legacy.bytes.Ptr( ) ), "\"source_targetname\" \"walker\"" ),
		   "Outcast walker inherited the Academy field alias" );
	course.multiplayerArena = true;
	testFile_t multiplayer;
	Check( WriteMap( vehicleBsp, 0, multiplayer, course, report ) && report.vehicleCount == 0,
		   "SP walker leaked into MP" );
	const char arenaVehicles[] =
		"{ classname worldspawn }\n"
		"{ classname NPC_Vehicle origin \"1 2 32\" NPC_type swoop_mp NPC_targetname pilotless delay 2.5 }\n"
		"{ classname NPC_Vehicle origin \"2 4 48\" NPC_type atst_vehicle targetname walker NPC_target walker "
		"NPC_targetname rear saberColor ignored alliedTeam 2 teamuser 1 delay 10 count -1 team 2 teamowner 1 teamnodmg "
		"1 "
		"showhealth 1 healingclass \"imperial tech\" healingrate 250 healingsound sound/test.wav }\n"
		"{ classname NPC_Vehicle origin \"4 4 48\" NPC_type swoop_mp2 targetname fast NPC_target fast "
		"spawnflags 1 dmg 25000 speed 512 delay 5 count -1 target used closetarget final }\n"
		"{ classname misc_atst_drivable origin \"2 3 48\" }\n"
		"{ classname NPC_Droid_ATST origin \"1 3 48\" }\n"
		"{ classname NPC_spawner NPC_type atst origin \"2 3 48\" }\n"
		"{ classname NPC_Droid_ATST spawnflags 1 origin \"3 3 48\" }\n"
		"{ classname NPC_Vehicle origin \"5 6 80\" NPC_type tie-bomber2 dropTime 0.1255 }\n";
	idList<unsigned char> arenaVehicleBytes = EntityFixture( arenaVehicles, sizeof( arenaVehicles ) );
	bspView_t			  arenaVehicleBsp;
	entityView_t		  arenaVehicleEntities;
	Check( arenaVehicleBsp.Open( arenaVehicleBytes.Ptr( ), arenaVehicleBytes.Num( ) ) &&
			   arenaVehicleEntities.Open( arenaVehicleBsp ),
		   "arena vehicle entities invalid" );
	course.academyScene = true;
	course.jk2Campaign	= false;
	course.entities		= &arenaVehicleEntities;
	course.assetNamespace	 = "jk3";
	course.campaignModelStem = "fixture";
	idList<mapVolumeCue_t> vehicleCues;
	const mapVolumeCue_t   repair = { 2, "snd_healing", "jk3/test_repair" };
	vehicleCues.Append( repair );
	course.volumeCues = &vehicleCues;
	testFile_t arenaVehicleMap;
	Check( WriteMap( arenaVehicleBsp, 0, arenaVehicleMap, course, report ) && report.vehicleCount == 4 &&
			   report.deferredVehicles == 0,
		   "Academy server vehicle dispatch" );
	arenaVehicleMap.bytes.Append( 0 );
	const char *arenaSeats = reinterpret_cast<const char *>( arenaVehicleMap.bytes.Ptr( ) );
	const char *walker		 = strstr( arenaSeats, "jk3_fixture_npc_atst_spawner" );
	const char *secondWalker = walker ? strstr( walker + 1, "jk3_fixture_npc_atst_spawner" ) : NULL;
	Check( secondWalker && !strstr( secondWalker + 1, "jk3_fixture_npc_atst_spawner" ),
		   "Autonomous AT-ST aliases must not capture the vehicle profile" );
	Check( strstr( arenaSeats, "\"def_vehicle\" \"jk3_vehicle_tie-bomber2\"" ) &&
			   strstr( arenaSeats, "\"origin\" \"5 6 56\"" ) && strstr( arenaSeats, "\"vehicle_drop_time\" \"126\"" ),
		   "Arena fighter variant or spawner origin" );
	Check( strstr( arenaSeats, "\"classname\" \"vehicle_spawner\"\n\"def_vehicle\" \"jk3_vehicle_swoop_mp\"" ) &&
			   strstr( arenaSeats,
					   "\"spawn_actor_alias\" \"pilotless\"\n\"spawn_on_start\" \"1\"\n\"vehicle_delay\" \"2000\"" ) &&
			   !strstr( arenaSeats, "\"source_targetname\" \"pilotless\"" ) &&
			   strstr( arenaSeats, "\"vehicle_spawn_target\" \"used\"\n\"vehicle_close_target\" \"final\"" ) &&
			   strstr( arenaSeats,
					   "\"source_targetname\" \"walker\"\n\"spawn_actor_alias\" \"rear\"\n"
					   "\"alliedTeam\" \"1\"\n\"vehicle_delay\" \"10000\"\n\"vehicle_death_target\" \"walker\"" ) &&
			   strstr( arenaSeats, "\"npc_map_team\" \"2\"\n\"teamowner\" \"1\"" ) &&
			   strstr( arenaSeats, "\"healingsound\" \"sound/test.wav\"\n\"healingclass\" \"imperial tech\"\n"
								   "\"healingrate\" \"250\"\n\"snd_healing\" \"jk3/test_repair\"\n\"count\" \"-1\"" ) &&
			   strstr( arenaSeats, "\"vehicle_delay\" \"5000\"\n\"vehicle_death_target\" \"fast\"\n"
								   "\"vehicle_damage\" \"25000\"\n\"vehicle_speed\" \"512\"" ),
		   "Academy arena vehicle activation, team, repair or death metadata" );
	testFile_t json;
	Check( WriteEntityProvenance( json, mapSettings, report ) && report.sourceEntities == 2,
		   "entity provenance export failed" );
	testFile_t repeat;
	Check( WriteEntityProvenance( repeat, mapSettings, report ) && repeat.bytes.Num( ) == json.bytes.Num( ) &&
			   memcmp( repeat.bytes.Ptr( ), json.bytes.Ptr( ), json.bytes.Num( ) ) == 0,
		   "entity provenance nondeterministic" );
	json.bytes.Append( 0 );
	const char *jsonText = reinterpret_cast<const char *>( json.bytes.Ptr( ) );
	Check( strstr( jsonText, "[\"key\",\"first\"],[\"KEY\",\"second\"]" ) != NULL &&
			   strstr( jsonText, "scripts\\\\test\\\\start" ) != NULL &&
			   strstr( jsonText, "line\\u000araw\\u00ff" ) != NULL,
		   "provenance lost ordered pairs or byte encoding" );
	testFile_t shortJson;
	shortJson.quota = 40;
	Check( !WriteEntityProvenance( shortJson, mapSettings, report ) && report.error == MAP_WRITE_ERROR,
		   "short provenance write accepted" );
	mapSettings.geometry.limits.maximumReferences = 1;
	testFile_t limitedJson;
	Check( !WriteEntityProvenance( limitedJson, mapSettings, report ) && report.geometry.error == GEOMETRY_WORK_LIMIT,
		   "provenance work limit ignored" );
	Check( bytes.Num( ) == original.Num( ) && memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0,
		   "entity decoding mutated source bytes" );
	entitySettings_t settings;
	settings.maximumTokenBytes = 2;
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_TOKEN_LIMIT &&
			   entities.Count( ) == 0,
		   "entity token limit ignored or partial records exposed" );
	settings				 = entitySettings_t( );
	settings.maximumEntities = 1;
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_RECORD_LIMIT,
		   "entity count limit ignored" );
	settings					   = entitySettings_t( );
	settings.maximumPairsPerEntity = 2;
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_RECORD_LIMIT,
		   "entity pair limit ignored" );
	settings					= entitySettings_t( );
	settings.limits.memoryLimit = size_t( bytes.Num( ) );
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_MEMORY_LIMIT,
		   "entity memory limit ignored" );
	Check( entities.Diagnostic( ).offset == 0 && entities.Diagnostic( ).entity == 0,
		   "early entity failure kept a previous source position" );
	settings						  = entitySettings_t( );
	settings.limits.maximumReferences = sizeof( text );
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_WORK_LIMIT &&
			   entities.Count( ) == 0,
		   "second-pass work limit ignored" );
	settings				  = entitySettings_t( );
	int remaining			  = 0;
	settings.limits.cancelled = Cancel;
	settings.limits.context	  = &remaining;
	Check( !entities.Open( bsp, settings ) && entities.Diagnostic( ).error == ENTITIES_CANCELLED,
		   "entity cancellation ignored" );
	const char *invalid[] = { "{ \"key\" }", "{ \"key\" \"unterminated }", "{ } /* unclosed", "{ { } }",
							  "{ \"\" \"value\" }" };
	for ( int i = 0; i < 5; ++i ) {
		bytes = EntityFixture( invalid[ i ], int( strlen( invalid[ i ] ) ) + 1 );
		Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && !entities.Open( bsp ) &&
				   entities.Diagnostic( ).error == ENTITIES_BAD_SYNTAX && entities.Count( ) == 0,
			   "malformed entity accepted" );
	}
	const char padding[] = "{ }\0hidden";
	bytes				 = EntityFixture( padding, sizeof( padding ) );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && !entities.Open( bsp ) &&
			   entities.Diagnostic( ).error == ENTITIES_BAD_PADDING,
		   "hidden entity payload accepted" );
	const char numbers[] = "{ \"origin\" \"1 2 junk\" \"angle\" \"1e999\" \"hex\" \"0x1\" }";
	bytes				 = EntityFixture( numbers, sizeof( numbers ) );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) &&
			   !entities.Vector( 0, "origin", origin, found ) && !entities.Scalar( 0, "angle", angle, found ) &&
			   !entities.Scalar( 0, "hex", angle, found ),
		   "malformed/nonfinite entity numbers accepted" );
}

static void TestCampaignLocation( ) {
	for ( int multi = 0; multi < 2; ++multi ) {
		fixture_t	   fixture;
		const int	   sideCount = multi ? 13 : 6;
		unsigned char *planes	 = fixture.Allocate( LUMP_PLANES, sideCount * 16 );
		unsigned char *sides	 = fixture.Allocate( LUMP_BRUSH_SIDES, sideCount * 12 );
		for ( int i = 0; i < sideCount; ++i ) {
			const int side = i >= 7 ? i - 7 : i;
			if ( i == 6 ) {
				PutFloat( planes + i * 16, -0.6f );
				PutFloat( planes + i * 16 + 4, 0.8f );
			} else {
				PutFloat( planes + i * 16 + ( side / 2 ) * 4, side & 1 ? 1.0f : -1.0f );
			}
			PutFloat( planes + i * 16 + 12, 16.0f );
			PutInt( sides + i * 12, i );
			PutInt( sides + i * 12 + 8, -1 );
		}
		unsigned char *brushes = fixture.Allocate( LUMP_BRUSHES, ( 1 + multi ) * 12 );
		PutInt( brushes + 4, multi ? 7 : 6 );
		if ( multi ) {
			PutInt( brushes + 12, 7 );
			PutInt( brushes + 16, 6 );
		}
		unsigned char *models = fixture.Allocate( LUMP_MODELS, 2 * 40 );
		PutInt( models + 28, 1 );
		PutInt( models + 40 + 36, 1 + multi );
		const idList<unsigned char> bytes = fixture.Build( );
		bspView_t					bsp;
		Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "location fixture source rejected" );
		mapScriptRunner_t marker = { };
		marker.sourceEntity		 = 3;
		marker.locationModel	 = 1;
		marker.origin[ 0 ]		 = 10;
		memcpy( marker.locationName, "here", sizeof( "here" ) );
		mapSettings_t settings;
		settings.jk2Campaign	   = true;
		settings.scriptRunners	   = &marker;
		settings.scriptRunnerCount = 1;
		testFile_t	output;
		mapReport_t report;
		Check( WriteMap( bsp, 0, output, settings, report ), "location export" );
		output.bytes.Append( 0 );
		const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( strstr( map, "\"location\" \"here\"" ) &&
				   ( multi ? strstr( map, "\"location_brushes\" \"2\"" ) && strstr( map, "\"location_0_plane_0\"" ) &&
								 strstr( map, "\"location_1_planes\" \"0\"" )
						   : strstr( map, "\"location_min\" \"-6 " ) && !strstr( map, "\"location_brushes\"" ) ),
			   "lost campaign location shape" );
	}
}

static void TestNavigationObstacle( ) {
	fixture_t fixture;
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 68, raven::CONTENTS_BOTCLIP );
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 6 * 16 );
	unsigned char *sides  = fixture.Allocate( LUMP_BRUSH_SIDES, 6 * 12 );
	for ( int i = 0; i < 6; ++i ) {
		PutFloat( planes + i * 16 + ( i / 2 ) * 4, ( i & 1 ) != 0 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, 16.0f );
		PutInt( sides + i * 12, i );
		PutInt( sides + i * 12 + 8, -1 );
	}
	PutInt( fixture.Allocate( LUMP_BRUSHES, 12 ) + 4, 6 );
	unsigned char *models = fixture.Allocate( LUMP_MODELS, 3 * 40 );
	PutInt( models + 28, 1 );
	PutInt( models + 40 + 36, 1 );
	PutInt( models + 80 + 28, 1 );
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "navigation obstacle fixture source rejected" );
	mapScriptRunner_t runner	   = { };
	runner.sourceEntity			   = 48;
	runner.navigationObstacleModel = 1;
	memcpy( runner.targetName, "block_jan", sizeof( "block_jan" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "navigation obstacle export failed" );
	output.bytes.Append( 0 );
	const char *map		 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *obstacle = strstr( map, "\"classname\" \"func_aas_obstacle\"\n\"name\" \"q3_navigation_obstacle_48\"" );
	Check( obstacle != NULL && strstr( obstacle, "\"start_on\" \"0\"\n\"source_targetname\" \"block_jan\"" ) != NULL &&
			   strstr( obstacle, "\"textures/editor/aasobstacle\"" ) != NULL,
		   "navigation obstacle lost its source alias, inactive state or routing material" );

	mapScriptRunner_t hallSupports[ 2 ] = { };
	hallSupports[ 0 ].sourceEntity		= 1;
	hallSupports[ 0 ].usableModel		= 1;
	hallSupports[ 0 ].breakable			= true;
	memcpy( hallSupports[ 0 ].targetName, "walkway2", sizeof( "walkway2" ) );
	hallSupports[ 1 ].sourceEntity = 1772;
	hallSupports[ 1 ].usableModel  = 2;
	hallSupports[ 1 ].breakable	   = true;
	memcpy( hallSupports[ 1 ].targetName, "bhall_brake", sizeof( "bhall_brake" ) );
	settings.campaignModelStem = "fixture";
	settings.scriptRunners	   = hallSupports;
	settings.scriptRunnerCount = 2;
	testFile_t hallOutput;
	Check( WriteMap( bsp, 0, hallOutput, settings, report ), "hall collapse support export failed" );
	hallOutput.bytes.Append( 0 );
	const char *hallMap = reinterpret_cast<const char *>( hallOutput.bytes.Ptr( ) );
	const char *walkway = strstr( hallMap, "\"name\" \"q3_breakable_1\"\n" );
	const char *skin	= strstr( hallMap, "\"name\" \"q3_breakable_1772\"\n" );
	Check( walkway != NULL && skin != NULL && walkway < skin &&
			   strstr( walkway, "\"clipmodel\" \"q3_usable_clip_1\"" ) != NULL &&
			   strstr( walkway, "\"solid\" \"1\"\n\"breakable\" \"1\"\n\"health\" \"0\"" ) != NULL &&
			   strstr( walkway, "\"bmodel\" \"1\"" ) != NULL && strstr( walkway, "\"bmodel\" \"1\"" ) < skin &&
			   strstr( walkway, "\"source_targetname\" \"walkway2\"" ) != NULL &&
			   strstr( skin, "\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"KeepContents\" \"1\"\n"
							 "\"breakable\" \"1\"\n\"health\" \"0\"" ) != NULL &&
			   strstr( skin, "\"source_targetname\" \"bhall_brake\"" ) != NULL &&
			   strstr( skin, "q3_usable_clip_1772" ) == NULL && strstr( walkway, "breakable_splash" ) == NULL,
		   "hall collapse support aliases, activation-only health or independent collision changed" );
	hallSupports[ 1 ].breakableHealth = 1;
	testFile_t invalidHallOutput;
	Check( !WriteMap( bsp, 0, invalidHallOutput, settings, report ) && report.error == MAP_BAD_INPUT,
		   "generic damageable brush without collision was accepted" );
	settings.scriptRunnerCount = 1;
	mapScriptRunner_t glass	   = hallSupports[ 0 ];
	glass.breakableGlass	   = true;
	glass.breakableHealth	   = 1;
	settings.scriptRunners	   = &glass;
	testFile_t glassOutput;
	Check( WriteMap( bsp, 0, glassOutput, settings, report ), "breakable glass export failed" );
	glassOutput.bytes.Append( 0 );
	const char *glassMap = reinterpret_cast<const char *>( glassOutput.bytes.Ptr( ) );
	Check( strstr( glassMap, "\"breakable_glass\" \"1\"" ) != NULL,
		   "Jedi landing probe lost the breakable glass flag" );
	Check( strstr( glassMap, "\"fx_break\" \"effects/ambient/glass_shatter.fx\"" ) != NULL &&
			   strstr( glassMap, "\"fx_break\" \"effects/explosions/surface/medium.fx\"" ) == NULL,
		   "breakable glass lost its separate visual shatter effect" );
	Check( strstr( glassMap, "\"classname\" \"glass_pane\"" ), "missing glass owner" );
	{
		static const char panes[]  = "{ classname worldspawn }\n{ classname func_glass maxshards 8 spawnflags 65 }\n";
		idList<unsigned char> data = EntityFixture( panes, sizeof( panes ) );
		bspView_t			  source;
		entityView_t		  entities;
		Check( source.Open( data.Ptr( ), data.Num( ) ) && entities.Open( source ), "glass source" );
		mapSettings_t arena	   = settings;
		arena.academyScene	   = true;
		arena.multiplayerArena = true;
		arena.entities		   = &entities;
		glass.playerUseBrush   = true;
		testFile_t panel;
		Check( WriteMap( bsp, 0, panel, arena, report ), "arena glass export" );
		panel.bytes.Append( 0 );
		const char *result = reinterpret_cast<const char *>( panel.bytes.Ptr( ) );
		Check( strstr( result, "\"maxshards\" \"8\"" ) && strstr( result, "\"player_use_brush\" \"1\"" ) &&
				   strstr( result, "\"q3_spawnflags\" \"65\"" ),
			   "arena glass lost shard, use or invincibility keys" );
		mapScriptRunner_t mine = { };
		mine.sourceEntity	   = 1;
		mine.tripMine		   = true;
		mine.tripMineFlags	   = 4;
		mine.placedAngles[ 0 ] = 20;
		arena.multiplayerArena = false;
		arena.scriptRunners	   = &mine;
		testFile_t trap;
		Check( WriteMap( bsp, 0, trap, arena, report ), "Academy mine export" );
		trap.bytes.Append( 0 );
		const char *placed = reinterpret_cast<const char *>( trap.bytes.Ptr( ) );
		Check( strstr( placed, "\"classname\" \"academy_tripmine\"" ) &&
				   strstr( placed, "\"source_spawnflags\" \"4\"" ) &&
				   strstr( placed, "\"tripmine_angles\" \"20 0 0\"" ),
			   "Academy mine lost its profile, flags or pitch" );
	}

	mapScriptRunner_t nondrawFloor = { };
	nondrawFloor.sourceEntity	   = 1785;
	nondrawFloor.breakable		   = true;
	nondrawFloor.noDrawBreakable   = true;
	memcpy( nondrawFloor.targetName, "hall_floor1", sizeof( "hall_floor1" ) );
	settings.scriptRunners = &nondrawFloor;
	testFile_t nondrawOutput;
	Check( WriteMap( bsp, 0, nondrawOutput, settings, report ), "nondraw floor receiver export failed" );
	nondrawOutput.bytes.Append( 0 );
	const char *nondraw	 = reinterpret_cast<const char *>( nondrawOutput.bytes.Ptr( ) );
	const char *receiver = strstr( nondraw, "\"classname\" \"breakable\"\n\"name\" \"q3_breakable_1785\"" );
	Check( receiver != NULL && strstr( receiver, "\"source_targetname\" \"hall_floor1\"" ) != NULL &&
			   strstr( receiver, "\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"KeepContents\" \"1\"" ) != NULL &&
			   strstr( receiver, "\"health\" \"0\"" ) != NULL && strstr( receiver, "\"model\"" ) == NULL &&
			   strstr( receiver, "\"clipmodel\"" ) == NULL,
		   "nondraw floor acquired native solid or visible geometry" );
	nondrawFloor.breakableHealth = 1;
	testFile_t invalidNondraw;
	Check( !WriteMap( bsp, 0, invalidNondraw, settings, report ) && report.error == MAP_BAD_INPUT,
		   "nondraw activation receiver accepted nonzero health" );

	mapScriptRunner_t pipeClip	  = { };
	pipeClip.sourceEntity		  = 13;
	pipeClip.toggleActorClipModel = 1;
	pipeClip.inactive			  = true;
	memcpy( pipeClip.targetName, "broken_pipes", sizeof( "broken_pipes" ) );
	settings.scriptRunners	   = &pipeClip;
	settings.scriptRunnerCount = 1;
	testFile_t pipeOutput;
	Check( WriteMap( bsp, 0, pipeOutput, settings, report ), "pipe actor-clip export failed" );
	pipeOutput.bytes.Append( 0 );
	const char *pipeMap = reinterpret_cast<const char *>( pipeOutput.bytes.Ptr( ) );
	const char *pipe	= strstr( pipeMap, "\"classname\" \"func_static\"\n\"name\" \"q3_usable_13\"\n"
										   "\"model\" \"q3_usable_13\"\n\"q3_source_entity\" \"13\"\n" );
	Check( pipe != NULL &&
			   strstr( pipe, "\"source_targetname\" \"broken_pipes\"\n\"solid\" \"0\"\n"
							 "\"toggle_actor_clip\" \"1\"\n\"hide\" \"1\"" ) != NULL &&
			   strstr( pipe, "/filtered_3\"" ) != NULL && strstr( pipe, "/opaque\"" ) == NULL,
		   "broken pipes support lost source alias, start-off state or actor-only contents" );
	pipeClip.toggleActorClipModel = 2;
	testFile_t invalidPipe;
	Check( !WriteMap( bsp, 0, invalidPipe, settings, report ) && report.error == MAP_BAD_INPUT,
		   "actor clip writer accepted a draw surface without a clip brush" );

	mapScriptRunner_t aimProp = { };
	aimProp.sourceEntity	  = 138;
	aimProp.aimPropModel	  = 1;
	aimProp.origin[ 0 ]		  = 344.0f;
	aimProp.origin[ 1 ]		  = -480.0f;
	aimProp.origin[ 2 ]		  = 92.0f;
	memcpy( aimProp.targetName, "aim_at_door", sizeof( "aim_at_door" ) );
	settings.scriptRunners = &aimProp;
	testFile_t aimOutput;
	Check( WriteMap( bsp, 0, aimOutput, settings, report ), "door aim marker export failed" );
	aimOutput.bytes.Append( 0 );
	const char *aimMap = reinterpret_cast<const char *>( aimOutput.bytes.Ptr( ) );
	Check( strstr( aimMap, "\"classname\" \"info_map_marker\"\n\"name\" \"q3_aim_prop_138\"" ) != NULL &&
			   strstr( aimMap, "\"source_targetname\" \"aim_at_door\"\n\"hide\" \"1\"\n\"solid\" \"0\"" ) != NULL &&
			   strstr( aimMap, "\"origin\" \"344 -480 92\"" ) != NULL,
		   "door aim marker lost its invisible non-solid alias or authored origin" );
}

static void TestCoreShieldBevels( ) {
	fixture_t	   fixture;
	unsigned char *shaders = fixture.Allocate( LUMP_SHADERS, 2 * 72 );
	memcpy( shaders, "textures/test/shield", sizeof( "textures/test/shield" ) );
	memcpy( shaders + 72, "noshader", sizeof( "noshader" ) );
	PutInt( shaders + 68, raven::CONTENTS_SOLID );
	PutInt( shaders + 72 + 68, raven::CONTENTS_SOLID );
	const float constraints[ 11 ][ 4 ] = {
		{ -1, 0, 0, 16 },			{ 1, 0, 0, 16 },
		{ 0, -1, 0, 16 },			{ 0, 1, 0, 16 },
		{ 0, 0, -1, 16 },			{ 0, 0, 1, 16 },
		{ 0, 0.8f, 0.6f, 12 },		{ -0.8f, 0, 0.6f, 12 },
		{ 0.8f, 0, 0.6f, 12 },		{ -0.8f, 0, 0.6f, 12.001f },
		{ 0, 0.8f, 0.6f, 12.001f },
	};
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 11 * 16 );
	unsigned char *sides  = fixture.Allocate( LUMP_BRUSH_SIDES, 11 * 12 );
	for ( int i = 0; i < 11; ++i ) {
		for ( int component = 0; component < 4; ++component ) {
			PutFloat( planes + i * 16 + component * 4, constraints[ i ][ component ] );
		}
		PutInt( sides + i * 12, i );
		PutInt( sides + i * 12 + 4, i >= 9 ? 1 : 0 );
		PutInt( sides + i * 12 + 8, i >= 6 && i < 9 ? 0 : -1 );
	}
	PutInt( fixture.Allocate( LUMP_BRUSHES, 12 ) + 4, 11 );
	unsigned char *models = fixture.Allocate( LUMP_MODELS, 2 * 40 );
	PutInt( models + 28, 1 );
	for ( int axis = 0; axis < 3; ++axis ) {
		PutFloat( models + 40 + axis * 4, -16 );
		PutFloat( models + 40 + ( axis + 3 ) * 4, 16 );
	}
	PutInt( models + 40 + 28, 1 );
	PutInt( models + 40 + 36, 1 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "core shield fixture rejected" );
	mapScriptRunner_t shield = { };
	shield.sourceEntity		 = 310;
	shield.usableModel		 = 1;
	memcpy( shield.targetName, "core_control_shield", sizeof( "core_control_shield" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.campaignModelStem = "fixture";
	settings.scriptRunners	   = &shield;
	settings.scriptRunnerCount = 1;
	mapReport_t report;
	testFile_t	ordinary;
	Check( WriteMap( bsp, 0, ordinary, settings, report ), "ordinary brush export failed" );
	ordinary.bytes.Append( 0 );
	const char *ordinaryMap = reinterpret_cast<const char *>( ordinary.bytes.Ptr( ) );
	Check( strstr( ordinaryMap, "-12.001" ) != NULL, "ordinary brush lost its authored compiler bevels" );
	shield.canonicalCoreShield = true;
	testFile_t corrected;
	Check( WriteMap( bsp, 0, corrected, settings, report ), "core shield dedup export failed" );
	corrected.bytes.Append( 0 );
	const char *correctedMap = reinterpret_cast<const char *>( corrected.bytes.Ptr( ) );
	Check( strstr( correctedMap, "-12.001" ) == NULL &&
			   strstr( correctedMap, "( 0 0.800000012 0.600000024 -12 )" ) != NULL &&
			   strstr( correctedMap, "( -0.800000012 0 0.600000024 -12 )" ) != NULL,
		   "canonical shield failed to keep its visible face representatives" );
	PutFloat( planes + 10 * 16 + 4, -0.8f );
	PutFloat( planes + 10 * 16 + 8, -0.6f );
	PutFloat( planes + 10 * 16 + 12, -12.001f );
	bytes = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "reversed bevel fixture rejected before writing" );
	testFile_t reversed;
	Check( !WriteMap( bsp, 0, reversed, settings, report ) && report.error == MAP_BAD_INPUT,
		   "canonical shield accepted an oppositely oriented constraint" );
}

#include "src/tools/q3converter/Q3Speaker.h"
#include "Q3VolumeTest.inl"

static void TestRunnerLight( ) {
	char text[ 384 ];
	WriteLightEndpoint( text, 120, 120, NULL );
	Check( !strcmp( text, "size { point 120,120,120 } tint { point 1,1,1 } " ), "vehicle light initial radius" );
	WriteLightEndpoint( text, 10, 10, NULL );
	Check( !strcmp( text, "size { point 10,10,10 } tint { point 1,1,1 } " ),
		   "vehicle light used the sprite alpha fade as a tint endpoint" );
	const float tint[] = { 1, 0, 0, 0, 1, 0 };
	WriteLightEndpoint( text, 8, 24, tint );
	Check( !strcmp( text, "size { line 8,8,8,24,24,24 } tint { line 1,0,0,0,1,0 } " ),
		   "runner light lost its spherical radius or tint range" );
}

static void TestBaseCoolantHurt( ) {
	fixture_t	   fixture;
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 12 * 16 );
	unsigned char *sides  = fixture.Allocate( LUMP_BRUSH_SIDES, 12 * 12 );
	for ( int i = 0; i < 12; ++i ) {
		const int axis = ( i % 6 ) / 2;
		PutFloat( planes + i * 16 + axis * 4, ( i & 1 ) != 0 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, i < 6 ? 16.0f : 48.0f );
		PutInt( sides + i * 12, i );
		PutInt( sides + i * 12 + 8, -1 );
	}
	unsigned char *brushes = fixture.Allocate( LUMP_BRUSHES, 2 * 12 );
	PutInt( brushes + 4, 6 );
	PutInt( brushes + 12, 6 );
	PutInt( brushes + 16, 6 );
	unsigned char *models = fixture.Allocate( LUMP_MODELS, 3 * 40 );
	PutInt( models + 28, 1 );
	PutInt( models + 40 + 36, 1 );
	PutInt( models + 80 + 32, 1 );
	PutInt( models + 80 + 36, 1 );
	TestMapVolumes( fixture );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "Base coolant fixture source rejected" );
	mapSettings_t settings;
	settings.jk2Campaign = true;
	mapReport_t report;
	bspModel_t skyWorld;
	Check( bsp.ReadModel( 0, skyWorld ), "read sky world bounds" );
	surfaceMesh_t sky;
	sky.valid		  = true;
	sky.sourceSurface = 17;
	sky.vertices.SetNum( 3 );
	for ( int vertex = 0; vertex < 3; ++vertex ) {
		sky.vertices[ vertex ]			   = meshVertex_t( );
		sky.vertices[ vertex ].normal[ 2 ] = -1;
		sky.indices.Append( vertex );
	}
	sky.vertices[ 1 ].xyz[ 0 ] = 64;
	sky.vertices[ 2 ].xyz[ 1 ] = 64;
	const float skyRgb[ 3 ]	   = { 1, 0.5f, 0.25f };
	sunLight_t	parallel[ 2 ]  = { };
	uint64_t	skyWork		   = 64;
	Check( BuildSkySurfaceFill( sky, skyWorld, 510, skyRgb, settings.geometry.limits, skyWork, parallel[ 1 ] ) &&
			   parallel[ 1 ].direction[ 2 ] == 1 && parallel[ 1 ].color[ 0 ] == 1 && parallel[ 1 ].color[ 1 ] == 0.5f &&
			   skyWork == 61,
		   "sky fill lost facing, color or work budget" );
	sunLight_t duplicate	   = parallel[ 1 ];
	duplicate.sourceSkySurface = 18;
	Check( SameSkySurfaceFill( parallel[ 1 ], duplicate ), "coplanar duplicate sky fill was retained" );
	duplicate.color[ 1 ] = 1;
	Check( !SameSkySurfaceFill( parallel[ 1 ], duplicate ), "distinct sky fill color was merged" );
	parallel[ 0 ]				   = parallel[ 1 ];
	parallel[ 0 ].sourceSkySurface = -1;
	Check( !SameSkySurfaceFill( parallel[ 0 ], parallel[ 1 ] ), "authored sun must remain separate from sky fill" );
	mapSettings_t skySettings  = settings;
	skySettings.materialPrefix	   = "textures/jk2/sky_fixture";
	skySettings.surfaceLightPrefix = "lights/jk2/sky_fixture";
	skySettings.suns		   = parallel;
	skySettings.sunCount	   = 2;
	testFile_t skyMap;
	testFile_t skyMaterial;
	Check( WriteMap( bsp, 0, skyMap, skySettings, report ) &&
			   WriteCollisionMaterials( skyMaterial, skySettings, report ),
		   "write separate sky fill and sun entities and materials" );
	skyMap.bytes.Append( 0 );
	skyMaterial.bytes.Append( 0 );
	const char *skyEntities = reinterpret_cast<const char *>( skyMap.bytes.Ptr( ) );
	const char *skyDecl		= reinterpret_cast<const char *>( skyMaterial.bytes.Ptr( ) );
	Check( strstr( skyEntities,
				   "\"name\" \"q3_sun_0\"\n\"parallel\" \"1\"\n\"texture\" \"textures/jk2/sky_fixture/sun\"" ) !=
				   NULL &&
			   strstr( skyEntities, "\"name\" \"q3_sky_fill_17\"\n\"parallel\" \"1\"\n"
									"\"texture\" \"lights/jk2/sky_fixture/surface_light_sky\"" ) != NULL &&
			   strstr( skyDecl, "lights/jk2/sky_fixture/surface_light_sky\n{\nlightFalloffImage _white" ) != NULL,
		   "parallel sky fill changed the sun contract or lost its surface-light filter identity" );
	skyWork = 2;
	Check( !BuildSkySurfaceFill( sky, skyWorld, 510, skyRgb, settings.geometry.limits, skyWork, duplicate ),
		   "sky fill accepted insufficient work budget" );

	mapScriptRunner_t mover		= { };
	mover.sourceEntity			= 296;
	mover.scriptedMover			= true;
	mover.usableModel			= 1;
	mover.origin[ 0 ]			= 5288;
	mover.origin[ 1 ]			= 576;
	mover.origin[ 2 ]			= -648;
	mover.doorSoundSet			= true;
	mover.doorDamage			= 25;
	memcpy( mover.doorSounds[ 0 ], "sound/fixture/start", sizeof( "sound/fixture/start" ) );
	memcpy( mover.doorSounds[ 1 ], "sound/fixture/loop", sizeof( "sound/fixture/loop" ) );
	memcpy( mover.doorSounds[ 2 ], "sound/fixture/stop", sizeof( "sound/fixture/stop" ) );
	mapSurfaceLight_t light		= { };
	light.sourceSurface			= 13414;
	light.origin[ 0 ]			= -12;
	light.origin[ 1 ]			= -56;
	light.projector.origin[ 0 ] = -12;
	light.projector.origin[ 1 ] = -56;
	light.projector.origin[ 2 ] = -100;
	light.projector.target[ 2 ] = 101;
	light.color[ 0 ]			= 0.5f;
	Check( PlaceBoundSurfaceLight( light, mover.sourceEntity, mover.origin ) && light.origin[ 0 ] == 5276 &&
			   light.origin[ 1 ] == 520 && light.origin[ 2 ] == -648 && light.projector.origin[ 2 ] == -748 &&
			   light.projector.target[ 2 ] == 101 && light.color[ 0 ] == 0.5f &&
			   !PlaceBoundSurfaceLight( light, mover.sourceEntity, mover.origin ),
		   "moving emitter lost its local apex offset, target or color" );
	settings.campaignModelStem	= "fixture";
	settings.scriptRunners		= &mover;
	settings.scriptRunnerCount	= 1;
	settings.surfaceLightPrefix = "lights/jk2/fixture";
	settings.surfaceLights		= &light;
	settings.surfaceLightCount	= 1;
	testFile_t boundOutput;
	Check( WriteMap( bsp, 0, boundOutput, settings, report ), "bound surface projector export failed" );
	boundOutput.bytes.Append( 0 );
	const char *boundMap = reinterpret_cast<const char *>( boundOutput.bytes.Ptr( ) );
	Check( strstr( boundMap, "\"damage\" \"25\"\n\"def_crush\" \"damage_tower_crush\"" ) != NULL,
		   "scripted tower mover lost its authored crush damage" );
	Check( strstr( boundMap, "\"snd_move_start\" \"sound/fixture/start\"\n"
							 "\"snd_move\" \"sound/fixture/loop\"\n\"snd_stopped\" \"sound/fixture/stop\"" ) != NULL,
		   "scripted mover lost its start, loop or stop sound" );
	Check( strstr( boundMap, "\"name\" \"q3_surface_light_13414\"" ) != NULL &&
			   strstr( boundMap, "\"bind\" \"q3_mover_296\"\n\"noPrelight\" \"1\"" ) != NULL &&
			   strstr( boundMap, "\"origin\" \"5276 520 -648\"\n\"light_origin\" \"5276 520 -748\"" ) != NULL &&
			   strstr( boundMap, "\"classname\" \"func_mover\"\n\"name\" \"q3_mover_296\"" ) != NULL,
		   "bound projector lost its native mover, noPrelight policy or source identity" );
	testFile_t	surfaceOnly;
	const char *surfaceBegin = strstr( boundMap, "{\n\"classname\" \"light\"\n\"name\" \"q3_surface_light_13414\"\n" );
	const char *surfaceEnd	 = surfaceBegin != NULL ? strstr( surfaceBegin, "}\n" ) : NULL;
	Check( WriteSurfaceMapLights( surfaceOnly, settings, report ) && surfaceEnd != NULL &&
			   surfaceEnd + 2 - surfaceBegin == surfaceOnly.bytes.Num( ) &&
			   memcmp( surfaceBegin, surfaceOnly.bytes.Ptr( ), surfaceOnly.bytes.Num( ) ) == 0,
		   "standalone bound projector bytes differ from full map" );
	// Two instances of one inline source model need distinct names and ramps.
	mapScriptRunner_t emitters[ 2 ]	 = { mover, mover };
	emitters[ 0 ].sourceEntity		 = 12;
	emitters[ 1 ].sourceEntity		 = 13;
	emitters[ 0 ].origin[ 0 ]		 = 20;
	emitters[ 1 ].origin[ 0 ]		 = 40;
	mapSurfaceLight_t instances[ 2 ] = { };
	for ( int i = 0; i < 2; ++i ) {
		instances[ i ].sourceSurface		 = 14;
		instances[ i ].scopedToOwner		 = true;
		instances[ i ].origin[ 0 ]			 = 2;
		instances[ i ].projector.origin[ 0 ] = -4;
		Check( PlaceBoundSurfaceLight( instances[ i ], emitters[ i ].sourceEntity, emitters[ i ].origin ),
			   "place repeated inline emitter" );
	}
	mapSettings_t instanceSettings	   = settings;
	instanceSettings.scriptRunners	   = emitters;
	instanceSettings.scriptRunnerCount = 2;
	instanceSettings.surfaceLights	   = instances;
	instanceSettings.surfaceLightCount = 2;
	testFile_t instanceEntities;
	testFile_t instanceMaterials;
	Check( WriteSurfaceMapLights( instanceEntities, instanceSettings, report ) &&
			   WriteSurfaceLightMaterials( instanceMaterials, instanceSettings, report ),
		   "serialize repeated inline emitter entities and material declarations" );
	instanceEntities.bytes.Append( 0 );
	instanceMaterials.bytes.Append( 0 );
	const char *instanceMap	 = reinterpret_cast<const char *>( instanceEntities.bytes.Ptr( ) );
	const char *instanceDecl = reinterpret_cast<const char *>( instanceMaterials.bytes.Ptr( ) );
	Check( strstr( instanceMap, "\"name\" \"q3_surface_light_14_owner_12\"" ) != NULL &&
			   strstr( instanceMap, "\"name\" \"q3_surface_light_14_owner_13\"" ) != NULL &&
			   strstr( instanceMap, "\"bind\" \"q3_mover_12\"\n\"noPrelight\" \"1\"\n\"origin\" \"22 576 -648\"" ) !=
				   NULL &&
			   strstr( instanceMap, "\"bind\" \"q3_mover_13\"\n\"noPrelight\" \"1\"\n\"origin\" \"42 576 -648\"" ) !=
				   NULL &&
			   strstr( instanceDecl, "surface_light_14_owner_12_xy.tga" ) != NULL &&
			   strstr( instanceDecl, "surface_light_14_owner_13_z.tga" ) != NULL,
		   "repeated emitter instance lost identity, bind, position or attenuation" );
	mapSurfaceLight_t rampPair[ 2 ]		 = { light, light };
	rampPair[ 1 ].sourceSurface			 = 13420;
	mapSettings_t refreshedSettings		 = settings;
	refreshedSettings.surfaceLightPrefix = "lights/jk2/refresh_fixture";
	refreshedSettings.surfaceLights		 = rampPair;
	refreshedSettings.surfaceLightCount	 = 2;
	testFile_t refreshedLights;
	Check( WriteSurfaceMapLights( refreshedLights, refreshedSettings, report ),
		   "surface refresh could not write both mover-bound emitters" );
	refreshedLights.bytes.Append( 0 );
	const char *refreshedMap = reinterpret_cast<const char *>( refreshedLights.bytes.Ptr( ) );
	const char *secondLight	 = strstr( refreshedMap, "\"name\" \"q3_surface_light_13420\"" );
	const char *binding		 = "\"bind\" \"q3_mover_296\"\n\"noPrelight\" \"1\"";
	const char *firstBinding = strstr( refreshedMap, binding );
	Check( secondLight != NULL && firstBinding != NULL && firstBinding < secondLight &&
			   strstr( secondLight, binding ) != NULL &&
			   strstr( refreshedMap, "lights/jk2/refresh_fixture/surface_light_13414" ) != NULL &&
			   strstr( secondLight, "lights/jk2/refresh_fixture/surface_light_13420" ) != NULL,
		   "surface refresh lost the ordered pair, binding or namespaced materials" );
	refreshedSettings.scriptRunnerCount = 0;
	testFile_t orphanedLights;
	Check( !WriteSurfaceMapLights( orphanedLights, refreshedSettings, report ),
		   "surface refresh accepted mover-bound projectors without a mover" );
	testFile_t	 fullMaterials;
	testFile_t	 surfaceMaterials;
	const char	*expectedMaterial = "lights/jk2/fixture/surface_light_13414\n{\nzeroclamp\nlightFalloffImage "
									"lights/jk2/fixture/surface_light_13414_z.tga\n{\nmap "
									"lights/jk2/fixture/surface_light_13414_xy.tga\nzeroclamp\ncolored\n}\n}\n";
	const size_t expectedSize	  = strlen( expectedMaterial );
	Check( WriteCollisionMaterials( fullMaterials, settings, report ) &&
			   WriteSurfaceLightMaterials( surfaceMaterials, settings, report ) &&
			   size_t( surfaceMaterials.bytes.Num( ) ) == expectedSize && report.bytesWritten == expectedSize &&
			   size_t( fullMaterials.bytes.Num( ) ) > expectedSize &&
			   memcmp( surfaceMaterials.bytes.Ptr( ), expectedMaterial, expectedSize ) == 0 &&
			   memcmp( surfaceMaterials.bytes.Ptr( ), fullMaterials.bytes.Ptr( ), expectedSize ) == 0,
		   "standalone surface-light material differs from full map or loses its ramp paths" );
	mapSettings_t provisionalSettings		 = settings;
	provisionalSettings.skipProvisionalRamps = true;
	testFile_t	provisionalMap;
	testFile_t	provisionalMaterial;
	testFile_t	provisionalFullMaterials;
	const char *expectedProvisional = "lights/jk2/fixture/surface_light_13414\n{\n"
									  "description \"JKX provisional surface projector\"\nzeroclamp\n"
									  "lightFalloffImage _white\n{\nmap _white\nzeroclamp\ncolored\n}\n}\n";
	const int	provisionalSize		= int( strlen( expectedProvisional ) );
	const int	sharedMaterialBytes = fullMaterials.bytes.Num( ) - int( expectedSize );
	Check( WriteMap( bsp, 0, provisionalMap, provisionalSettings, report ) &&
			   WriteSurfaceLightMaterials( provisionalMaterial, provisionalSettings, report ) &&
			   WriteCollisionMaterials( provisionalFullMaterials, provisionalSettings, report ) &&
			   provisionalMap.bytes.Num( ) + 1 == boundOutput.bytes.Num( ) &&
			   memcmp( provisionalMap.bytes.Ptr( ), boundOutput.bytes.Ptr( ), provisionalMap.bytes.Num( ) ) == 0 &&
			   provisionalMaterial.bytes.Num( ) == provisionalSize &&
			   memcmp( provisionalMaterial.bytes.Ptr( ), expectedProvisional, provisionalSize ) == 0 &&
			   provisionalFullMaterials.bytes.Num( ) == provisionalSize + sharedMaterialBytes &&
			   memcmp( provisionalFullMaterials.bytes.Ptr( ) + provisionalSize,
					   fullMaterials.bytes.Ptr( ) + expectedSize, sharedMaterialBytes ) == 0,
		   "provisional ramps changed map geometry or non-projector declarations, or required per-light images" );
	mapSettings_t invalidMaterials		= settings;
	invalidMaterials.surfaceLightPrefix = "../invalid";
	testFile_t invalidSurfaceMaterials;
	Check( !WriteSurfaceLightMaterials( invalidSurfaceMaterials, invalidMaterials, report ) &&
			   report.error == MAP_BAD_INPUT && invalidSurfaceMaterials.bytes.Num( ) == 0,
		   "standalone surface-light material accepted an invalid namespace" );
	invalidMaterials.surfaceLightPrefix = settings.surfaceLightPrefix;
	invalidMaterials.outputLimit		= 1;
	Check( !WriteSurfaceLightMaterials( invalidSurfaceMaterials, invalidMaterials, report ) &&
			   report.error == MAP_OUTPUT_LIMIT && invalidSurfaceMaterials.bytes.Num( ) == 0,
		   "standalone surface-light material exceeded its output cap" );
	settings.scriptRunnerCount = 0;
	testFile_t orphanOutput;
	Check( !WriteMap( bsp, 0, orphanOutput, settings, report ) && report.error == MAP_BAD_INPUT,
		   "orphaned bound projector was exported" );
	testFile_t orphanSurfaceOnly;
	Check( !WriteSurfaceMapLights( orphanSurfaceOnly, settings, report ) && report.error == MAP_BAD_INPUT,
		   "standalone export accepted an orphaned bound projector" );
	settings.scriptRunnerCount = 1;
	settings.surfaceLightCount = 0;
	settings.surfaceLights	   = NULL;

	mapScriptRunner_t danger[ 2 ] = { };
	danger[ 0 ]					  = mover;
	danger[ 0 ].sourceEntity	  = 1392;
	danger[ 0 ].moverUseCallback  = true;
	Check( danger[ 0 ].AddBehavior( "mover_use_function", "icarus_danger_block_move" ), "mover callback rejected" );
	danger[ 0 ].numericParmCount  = 3;
	danger[ 0 ].numericParms[ 0 ] = -16;
	danger[ 0 ].numericParms[ 2 ] = 32;
	memcpy( danger[ 0 ].targetName, "dangerblocks", sizeof( "dangerblocks" ) );
	memcpy( danger[ 0 ].scriptTargetName, "block1", sizeof( "block1" ) );
	memcpy( danger[ 0 ].sourceScript, "scripts/kejim_base/block_move.ibi",
			sizeof( "scripts/kejim_base/block_move.ibi" ) );
	danger[ 1 ].sourceEntity	  = 1361;
	danger[ 1 ].numericParmCount  = 1;
	danger[ 1 ].numericParms[ 0 ] = 1;
	memcpy( danger[ 1 ].targetName, "scenario1", sizeof( "scenario1" ) );
	settings.scriptRunners	   = danger;
	settings.scriptRunnerCount = 2;
	testFile_t dangerOutput;
	Check( WriteMap( bsp, 0, dangerOutput, settings, report ), "Base danger-room map export failed" );
	dangerOutput.bytes.Append( 0 );
	const char *dangerMap = reinterpret_cast<const char *>( dangerOutput.bytes.Ptr( ) );
	Check( strstr( dangerMap, "\"classname\" \"func_mover\"\n\"name\" \"q3_mover_1392\"" ) != NULL &&
			   strstr( dangerMap, "\"name\" \"q3_usable_clip_1392\"" ) != NULL &&
			   strstr( dangerMap, "\"source_origin\" \"5288 576 -648\"" ) != NULL &&
			   strstr( dangerMap, "\"mover_use_function\" \"icarus_danger_block_move\"" ) != NULL &&
			   strstr( dangerMap, "\"source_parm1\" \"-16\"\n\"source_parm2\" \"0\"\n\"source_parm3\" \"32\"" ) !=
				   NULL &&
			   strstr( dangerMap, "\"source_targetname\" \"scenario1\"" ) != NULL &&
			   strstr( dangerMap, "\"source_parm1\" \"1\"" ) != NULL,
		   "danger-room source mover lost collision, immutable origin, callback or parameters" );
	settings.scriptRunnerCount = 1;

	mapScriptRunner_t coolantDoors[ 2 ] = { };
	for ( int i = 0; i < 2; ++i ) {
		mapScriptRunner_t &door = coolantDoors[ i ];
		door.sourceEntity		= 286 + i;
		door.usableModel		= mover.usableModel;
		door.slidingDoor		= true;
		door.doorTeamMember		= i == 1;
		door.doorDirection		= i == 0 ? 360 : 180;
		door.doorSpeed			= 400;
		door.doorLip			= 8;
		door.wait				= -1;
		memcpy( door.targetName, "smalldoor", sizeof( "smalldoor" ) );
		memcpy( door.doorTeam, "base_coolant_smalldoor", sizeof( "base_coolant_smalldoor" ) );
	}
	settings.scriptRunners	   = coolantDoors;
	settings.scriptRunnerCount = 2;
	testFile_t coolantDoorOutput;
	Check( WriteMap( bsp, 0, coolantDoorOutput, settings, report ), "Base coolant door team export failed" );
	coolantDoorOutput.bytes.Append( 0 );
	const char *coolantMap = reinterpret_cast<const char *>( coolantDoorOutput.bytes.Ptr( ) );
	const char *master	   = strstr( coolantMap, "\"name\" \"q3_door_286\"" );
	const char *member	   = strstr( coolantMap, "\"name\" \"q3_door_287\"" );
	Check(
		master != NULL && member != NULL && master < member && strstr( master, "\"movedir\" \"360\"" ) != NULL &&
			strstr( master, "\"team\" \"base_coolant_smalldoor\"\n\"source_targetname\" \"smalldoor\"" ) != NULL &&
			strstr( member, "\"movedir\" \"180\"" ) != NULL && strstr( member, "\"wait\" \"-1\"" ) != NULL &&
			strstr( member, "\"no_touch\" \"1\"\n\"team\" \"base_coolant_smalldoor\"\n\"source_targetname\" \"\"" ) !=
				NULL &&
			strstr( member, "\"source_targetname\" \"smalldoor\"" ) == NULL,
		"coolant door halves must share a native team and expose the authored alias only on the master" );
	settings.scriptRunnerCount = 1;

	mapScriptRunner_t shutter = { };
	shutter.sourceEntity	  = 1515;
	shutter.usableModel		  = mover.usableModel;
	shutter.slidingDoor		  = true;
	shutter.doorToggle		  = true;
	shutter.doorDirection	  = -1;
	shutter.doorSpeed		  = 20;
	shutter.doorLip			  = 8;
	shutter.wait			  = -1;
	memcpy( shutter.targetName, "danger_turret_2", sizeof( "danger_turret_2" ) );
	settings.scriptRunners = &shutter;
	testFile_t shutterOutput;
	Check( WriteMap( bsp, 0, shutterOutput, settings, report ), "Base danger shutter map export failed" );
	shutterOutput.bytes.Append( 0 );
	const char *shutterMap = reinterpret_cast<const char *>( shutterOutput.bytes.Ptr( ) );
	Check( strstr( shutterMap, "\"classname\" \"func_door\"\n\"name\" \"q3_door_1515\"" ) != NULL &&
			   strstr( shutterMap, "\"movedir\" \"-1\"\n\"speed\" \"20\"" ) != NULL &&
			   strstr( shutterMap, "\"wait\" \"-1\"\n\"toggle\" \"1\"\n\"locked\" \"0\"" ) != NULL &&
			   strstr( shutterMap, "\"no_touch\" \"1\"\n\"source_targetname\" \"danger_turret_2\"" ) != NULL,
		   "Base danger shutter lost its native toggle, direction, speed or activation alias" );

	{
		static const char movers[] =
			"{ classname worldspawn }\n"
			"{ classname func_door spawnflags 66 angles \"0 90 0\" delay 2 target2 close teamallow 1 vehopen 1 "
			"triggersize 7 }\n"
			"{ classname path_corner origin \"1 2 3\" targetname entrance target exit wait 3 speed 111 spawnflags 2 }\n"
			"{ classname func_plat height 42 delay 500 light 23 }\n"
			"{ classname func_train delay 123 target entrance spawnflags 32 color \"1 0 2\" }\n"
			"{ classname func_breakable light 27 speed 256 dmg 50 linear 1 parm1 marker }\n"
			"{ classname func_static dmg 17 speed -35 }\n";
		idList<unsigned char> moverBytes = EntityFixture( movers, sizeof( movers ) );
		bspView_t			  moverBsp;
		entityView_t		  moverEntities;
		Check( moverBsp.Open( moverBytes.Ptr( ), moverBytes.Num( ) ) && moverEntities.Open( moverBsp ),
			   "invalid binary mover entities" );
		mapSettings_t converted	   = settings;
		converted.entities		   = &moverEntities;
		converted.multiplayerArena = true;
		converted.academyScene	   = true;
		shutter.sourceEntity	   = 1;
		testFile_t doorFile;
		Check( WriteMap( bsp, 0, doorFile, converted, report ), "Academy door output" );
		doorFile.bytes.Append( 0 );
		const char *doorText = reinterpret_cast<const char *>( doorFile.bytes.Ptr( ) );
		Check( strstr( doorText, "\"source_angles\" \"0 90 0\"" ) && strstr( doorText, "\"openWait\" \"2\"" ) &&
				   strstr( doorText, "\"force_activate\" \"1\"" ) && strstr( doorText, "\"player_use_brush\" \"1\"" ) &&
				   strstr( doorText, "\"door_on_closing\" \"close\"" ) && strstr( doorText, "\"teamallow\" \"1\"" ) &&
				   strstr( doorText, "\"vehopen\" \"1\"" ) && strstr( doorText, "\"triggersize\" \"120\"" ) &&
				   !strstr( doorText, "\"triggersize\" \"7\"" ) &&
				   strstr( doorText, "\"classname\" \"train_corner\"" ) && strstr( doorText, "\"speed\" \"111\"" ) &&
				   strstr( doorText, "\"source_target\" \"exit\"" ),
			   "door use flags or train route dropped" );
		shutter.sourceEntity   = 3;
		shutter.slidingDoor	   = false;
		shutter.platform	   = true;
		shutter.scriptedMover  = true;
		converted.academyScene = false;
		// The asymmetric source bounds deliberately differ from the clip.
		fixture_t	   soundFixture = fixture;
		unsigned char *inlineModel	= soundFixture.lumps[ LUMP_MODELS ].Ptr( ) + 40;
		PutFloat( inlineModel, -14.0f );
		PutFloat( inlineModel + 12, 24.0f );
		PutFloat( inlineModel + 4, -8.0f );
		PutFloat( inlineModel + 20, 7.0f );
		idList<unsigned char> soundBytes = soundFixture.Build( );
		bspView_t			  soundBsp;
		Check( soundBsp.Open( soundBytes.Ptr( ), soundBytes.Num( ) ), "platform sound model rejected" );
		testFile_t liftFile;
		Check( WriteMap( soundBsp, 0, liftFile, converted, report ), "Outcast platform output" );
		liftFile.bytes.Append( 0 );
		const char *lift = reinterpret_cast<const char *>( liftFile.bytes.Ptr( ) );
		Check( strstr( lift, "\"q3_sound_midpoint\" \"5 -4 3.5\"" ) != NULL, "lost inline brush sound midpoint" );
		Check( strstr( lift, "\"classname\" \"world_binary\"" ) && strstr( lift, "\"delay_ms\" \"500\"" ) &&
				   strstr( lift, "\"height\" \"42\"" ),
			   "Outcast platform delay or displacement changed" );
		Check( strstr( lift, "\"bind\" \"q3_plat_3\"\n\"q3_mover_light\" \"1\"" ) &&
				   strstr( lift, "\"light_radius\" \"20 20 20\"\n\"_color\" \"1 1 1\"" ) &&
				   !strstr( doorText, "q3_mover_light" ),
			   "platform constant light lost its attachment, quantized radius or default color" );
		shutter.sourceEntity   = 4;
		shutter.platform	   = false;
		shutter.brushTrain	   = true;
		converted.academyScene = true;
		testFile_t trainFile;
		Check( WriteMap( bsp, 0, trainFile, converted, report ), "Academy train output" );
		trainFile.bytes.Append( 0 );
		const char *train = reinterpret_cast<const char *>( trainFile.bytes.Ptr( ) );
		Check( strstr( train, "\"bind\" \"q3_mover_4\"\n\"q3_mover_light\" \"1\"" ) &&
				   strstr( train, "\"light_radius\" \"100 100 100\"\n\"_color\" \"1 0 1\"" ),
			   "Academy train constant light lost its default radius or clamped color" );
		Check( strstr( train, "\"delay_ms\" \"123\"" ) && strstr( train, "\"source_target\" \"entrance\"" ) &&
				   strstr( train, "\"source_spawnflags\" \"32\"" ),
			   "Academy train delay, first corner or crush flag changed" );
		mapScriptRunner_t breakable = { };
		breakable.sourceEntity		= 5;
		breakable.usableModel		= 1;
		breakable.breakable			= true;
		breakable.breakableHealth	= 50;
		converted.scriptRunners		= &breakable;
		for ( int mode = 0; mode < 4; ++mode ) {
			converted.multiplayerArena = ( mode & 1 ) != 0;
			converted.academyScene	   = ( mode & 2 ) != 0;
			breakable.siegeBrush	   = converted.multiplayerArena;
			breakable.campaignBrush	   = !converted.multiplayerArena;
			breakable.brushMotion	   = breakable.campaignBrush;
			breakable.origin[ 2 ]	   = mode == 0 ? 48 : 0;
			testFile_t brushFile;
			Check( WriteMap( bsp, 0, brushFile, converted, report ), "breakable light output" );
			brushFile.bytes.Append( 0 );
			const char *brush = reinterpret_cast<const char *>( brushFile.bytes.Ptr( ) );
			const bool	lit	  = strstr( brush, "\"bind\" \"q3_breakable_5\"\n\"q3_mover_light\" \"1\"" ) &&
								strstr( brush, "\"light_radius\" \"24 24 24\"" );
			Check( mode == 1 ? !strstr( brush, "q3_mover_light" ) : lit, "incorrect InitBBrush light variant" );
			if ( breakable.campaignBrush ) {
				Check(
					strstr( brush, "\"classname\" \"campaign_brush\"" ) &&
						strstr( brush, "\"scripted_mover\" \"1\"" ) &&
						strstr( brush, mode == 0 ? "\"origin\" \"0 0 48\"" : "\"origin\" \"0 0 0\"" ) &&
						strstr( brush, mode == 0 ? "\"source_origin\" \"0 0 48\"" : "\"source_origin\" \"0 0 0\"" ) &&
						strstr( brush, "\"source_mover_speed\" \"256\"" ) && strstr( brush, "\"dmg\" \"50\"" ) &&
						strstr( brush, "\"alt_fire\" \"1\"" ) && strstr( brush, "\"source_parm1\" \"marker\"" ),
					"campaign brush lost motion pivot, tag, speed, linear mode or crush damage" );
			} else {
				Check( !strstr( brush, "\"scripted_mover\"" ), "siege brush acquired campaign motion" );
			}
		}
		mapScriptRunner_t crusher = { };
		crusher.sourceEntity	  = 6;
		crusher.origin[ 2 ]		  = 64;
		crusher.usableModel		  = 1;
		crusher.scriptedMover	  = true;
		converted.scriptRunners	  = &crusher;
		for ( int mode = 0; mode < 3; ++mode ) {
			converted.academyScene	   = mode != 0;
			converted.multiplayerArena = mode == 2;
			testFile_t crusherFile;
			Check( WriteMap( bsp, 0, crusherFile, converted, report ), "scripted crusher output" );
			crusherFile.bytes.Append( 0 );
			const char *map = reinterpret_cast<const char *>( crusherFile.bytes.Ptr( ) );
			Check( strstr( map, "\"dmg\" \"17\"" ) && strstr( map, "\"scripted_mover\" \"1\"" ),
				   "scripted mover lost Blocked_Mover damage" );
			Check( strstr( map, "\"source_origin\" \"0 0 64\"\n\"source_mover_speed\" \"-35\"" ) != NULL,
				   "AFFECT-only brush mover lost its authored pivot or speed" );
		}
	}

	{
		// Import the mapper keys directly. The lens remains a separate runner
		// and shares its activation alias with the security gun.
		const char source[] =
			"{ classname worldspawn }\n"
			"{ classname misc_turret targetname danger_turret_2 spawnflags 1 angle 90 radius 1024 }\n"
			"{ classname misc_turret targetname danger_turret_3 spawnflags 1 angle 270 radius 1024 }\n"
			"{ classname misc_turret targetname turret2 spawnflags 1 angle 90 radius 825 }\n"
			"{ classname misc_turret team neutral angle 315 radius 1024 }\n"
			"{ classname misc_turret targetname hall_turret angle 180 radius 512 }\n"
			"{ classname misc_turret targetname sec3_turrets angle 45 radius 512 spawnflags 256 health 120 "
			"dmg 9 splashDamage 15 splashRadius 40 wait 350 target on_destroy target2 on_acquire }\n";
		idList<unsigned char> bytes = EntityFixture( source, sizeof( source ) );
		bspView_t			  sourceBsp;
		entityView_t		  entities;
		Check( sourceBsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( sourceBsp ), "Kejim turret entities" );
		mapScriptRunner_t postLens = { };
		postLens.sourceEntity	   = 167;
		postLens.usableModel	   = mover.usableModel;
		postLens.shaderFrames	   = true;
		memcpy( postLens.targetName, "sec3_turrets", sizeof( "sec3_turrets" ) );
		mapSettings_t converted		= settings;
		converted.entities			= &entities;
		converted.campaignModelStem = "fixture";
		converted.assetNamespace	= "jk2";
		converted.jk2Campaign		= true;
		converted.scriptRunners		= &postLens;
		converted.scriptRunnerCount = 1;
		testFile_t turretOutput;
		Check( WriteMap( bsp, 0, turretOutput, converted, report ), "Base ceiling turret map export failed" );
		turretOutput.bytes.Append( 0 );
		const char *text  = reinterpret_cast<const char *>( turretOutput.bytes.Ptr( ) );
		const char *first = strstr( text, "\"name\" \"q3_ceiling_turret_1\"" );
		const char *last  = strstr( text, "\"name\" \"q3_ceiling_turret_6\"" );
		Check( first && last && !strstr( first + 1, "\"name\" \"q3_ceiling_turret_1\"" ) &&
				   strstr( first, "\"source_targetname\" \"danger_turret_2\"" ) &&
				   strstr( first, "\"spawnflags\" \"1\"" ) &&
				   strstr( first, "\"source_targetname\" \"danger_turret_3\"" ) &&
				   strstr( first, "\"source_angles\" \"0 270 0\"" ) && strstr( first, "\"radius\" \"1024\"" ) &&
				   strstr( first, "\"source_targetname\" \"turret2\"" ) && strstr( first, "\"radius\" \"825\"" ) &&
				   strstr( first, "\"source_angles\" \"0 315 0\"" ) &&
				   strstr( first, "\"turret_protected_team\" \"-1\"" ) &&
				   strstr( first, "\"source_targetname\" \"hall_turret\"" ),
			   "Kejim Base turret alias, activation, orientation, radius or neutral team" );
		Check(
			last && strstr( last, "\"source_targetname\" \"sec3_turrets\"" ) && strstr( last, "\"not_easy\" \"1\"" ) &&
				strstr( last, "\"wait\" \"350\"" ) && strstr( last, "\"damage\" \"9\"" ) &&
				strstr( last, "\"health\" \"120\"" ) && strstr( last, "\"splashDamage\" \"15\"" ) &&
				strstr( last, "\"splashRadius\" \"40\"" ) && strstr( last, "\"source_target\" \"on_destroy\"" ) &&
				strstr( last, "\"source_target2\" \"on_acquire\"" ) && strstr( text, "\"name\" \"q3_usable_167\"" ) &&
				strstr( text, "\"anim_end\" \"0\"\n\"source_targetname\" \"sec3_turrets\"" ),
			"Kejim Post turret overrides, skill exclusion or second alias recipient" );
	}
	settings.scriptRunnerCount = 1;

	mapScriptRunner_t crystalGuard		  = { };
	crystalGuard.sourceEntity			  = 190;
	crystalGuard.actorSpawnCombat		  = true;
	crystalGuard.excludedSkills			  = 2;
	crystalGuard.actorYaw				  = 360;
	crystalGuard.actorSpawnFlags		  = 2048;
	crystalGuard.actorDelay				  = 0.25f;
	crystalGuard.actorWait				  = -1;
	crystalGuard.origin[ 0 ]			  = -4284;
	crystalGuard.origin[ 1 ]			  = -1076;
	crystalGuard.origin[ 2 ]			  = -168;
	memcpy( crystalGuard.targetName, "crystal_enemies", sizeof( "crystal_enemies" ) );
	memcpy( crystalGuard.actorSpawnDef, "stormtrooper", sizeof( "stormtrooper" ) );
	Check( crystalGuard.AddBehavior( "anger_function", "icarus_test_anger" ) &&
			   !crystalGuard.AddBehavior( "anger_function", "duplicate" ) &&
			   !crystalGuard.AddBehavior( "classname", "blocked" ) &&
			   !crystalGuard.AddBehavior( "actor_use_function", "bad\nname" ),
		   "actor callback validation changed" );
	settings.scriptRunners = &crystalGuard;
	testFile_t crystalGuardOutput;
	Check( WriteMap( bsp, 0, crystalGuardOutput, settings, report ), "Base crystal guard export failed" );
	crystalGuardOutput.bytes.Append( 0 );
	const char *crystalGuardMap = reinterpret_cast<const char *>( crystalGuardOutput.bytes.Ptr( ) );
	Check( strstr( crystalGuardMap, "\"source_spawnflags\" \"2048\"\n\"delay\" \"0.25\"\n\"wait\" \"-1\"" ) != NULL,
		   "NPC spawner flags, delay and blocked-spawn target policy" );
	Check( strstr( crystalGuardMap,
				   "\"classname\" \"combat_actor_spawner\"\n\"name\" \"q3_combat_actor_spawner_190\"" ) != NULL &&
			   strstr( crystalGuardMap,
					   "\"source_targetname\" \"crystal_enemies\"\n\"spawn_excluded_skills\" \"2\"" ) != NULL &&
			   strstr( crystalGuardMap, "\"def_spawn_actor\" \"stormtrooper\"\n"
										"\"anger_function\" \"icarus_test_anger\"\n\"angle\" \"360\"" ) != NULL &&
			   strstr( crystalGuardMap, "\"source_origin\" \"-4284 -1076 -168\"\n\"origin\" \"-4284 -1076 -168\"\n"
										"\"actor_z_offset\" \"-24\"" ) != NULL &&
			   strstr( crystalGuardMap, "\"spawn_actor_alias\"" ) == NULL,
		   "Base crystal guard lost source identity, difficulty gating, or native feet offset" );

	mapScriptRunner_t parameterGuard = { };
	parameterGuard.sourceEntity		 = 337;
	parameterGuard.actorSpawnCombat	 = true;
	parameterGuard.actorSpawnOnStart = true;
	parameterGuard.actorSpawnPatrol	 = true;
	parameterGuard.numericParmCount	 = 3;
	parameterGuard.numericParms[ 2 ] = 0;
	memcpy( parameterGuard.actorSpawnDef, "stormtrooper", sizeof( "stormtrooper" ) );
	memcpy( parameterGuard.actorNavParameter, "investigate_upper", sizeof( "investigate_upper" ) );
	memcpy( parameterGuard.actorSecondNavParameter, "investigate_upper1", sizeof( "investigate_upper1" ) );
	memcpy( parameterGuard.actorLostEnemyScript, "BS_WAIT", sizeof( "BS_WAIT" ) );
	memcpy( parameterGuard.actorAwakeScript, "BS_WAIT", sizeof( "BS_WAIT" ) );
	memcpy( parameterGuard.actorRemoveTarget, "removed_callback", sizeof( "removed_callback" ) );
	memcpy( parameterGuard.relayTarget, "test_death_counter", sizeof( "test_death_counter" ) );
	settings.scriptRunners = &parameterGuard;
	testFile_t parameterOutput;
	Check( WriteMap( bsp, 0, parameterOutput, settings, report ), "parameter guard export failed" );
	parameterOutput.bytes.Append( 0 );
	const char *parameterMap = reinterpret_cast<const char *>( parameterOutput.bytes.Ptr( ) );
	Check( strstr( parameterMap, "\"source_parm1\" \"investigate_upper\"" ) != NULL &&
			   strstr( parameterMap, "\"source_parm2\" \"investigate_upper1\"" ) != NULL &&
			   strstr( parameterMap, "\"source_parm3\" \"0\"" ) != NULL &&
			   strstr( parameterMap, "\"spawn_on_start\" \"1\"\n\"spawn_patrol\" \"1\"\n" ) != NULL &&
			   strstr( parameterMap, "\"lostenemyscript\" \"BS_WAIT\"" ) != NULL &&
			   strstr( parameterMap, "\"awakescript\" \"BS_WAIT\"" ) != NULL &&
			   strstr( parameterMap, "\"source_target3\" \"removed_callback\"" ) != NULL &&
			   strstr( parameterMap, "\"source_death_target\" \"test_death_counter\"" ) != NULL &&
			   strstr( parameterMap, "\"actor_use_function\"" ) == NULL,
		   "actor spawn without use callback lost its nav, explicit zero wait, or death target" );
	{
		const char			  source[] = "{ classname worldspawn }\n"
										 "{ classname NPC_Stormtrooper target wave_done closetarget wave_dead "
										 "parm2 +002 parm16 \"last goal\" }\n";
		idList<unsigned char> data	   = EntityFixture( source, sizeof( source ) );
		bspView_t			  sourceBsp;
		entityView_t		  actors;
		Check( sourceBsp.Open( data.Ptr( ), data.Num( ) ) && actors.Open( sourceBsp ), "actor source data" );
		mapScriptRunner_t actor = { };
		actor.sourceEntity		= 1;
		actor.actorSpawnCombat	= true;
		actor.actorCount		= 2;
		Check( actor.AddBehavior( "behavior", "BS_SEARCH" ), "builtin spawn behavior" );
		memcpy( actor.actorSpawnDef, "stormtrooper", sizeof( "stormtrooper" ) );
		mapSettings_t authored = settings;
		authored.entities	   = &actors;
		authored.scriptRunners = &actor;
		authored.jk2Campaign   = true;
		testFile_t emitted;
		Check( WriteMap( bsp, 0, emitted, authored, report ), "authored actor export" );
		emitted.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( emitted.bytes.Ptr( ) );
		Check( strstr( text, "\"spawn_count\" \"2\"" ) && strstr( text, "\"source_spawn_target\" \"wave_done\"" ) &&
				   strstr( text, "\"spawn_function\" \"BS_SEARCH\"" ) && strstr( text, "\"behavior\" \"BS_SEARCH\"" ) &&
				   !strstr( text, "\"script_init\"" ) && strstr( text, "\"source_close_target\" \"wave_dead\"" ) &&
				   strstr( text, "\"source_parm2\" \"+002\"" ) && strstr( text, "\"source_parm16\" \"last goal\"" ) &&
				   !strstr( text, "\"source_parm1\"" ),
			   "sparse actor parameters and final spawn links" );
		mapScriptRunner_t direct = { };
		direct.sourceEntity		 = 1;
		direct.actorKind		 = MAP_ACTOR_BASE_AMBUSH_GUARD;
		Check( direct.AddBehavior( "script_init", "icarus_spawn_1" ) &&
				   direct.AddBehavior( "actor_use_function", "icarus_use_1" ) &&
				   direct.AddBehavior( "actor_pain_function", "icarus_pain_1" ),
			   "direct actor behavior slots" );
		authored.scriptRunners = &direct;
		testFile_t directOutput;
		Check( WriteMap( bsp, 0, directOutput, authored, report ), "direct actor export" );
		directOutput.bytes.Append( 0 );
		text = reinterpret_cast<const char *>( directOutput.bytes.Ptr( ) );
		Check( strstr( text, "\"script_init\" \"icarus_spawn_1\"" ) &&
				   strstr( text, "\"spawn_function\" \"icarus_spawn_1\"" ) &&
				   strstr( text, "\"actor_use_function\" \"icarus_use_1\"" ) &&
				   strstr( text, "\"actor_pain_function\" \"icarus_pain_1\"" ) &&
				   strstr( text, "\"source_parm2\" \"+002\"" ) && strstr( text, "\"source_parm16\" \"last goal\"" ) &&
				   !strstr( text, "\"source_parm1\"" ) && !strstr( text, "\"source_spawn_target\"" ),
			   "direct actor lost spawn identity, independent events or sparse parameters" );
	}
	parameterGuard.numericParms[ 2 ] = 2000;
	testFile_t twoGoalOutput;
	Check( WriteMap( bsp, 0, twoGoalOutput, settings, report ), "two-goal reinforcement export failed" );
	twoGoalOutput.bytes.Append( 0 );
	const char *twoGoalMap = reinterpret_cast<const char *>( twoGoalOutput.bytes.Ptr( ) );
	Check( strstr( twoGoalMap, "\"source_parm2\" \"investigate_upper1\"" ) != NULL &&
			   strstr( twoGoalMap, "\"source_parm3\" \"2000\"" ) != NULL,
		   "two-goal reinforcement lost its second goal or authored delay" );

	memcpy( parameterGuard.actorThirdNavParameter, "investigate_upper2", sizeof( "investigate_upper2" ) );
	parameterGuard.numericParmCount	 = 4;
	parameterGuard.numericParms[ 3 ] = 4000;
	testFile_t threeGoalOutput;
	Check( WriteMap( bsp, 0, threeGoalOutput, settings, report ), "three-goal patrol export failed" );
	threeGoalOutput.bytes.Append( 0 );
	const char *threeGoalMap = reinterpret_cast<const char *>( threeGoalOutput.bytes.Ptr( ) );
	Check( strstr( threeGoalMap, "\"source_parm3\" \"investigate_upper2\"" ) != NULL &&
			   strstr( threeGoalMap, "\"source_parm4\" \"4000\"" ) != NULL,
		   "three-goal patrol lost its final goal or fourth parameter" );
	parameterGuard.actorThirdNavParameter[ 0 ]	= '\0';
	parameterGuard.actorSecondNavParameter[ 0 ] = '\0';
	parameterGuard.excludedSkills				= 3;
	parameterGuard.numericParmCount				= 2;
	parameterGuard.numericParms[ 1 ]			= 3250;
	testFile_t oneGoalOutput;
	Check( WriteMap( bsp, 0, oneGoalOutput, settings, report ), "one-goal reinforcement export failed" );
	oneGoalOutput.bytes.Append( 0 );
	const char *oneGoalMap = reinterpret_cast<const char *>( oneGoalOutput.bytes.Ptr( ) );
	Check( strstr( oneGoalMap, "\"spawn_excluded_skills\" \"3\"" ) != NULL &&
			   strstr( oneGoalMap, "\"source_parm2\" \"3250\"" ) != NULL &&
			   strstr( oneGoalMap, "\"source_parm3\"" ) == NULL,
		   "one-goal reinforcement lost its skill mask or moved its delay to the wrong slot" );

	mapScriptRunner_t labMiner = { };
	labMiner.sourceEntity	   = 210;
	labMiner.actorSpawnCombat  = true;
	memcpy( labMiner.targetName, "lab_miners", sizeof( "lab_miners" ) );
	memcpy( labMiner.scriptTargetName, "miner2", sizeof( "miner2" ) );
	memcpy( labMiner.actorSpawnDef, "base_lab_miner", sizeof( "base_lab_miner" ) );
	memcpy( labMiner.actorSpawnFunction, "icarus_base_lab_miner_crouch", sizeof( "icarus_base_lab_miner_crouch" ) );
	memcpy( labMiner.sourceScript, "scripts/kejim_base/ambush_crouch.ibi",
			sizeof( "scripts/kejim_base/ambush_crouch.ibi" ) );
	settings.scriptRunners = &labMiner;
	testFile_t labMinerOutput;
	Check( WriteMap( bsp, 0, labMinerOutput, settings, report ), "Base lab miner export failed" );
	labMinerOutput.bytes.Append( 0 );
	const char *labMinerMap = reinterpret_cast<const char *>( labMinerOutput.bytes.Ptr( ) );
	Check( strstr( labMinerMap, "\"source_targetname\" \"lab_miners\"" ) != NULL &&
			   strstr( labMinerMap, "\"spawn_actor_alias\" \"miner2\"" ) != NULL &&
			   strstr( labMinerMap, "\"spawn_function\" \"icarus_base_lab_miner_crouch\"" ) != NULL,
		   "Base lab miner lost source dispatch, spawned actor alias or authored callback" );

	mapScriptRunner_t bridgeCrate = { };
	bridgeCrate.sourceEntity	  = 83;
	bridgeCrate.breakable		  = true;
	bridgeCrate.breakableHealth	  = 40;
	bridgeCrate.origin[ 0 ]		  = -620;
	bridgeCrate.origin[ 1 ]		  = -1876;
	bridgeCrate.origin[ 2 ]		  = 136;
	memcpy( bridgeCrate.breakableModel, "models/jk2/base_bridge_crate.lwo",
			sizeof( "models/jk2/base_bridge_crate.lwo" ) );
	memcpy( bridgeCrate.relayTarget, "t360", sizeof( "t360" ) );
	memcpy( bridgeCrate.breakableSound, "sound/jk2/crate_cue", sizeof( "sound/jk2/crate_cue" ) );
	settings.scriptRunners = &bridgeCrate;
	testFile_t crateOutput;
	Check( WriteMap( bsp, 0, crateOutput, settings, report ), "Base bridge crate export failed" );
	crateOutput.bytes.Append( 0 );
	const char *crateMap = reinterpret_cast<const char *>( crateOutput.bytes.Ptr( ) );
	Check( strstr( crateMap, "\"name\" \"q3_breakable_83\"" ) != NULL &&
			   strstr( crateMap, "\"health\" \"40\"" ) != NULL &&
			   strstr( crateMap, "\"breakable_splash\" \"damage_bridge_crate\"" ) != NULL &&
			   strstr( crateMap, "\"fx_break\" \"effects/explosions/surface/medium.fx\"" ) != NULL &&
			   strstr( crateMap, "\"source_target\" \"t360\"" ) != NULL &&
			   strstr( crateMap, "\"mins\" \"-24 -24 0\"\n\"maxs\" \"24 24 64\"" ) != NULL,
		   "Base bridge crate lost target, authored collision or damage settings" );

	bridgeCrate.sourceEntity	 = 171;
	bridgeCrate.breakableHealth	 = 0;
	bridgeCrate.relayTarget[ 0 ] = '\0';
	memcpy( bridgeCrate.targetName, "fuel_tank1", sizeof( "fuel_tank1" ) );
	testFile_t fuelOutput;
	Check( WriteMap( bsp, 0, fuelOutput, settings, report ), "Post fuel crate export failed" );
	fuelOutput.bytes.Append( 0 );
	const char *fuelMap = reinterpret_cast<const char *>( fuelOutput.bytes.Ptr( ) );
	Check( strstr( fuelMap, "\"name\" \"q3_breakable_171\"" ) != NULL &&
			   strstr( fuelMap, "\"source_targetname\" \"fuel_tank1\"\n\"solid\" \"1\"" ) != NULL &&
			   strstr( fuelMap, "\"health\" \"0\"\n\"breakable_splash\" \"damage_bridge_crate\"" ) != NULL,
		   "Post fuel crate lost activation-only health, solidity, source alias or splash" );

	mapScriptRunner_t bridgeRelay = { };
	bridgeRelay.sourceEntity	  = 279;
	bridgeRelay.usableModel		  = mover.usableModel;
	bridgeRelay.toggleBrushOutput = true;
	memcpy( bridgeRelay.targetName, "t360", sizeof( "t360" ) );
	memcpy( bridgeRelay.relayTarget, "od", sizeof( "od" ) );
	settings.scriptRunners = &bridgeRelay;
	testFile_t relayOutput;
	Check( WriteMap( bsp, 0, relayOutput, settings, report ), "Base bridge relay export failed" );
	relayOutput.bytes.Append( 0 );
	const char *relayMap = reinterpret_cast<const char *>( relayOutput.bytes.Ptr( ) );
	Check( strstr( relayMap, "\"name\" \"q3_usable_279\"" ) != NULL &&
			   strstr( relayMap, "\"toggle_brush_output\" \"1\"\n\"source_target\" \"od\"" ) != NULL &&
			   strstr( relayMap, "\"source_targetname\" \"t360\"" ) != NULL,
		   "Base bridge relay lost its authored toggle and target chain" );

	mapScriptRunner_t generator = { };
	generator.sourceEntity		= 667;
	generator.staticFrameModel	= true;
	generator.staticFrameYaw	= 90;
	generator.shaderEndFrame	= 1;
	memcpy( generator.scriptedModel, "models/jk2/base_generator.lwo", sizeof( "models/jk2/base_generator.lwo" ) );
	memcpy( generator.scriptTargetName, "gen1", sizeof( "gen1" ) );
	settings.scriptRunners = &generator;
	testFile_t frameModelOutput;
	Check( WriteMap( bsp, 0, frameModelOutput, settings, report ), "generator model export failed" );
	frameModelOutput.bytes.Append( 0 );
	const char *frameModelMap = reinterpret_cast<const char *>( frameModelOutput.bytes.Ptr( ) );
	Check( strstr( frameModelMap, "\"name\" \"q3_frame_model_667\"" ) != NULL &&
			   strstr( frameModelMap, "\"source_script_targetname\" \"gen1\"" ) != NULL &&
			   strstr( frameModelMap, "\"shader_frames\" \"1\"\n\"anim_end\" \"1\"" ) != NULL &&
			   strstr( frameModelMap, "\"angle\" \"90\"" ) != NULL,
		   "generator alias, angle or shader frame range lost" );

	mapScriptRunner_t cutter = { };
	cutter.sourceEntity		 = 146;
	cutter.origin[ 0 ]		 = -3968;
	cutter.origin[ 1 ]		 = -2016;
	cutter.origin[ 2 ]		 = -56;
	memcpy( cutter.targetName, "crystal_cutter", sizeof( "crystal_cutter" ) );
	memcpy( cutter.scriptedModel, "models/jk2/cutter.lwo", sizeof( "models/jk2/cutter.lwo" ) );
	memcpy( cutter.alternateModel, "models/jk2/cutter_used.lwo", sizeof( "models/jk2/cutter_used.lwo" ) );
	settings.scriptRunners	   = &cutter;
	settings.scriptRunnerCount = 1;
	testFile_t cutterOutput;
	Check( WriteMap( bsp, 0, cutterOutput, settings, report ), "Base cutter export failed" );
	cutterOutput.bytes.Append( 0 );
	const char *cutterMap = reinterpret_cast<const char *>( cutterOutput.bytes.Ptr( ) );
	Check( strstr( cutterMap, "\"classname\" \"func_static\"\n\"name\" \"q3_model_toggle_146\"" ) != NULL &&
			   strstr( cutterMap, "\"source_targetname\" \"crystal_cutter\"\n\"solid\" \"0\"" ) != NULL &&
			   strstr( cutterMap, "\"model\" \"models/jk2/cutter.lwo\"\n\"model_alternate\" "
								  "\"models/jk2/cutter_used.lwo\"" ) != NULL &&
			   strstr( cutterMap, "\"origin\" \"-3968 -2016 -56\"" ) != NULL &&
			   strstr( cutterMap, "q3_usable_clip_146" ) == NULL,
		   "Base cutter must preserve both model states and the authored nonsolid USE alias" );

	mapScriptRunner_t actorTrigger = { };
	actorTrigger.sourceEntity	   = 41;
	actorTrigger.triggerModel	   = 1;
	actorTrigger.triggerAnyActor   = true;
	actorTrigger.wait			   = -1.0f;
	memcpy( actorTrigger.relayTarget, "cinematic2_spawner", sizeof( "cinematic2_spawner" ) );
	settings.scriptRunners = &actorTrigger;
	testFile_t actorOutput;
	Check( WriteMap( bsp, 0, actorOutput, settings, report ), "Base actor trigger map export failed" );
	actorOutput.bytes.Append( 0 );
	const char *actorMap = reinterpret_cast<const char *>( actorOutput.bytes.Ptr( ) );
	Check( strstr( actorMap, "\"source_target\" \"cinematic2_spawner\"\n\"wait\" \"-1\"" ) != NULL &&
			   strstr( actorMap, "\"anyTouch\" \"1\"\n\"actor_touch\" \"1\"" ) != NULL &&
			   strstr( actorMap, "\"noClient\"" ) == NULL,
		   "Flagless Base trigger must accept players and NPCs and retain one-shot dispatch" );

	const char ambientText[] = "{ classname worldspawn } { classname trigger_once team TEAM_ENEMY soundSet forest "
							   "radius 96 angles \"0 45 0\" parm16 \"gate open\" }";
	idList<unsigned char> ambientBytes	= EntityFixture( ambientText, sizeof( ambientText ) );
	bspView_t			  ambientBsp;
	entityView_t		  ambientEntities;
	Check( ambientBsp.Open( ambientBytes.Ptr( ), ambientBytes.Num( ) ) && ambientEntities.Open( ambientBsp ),
		   "ambient switch entities" );
	const entityView_t *priorEntities = settings.entities;
	settings.entities				  = &ambientEntities;
	actorTrigger.sourceEntity		  = 1;
	actorTrigger.relayTarget[ 0 ]	  = '\0';
	actorTrigger.triggerCallback	  = true;
	actorTrigger.triggerFlags		  = 1537;
	actorTrigger.excludedSkills		  = 6;
	actorTrigger.triggerAnyActor	  = false;
	mapSettings_t outcastTrigger	  = settings;
	outcastTrigger.jk2Campaign		  = true;
	testFile_t ambientOutput;
	Check( WriteMap( bsp, 0, ambientOutput, outcastTrigger, report ), "ambient trigger map export" );
	ambientOutput.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( ambientOutput.bytes.Ptr( ) ), "\"source_soundset\" \"forest\"" ) !=
			   NULL,
		   "trigger lost global ambient switch" );
	const char *hiding = reinterpret_cast<const char *>( ambientOutput.bytes.Ptr( ) );
	Check( strstr( hiding, "\"source_spawnflags\" \"1537\"" ) && !strstr( hiding, "\"not_easy\"" ) &&
			   strstr( hiding, "\"not_medium\" \"1\"" ) && strstr( hiding, "\"not_hard\" \"1\"" ) &&
			   strstr( hiding, "\"function\" \"icarus_runner_1\"" ) &&
			   strstr( hiding, "\"source_parm16\" \"gate open\"" ),
		   "Outcast trigger lost skill exclusions or script ownership" );
	Check( strstr( hiding, "\"hide_radius\" \"96\"" ) && strstr( hiding, "\"hide_angles\" \"0 45 0\"" ),
		   "campaign trigger lost directional concealment" );
	Check( !strstr( hiding, "\"trigger_team\"" ), "Outcast accepted an Academy enum team alias" );
	mapSettings_t academyTrigger = settings;
	academyTrigger.jk2Campaign	 = false;
	academyTrigger.academyScene	 = true;
	actorTrigger.triggerFacing	 = true;
	actorTrigger.triggerFlags	 = 259;
	actorTrigger.excludedSkills	 = 1;
	testFile_t teamOutput;
	Check( WriteMap( bsp, 0, teamOutput, academyTrigger, report ), "Academy campaign trigger export" );
	teamOutput.bytes.Append( 0 );
	const char *academyGate = reinterpret_cast<const char *>( teamOutput.bytes.Ptr( ) );
	Check( strstr( academyGate, "\"source_spawnflags\" \"259\"" ) && strstr( academyGate, "\"not_easy\" \"1\"" ) &&
			   !strstr( academyGate, "\"not_medium\"" ) && !strstr( academyGate, "\"not_hard\"" ) &&
			   strstr( academyGate, "\"function\" \"jk3::icarus_runner_1\"" ) &&
			   strstr( academyGate, "\"source_parm16\" \"gate open\"" ),
		   "Academy trigger lost skill exclusions or script ownership" );
	Check( strstr( reinterpret_cast<const char *>( teamOutput.bytes.Ptr( ) ), "\"trigger_team\" \"2\"" ),
		   "Academy campaign trigger lost the enemy team restriction" );
	Check( strstr( reinterpret_cast<const char *>( teamOutput.bytes.Ptr( ) ), "\"trigger_angles\" \"0 45 0\"" ),
		   "Academy campaign trigger lost the authored facing angles" );
	actorTrigger.triggerFacing		  = false;
	actorTrigger.triggerAnyActor	  = true;
	actorTrigger.excludedSkills		  = 0;
	const char arenaText[]			  = "{ classname worldspawn } { classname trigger_once parm16 \"gate open\" "
										"teamuser 1 alliedTeam 2 team 1 siegetrig 1 idealclass defender teambalance 1 } "
										"{ classname target_scriptrunner parm1 +3 } "
										"{ classname misc_siege_item targetname crystal target4 accept target6 return "
										"health 10 health 25 canpickup 1 canpickup 0 healingclass Medic healingrate 250 "
										"deathfx mp/crystal } "
										"{ classname info_siege_radaricon origin \"4 8 12\" startoff 1 targetname gateicon "
										"icon gfx/menus/radar/goalitem }";
	idList<unsigned char> arenaBytes  = EntityFixture( arenaText, sizeof( arenaText ) );
	bspView_t			  arenaBsp;
	entityView_t		  arenaEntities;
	Check( arenaBsp.Open( arenaBytes.Ptr( ), arenaBytes.Num( ) ) && arenaEntities.Open( arenaBsp ),
		   "arena runner source" );
	mapSettings_t arena			 = settings;
	arena.jk2Campaign			 = false;
	arena.academyScene			 = true;
	arena.multiplayerArena		 = true;
	arena.entities				 = &arenaEntities;
	actorTrigger.triggerCallback = true;
	actorTrigger.triggerFlags	 = 8;
	testFile_t triggerMap;
	Check( WriteMap( bsp, 0, triggerMap, arena, report ), "arena script trigger export" );
	triggerMap.bytes.Append( 0 );
	const char *brush = reinterpret_cast<const char *>( triggerMap.bytes.Ptr( ) );
	Check( strstr( brush, "\"radar_marker\" \"1\"" ) && strstr( brush, "\"startOffRadar\" \"1\"" ) &&
			   strstr( brush, "\"source_targetname\" \"gateicon\"" ) &&
			   strstr( brush, "\"radar_icon\" \"gfx/menus/radar/goalitem\"" ),
		   "independent Siege radar marker lost identity, icon or initial state" );
	Check( strstr( brush, "\"arena_script\" \"1\"" ) && strstr( brush, "\"function\" \"jk3::icarus_runner_1\"" ) &&
			   strstr( brush, "\"source_spawnflags\" \"8\"\n\"alliedTeam\" \"1\"\n\"siegetrig\" \"1\"\n\"idealclass\" "
							  "\"defender\"" ) &&
			   strstr( brush, "\"source_parm16\" \"gate open\"" ) && !strstr( brush, "\"call\"" ) &&
			   strstr( brush, "\"wait\" \"-1\"" ),
		   "Arena trigger lost its receiver, sparse parameters or one-shot timing" );
	Check( !strstr( brush, "\"teambalance\"" ), "trigger_once imported trigger_multiple team policy" );
	Check( !strstr( brush, "\"trigger_team\"" ), "campaign restriction leaked into Siege" );
	{
		const char			  teamText[] = "{ classname worldspawn } { classname trigger_multiple teamnodmg 2 "
										   "teambalance 1 target3 winRed target4 winBlue }";
		idList<unsigned char> teamBytes	 = EntityFixture( teamText, sizeof( teamText ) );
		bspView_t			  teamBsp;
		entityView_t		  teamEntities;
		Check( teamBsp.Open( teamBytes.Ptr( ), teamBytes.Num( ) ) && teamEntities.Open( teamBsp ),
			   "team trigger source" );
		mapSettings_t balanced = arena;
		balanced.entities	   = &teamEntities;
		testFile_t teamMap;
		Check( WriteMap( bsp, 0, teamMap, balanced, report ), "team trigger export" );
		teamMap.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( teamMap.bytes.Ptr( ) );
		Check( strstr( text, "\"teambalance\" \"1\"" ) && strstr( text, "\"source_target3\" \"winRed\"" ) &&
				   strstr( text, "\"source_target4\" \"winBlue\"" ),
			   "missing Siege control targets" );
	}
	mapScriptRunner_t relic = { };
	relic.siegeItem			= true;
	relic.sourceEntity		= 3;
	idStr::Copynz( relic.placedModel, "models/jk3/crystal.md3", sizeof( relic.placedModel ) );
	idStr::Copynz( relic.siegeIcon, "textures/jk3/crystal", sizeof( relic.siegeIcon ) );
	mapSettings_t carried	  = arena;
	carried.assetNamespace	  = "jk3";
	carried.campaignModelStem = "sample";
	carried.scriptRunners	  = &relic;
	carried.scriptRunnerCount = 1;
	testFile_t itemMap;
	Check( WriteMap( bsp, 0, itemMap, carried, report ), "Siege item export" );
	itemMap.bytes.Append( 0 );
	const char *itemText = reinterpret_cast<const char *>( itemMap.bytes.Ptr( ) );
	Check( strstr( itemText, "\"classname\" \"siege_item\"" ) &&
			   strstr( itemText, "\"source_targetname\" \"crystal\"" ) &&
			   strstr( itemText, "\"source_target4\" \"accept\"" ) &&
			   strstr( itemText, "\"source_target6\" \"return\"" ) && strstr( itemText, "\"health\" \"25\"" ) &&
			   strstr( itemText, "\"canpickup\" \"1\"" ) && strstr( itemText, "\"healingclass\" \"Medic\"" ) &&
			   strstr( itemText, "\"icon\" \"textures/jk3/crystal\"" ) &&
			   strstr( itemText, "\"deathfx\" \"mp/crystal\"" ) &&
			   strstr( itemText, "\"mtr_arrow_w\" \"textures/jk3/sample_siege_radar/arrow_w\"" ),
		   "Siege item lost delivery links, field precedence, repair or radar media" );
	actorTrigger.triggerCallback = false;
	mapScriptRunner_t use		 = { };
	use.arenaRunner				 = true;
	use.sourceEntity			 = 2;
	use.runOnActivator			 = true;
	use.inactive				 = true;
	use.count					 = -1;
	use.delay					 = 0.125f;
	use.wait					 = 0.75f;
	arena.scriptRunners			 = &use;
	testFile_t activatorMap;
	Check( WriteMap( bsp, 0, activatorMap, arena, report ), "arena activator runner export" );
	activatorMap.bytes.Append( 0 );
	const char *activator = reinterpret_cast<const char *>( activatorMap.bytes.Ptr( ) );
	Check( strstr( activator, "\"arena_script\" \"1\"" ) && strstr( activator, "\"classname\" \"script_runner\"" ) &&
			   strstr( activator, "\"function\" \"jk3::icarus_runner_2\"" ) &&
			   strstr( activator, "\"source_parm1\" \"+3\"" ) &&
			   strstr( activator, "\"count\" \"-1\"\n\"delay\" \"0.125\"\n\"wait\" \"0.75\"\n\"inactive\" \"1\"" ) &&
			   strstr( activator, "\"run_on_activator\" \"1\"" ),
		   "Arena runner lost activator dispatch or reuse timing" );
	use			   = { };
	use.worldSpawn = true;
	use.count	   = 1;
	testFile_t worldMap;
	Check( WriteMap( bsp, 0, worldMap, arena, report ), "arena world runner export" );
	worldMap.bytes.Append( 0 );
	const char *worldRunner = reinterpret_cast<const char *>( worldMap.bytes.Ptr( ) );
	Check( strstr( worldRunner, "\"arena_script\" \"1\"" ) && strstr( worldRunner, "\"world_spawn\" \"1\"" ) &&
			   strstr( worldRunner, "\"function\" \"jk3::icarus_runner_0\"" ) &&
			   !strstr( worldRunner, "\"spawn_function\"" ),
		   "Arena world spawn must have one dedicated runner" );
	settings.entities		  = priorEntities;
	actorTrigger.sourceEntity = 41;
	memcpy( actorTrigger.relayTarget, "cinematic2_spawner", sizeof( "cinematic2_spawner" ) );

	actorTrigger.triggerFlags	  = 2048;
	actorTrigger.wait			  = 2;
	actorTrigger.delay			  = 0.25f;
	actorTrigger.triggerExitDelay = 0.5f;
	memcpy( actorTrigger.triggerExitTarget, "clear", sizeof( "clear" ) );
	testFile_t clearOutput;
	Check( WriteMap( bsp, 0, clearOutput, settings, report ), "Multiple trigger export failed" );
	clearOutput.bytes.Append( 0 );
	const char *clearMap = reinterpret_cast<const char *>( clearOutput.bytes.Ptr( ) );
	Check( strstr( clearMap, "\"delay\" \"0.25\"\n\"source_spawnflags\" \"2048\"" ) &&
			   strstr( clearMap, "\"exit_target\" \"clear\"\n\"exit_delay\" \"0.5\"" ),
		   "Delay, MULTIPLE and clear must coexist" );

	mapScriptRunner_t receiver = { };
	receiver.sourceEntity	   = 83;
	receiver.worldBrush		   = true;
	receiver.usableModel	   = 1;
	receiver.brushFlags		   = 64;
	receiver.brushHealth	   = 40;
	receiver.shaderFrames	   = true;
	receiver.shaderEndFrame	   = 1;
	receiver.wait			   = 0.25f;
	receiver.usableCallback	   = true;
	memcpy( receiver.relayTarget, "open", sizeof( "open" ) );
	memcpy( receiver.brushTarget2, "close", sizeof( "close" ) );
	settings.scriptRunners = &receiver;
	testFile_t receiverOutput;
	Check( WriteMap( bsp, 0, receiverOutput, settings, report ), "Usable receiver export failed" );
	receiverOutput.bytes.Append( 0 );
	const char *receiverText = reinterpret_cast<const char *>( receiverOutput.bytes.Ptr( ) );
	Check( strstr( receiverText, "\"classname\" \"world_usable\"" ) &&
			   strstr( receiverText, "\"shader_frames\" \"1\"\n\"anim_end\" \"1\"" ) &&
			   strstr( receiverText, "\"source_classname\" \"func_usable\"\n\"source_spawnflags\" \"64\"" ) &&
			   strstr( receiverText, "\"source_target\" \"open\"\n\"source_target2\" \"close\"\n\"wait\" \"0.25\"" ) &&
			   strstr( receiverText, "\"health\" \"40\"" ) &&
			   strstr( receiverText, "\"function\" \"icarus_runner_83\"" ),
		   "Usable receiver lost outputs, health, flags or callback" );
	for ( int variant = 0; variant < 3; ++variant ) {
		mapScriptRunner_t wall		  = { };
		wall.sourceEntity			  = 102;
		wall.worldBrush				  = true;
		wall.wallBrush				  = true;
		wall.playerUseBrush			  = true;
		wall.usableModel			  = 1;
		wall.brushFlags				  = 65;
		wall.origin[ 1 ]			  = 48;
		mapSettings_t wallSettings	  = settings;
		wallSettings.jk2Campaign	  = variant == 0;
		wallSettings.academyScene	  = variant != 0;
		wallSettings.multiplayerArena = variant == 2;
		wallSettings.scriptRunners	  = &wall;
		testFile_t wallOutput;
		Check( WriteMap( bsp, 0, wallOutput, wallSettings, report ), "Wall conversion failed" );
		wallOutput.bytes.Append( 0 );
		const char *wallText = reinterpret_cast<const char *>( wallOutput.bytes.Ptr( ) );
		Check( strstr( wallText, "\"source_classname\" \"func_wall\"\n\"source_spawnflags\" \"65\"" ) &&
				   strstr( wallText, "\"player_use_brush\" \"1\"" ) && strstr( wallText, "\"hide\" \"0\"" ) &&
				   strstr( wallText, "\"origin\" \"0 48 0\"" ) &&
				   ( strstr( wallText, "\"KeepContents\" \"1\"" ) != NULL ) == ( variant == 1 ),
			   "Wall start-off discarded original contents or pivot" );
	}
	receiver.staticBrush   = true;
	receiver.brushFlags	   = 16;
	receiver.scriptedMover = true;
	testFile_t staticOutput;
	Check( WriteMap( bsp, 0, staticOutput, settings, report ), "Scripted static brush export failed" );
	staticOutput.bytes.Append( 0 );
	const char *staticText = reinterpret_cast<const char *>( staticOutput.bytes.Ptr( ) );
	Check( strstr( staticText, "\"classname\" \"func_mover\"" ) &&
			   strstr( staticText, "\"source_classname\" \"func_static\"\n\"source_spawnflags\" \"16\"" ),
		   "Scripted static brush lost native mover ownership" );

	mapScriptRunner_t confirm = { };
	confirm.sourceEntity	  = 266;
	confirm.triggerModel	  = 1;
	confirm.alwaysOnUseBrush  = true;
	confirm.wait			  = 0.3f;
	memcpy( confirm.targetName, "red_code_panel", sizeof( "red_code_panel" ) );
	memcpy( confirm.relayTarget, "run_red_combo", sizeof( "run_red_combo" ) );
	settings.scriptRunners = &confirm;
	testFile_t confirmOutput;
	Check( WriteMap( bsp, 0, confirmOutput, settings, report ), "Post confirmation brush export failed" );
	confirmOutput.bytes.Append( 0 );
	const char *confirmMap = reinterpret_cast<const char *>( confirmOutput.bytes.Ptr( ) );
	Check( strstr( confirmMap, "\"classname\" \"func_static\"\n\"name\" \"q3_confirm_panel_266\"" ) != NULL &&
			   strstr( confirmMap, "\"use_cooldown_ms\" \"300\"" ) != NULL &&
			   strstr( confirmMap, "\"source_targetname\" \"red_code_panel\"" ) != NULL &&
			   strstr( confirmMap, "\"source_target\" \"run_red_combo\"" ) != NULL &&
			   strstr( confirmMap, "/solid_translucent\"" ) != NULL,
		   "Post confirmation brush must retain its aliases, cooldown and invisible solid hull" );

	mapScriptRunner_t exitField[ 2 ] = { };
	exitField[ 0 ].sourceEntity		 = 281;
	exitField[ 0 ].usableModel		 = 1;
	exitField[ 1 ].sourceEntity		 = 1845;
	exitField[ 1 ].stageLoopSpeaker	 = true;
	for ( int i = 0; i < 2; ++i ) {
		memcpy( exitField[ i ].targetName, "exit_force_field", sizeof( "exit_force_field" ) );
	}
	memcpy( exitField[ 1 ].cockpitSound, "sound/jk2/field_loop", sizeof( "sound/jk2/field_loop" ) );
	settings.campaignModelStem = "fixture";
	settings.scriptRunners	   = exitField;
	settings.scriptRunnerCount = 2;
	testFile_t exitFieldOutput;
	Check( WriteMap( bsp, 0, exitFieldOutput, settings, report ), "Post exit force field export failed" );
	exitFieldOutput.bytes.Append( 0 );
	const char *fieldMap = reinterpret_cast<const char *>( exitFieldOutput.bytes.Ptr( ) );
	Check( strstr( fieldMap, "\"name\" \"q3_usable_281\"\n\"clipmodel\" \"q3_usable_clip_281\"" ) != NULL &&
			   strstr( fieldMap, "\"hide\" \"0\"\n\"source_targetname\" \"exit_force_field\"" ) != NULL &&
			   strstr( fieldMap, "\"name\" \"q3_stage_speaker_1845\"" ) != NULL &&
			   strstr( fieldMap, "\"source_targetname\" \"exit_force_field\"\n\"s_shader\" "
								 "\"sound/jk2/field_loop\"\n\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"0\"" ) != NULL,
		   "Post exit force field and its autostart speaker must share the authored toggle alias" );
	exitField[ 0 ].sourceEntity = 310;
	memcpy( exitField[ 0 ].targetName, "core_control_shield", sizeof( "core_control_shield" ) );
	settings.scriptRunnerCount = 1;
	testFile_t coreFieldOutput;
	Check( WriteMap( bsp, 0, coreFieldOutput, settings, report ), "Post core shield export failed" );
	coreFieldOutput.bytes.Append( 0 );
	const char *coreFieldMap = reinterpret_cast<const char *>( coreFieldOutput.bytes.Ptr( ) );
	Check( strstr( coreFieldMap, "\"name\" \"q3_usable_310\"\n\"clipmodel\" \"q3_usable_clip_310\"" ) != NULL &&
			   strstr( coreFieldMap, "\"hide\" \"0\"\n\"source_targetname\" \"core_control_shield\"" ) != NULL,
		   "Post core shield lost its separate collision hull, visible start or toggle alias" );

	mapScriptRunner_t alarm = { };
	alarm.sourceEntity		= 326;
	alarm.cinematicAudio	= true;
	alarm.stageLoopSpeaker	= true;
	alarm.origin[ 0 ]		= 56;
	alarm.origin[ 1 ]		= 160;
	alarm.origin[ 2 ]		= 472;
	memcpy( alarm.targetName, "defense_alarm_sound", sizeof( "defense_alarm_sound" ) );
	memcpy( alarm.cockpitSound, "sound/jk2/perimeter_alarm", sizeof( "sound/jk2/perimeter_alarm" ) );
	settings.scriptRunners = &alarm;
	testFile_t alarmOutput;
	Check( WriteMap( bsp, 0, alarmOutput, settings, report ), "Post perimeter alarm export failed" );
	alarmOutput.bytes.Append( 0 );
	const char *alarmMap = reinterpret_cast<const char *>( alarmOutput.bytes.Ptr( ) );
	Check( strstr( alarmMap,
				   "\"classname\" \"speaker\"\n\"name\" \"q3_stage_speaker_326\"\n\"q3_source_entity\" \"326\"\n"
				   "\"source_targetname\" \"defense_alarm_sound\"\n\"s_shader\" \"sound/jk2/perimeter_alarm\"\n"
				   "\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"1\"\n\"s_global\" \"0\"\n"
				   "\"cinematic_speaker_loop\" \"1\"\n\"origin\" \"56 160 472\"" ) != NULL,
		   "Post perimeter alarm must be positional, loop on activation and start silent" );
	alarm.sourceEntity		   = 49;
	alarm.cinematicAudio	   = false;
	alarm.stageLoopSpeaker	   = false;
	alarm.sourceOneShotSpeaker = true;
	memcpy( alarm.targetName, "rotate_sound", sizeof( "rotate_sound" ) );
	testFile_t armSoundOutput;
	Check( WriteMap( bsp, 0, armSoundOutput, settings, report ), "Base arm sound export failed" );
	armSoundOutput.bytes.Append( 0 );
	const char *armSoundMap = reinterpret_cast<const char *>( armSoundOutput.bytes.Ptr( ) );
	Check( strstr( armSoundMap, "\"classname\" \"speaker\"\n\"name\" \"q3_source_speaker_49\"" ) != NULL &&
			   strstr( armSoundMap, "\"source_targetname\" \"rotate_sound\"" ) != NULL &&
			   strstr( armSoundMap, "\"s_looping\" \"0\"\n\"s_waitfortrigger\" \"1\"\n\"s_global\" \"0\"" ) != NULL &&
			   strstr( armSoundMap, "\"cinematic_speaker_loop\"" ) == NULL,
		   "Base arm speaker must be a triggered positional one-shot" );

	alarm.sourceEntity		  = 1779;
	alarm.sourceSpeakerGlobal = true;
	memcpy( alarm.targetName, "sound1", sizeof( "sound1" ) );
	testFile_t walkwayCue;
	Check( WriteMap( bsp, 0, walkwayCue, settings, report ), "Post walkway cue export failed" );
	walkwayCue.bytes.Append( 0 );
	const char *walkwayCueMap = reinterpret_cast<const char *>( walkwayCue.bytes.Ptr( ) );
	Check( strstr( walkwayCueMap, "\"name\" \"q3_source_speaker_1779\"" ) != NULL &&
			   strstr( walkwayCueMap, "\"source_targetname\" \"sound1\"" ) != NULL &&
			   strstr( walkwayCueMap, "\"s_looping\" \"0\"\n\"s_waitfortrigger\" \"1\"\n\"s_global\" \"1\"" ) != NULL,
		   "Post walkway cue must be a triggered global one-shot" );

	alarm.sourceEntity		  = 1843;
	alarm.sourceSpeakerGlobal = false;
	alarm.speakerOnActivator  = true;
	memcpy( alarm.targetName, "generator_force_field", sizeof( "generator_force_field" ) );
	testFile_t fieldCue;
	Check( WriteMap( bsp, 0, fieldCue, settings, report ), "Post force field cue export failed" );
	fieldCue.bytes.Append( 0 );
	const char *fieldCueMap = reinterpret_cast<const char *>( fieldCue.bytes.Ptr( ) );
	Check( strstr( fieldCueMap, "\"name\" \"q3_source_speaker_1843\"" ) != NULL &&
			   strstr( fieldCueMap, "\"s_looping\" \"0\"\n\"s_waitfortrigger\" \"1\"" ) != NULL &&
			   strstr( fieldCueMap, "\"speaker_on_activator\" \"1\"" ) != NULL &&
			   strstr( fieldCueMap, "\"cinematic_speaker_loop\"" ) == NULL,
		   "Post force field cue must play once on the activator" );

	mapScriptRunner_t hallTrail	   = { };
	hallTrail.sourceEntity		   = 1770;
	hallTrail.walkwayTrail		   = true;
	hallTrail.origin[ 0 ]		   = 1596;
	hallTrail.origin[ 1 ]		   = 2372;
	hallTrail.origin[ 2 ]		   = -544;
	hallTrail.walkwayTrailAim[ 0 ] = 356;
	hallTrail.walkwayTrailAim[ 1 ] = 2992;
	hallTrail.walkwayTrailAim[ 2 ] = -548;
	hallTrail.walkwayTrailEffect   = "effects/jk2/post_hall_trail";
	memcpy( hallTrail.targetName, "hall_trail", sizeof( "hall_trail" ) );
	settings.scriptRunners = &hallTrail;
	testFile_t hallTrailOutput;
	Check( WriteMap( bsp, 0, hallTrailOutput, settings, report ), "Post hall trail export failed" );
	hallTrailOutput.bytes.Append( 0 );
	const char *hallTrailMap = reinterpret_cast<const char *>( hallTrailOutput.bytes.Ptr( ) );
	Check( strstr( hallTrailMap, "\"classname\" \"post_hall_trail\"\n\"name\" \"q3_hall_trail_1770\"" ) != NULL &&
			   strstr( hallTrailMap, "\"source_targetname\" \"hall_trail\"\n\"origin\" \"1596 2372 -544\"\n"
									 "\"trail_aim\" \"356 2992 -548\"" ) != NULL &&
			   strstr( hallTrailMap, "\"fx_trail_pulse\" \"effects/jk2/post_hall_trail\"" ) != NULL,
		   "Post hall trail lost source alias, origin or independent aim point" );

	mapScriptRunner_t hint = { };
	hint.sourceEntity	   = 13;
	hint.triggerModel	   = 1;
	hint.triggerUse		   = true;
	hint.triggerFacing	   = true;
	hint.triggerYaw		   = 360;
	hint.wait			   = 2;
	memcpy( hint.targetName, "locked_trigger", sizeof( "locked_trigger" ) );
	memcpy( hint.triggerSound, "sound/jk2/locked_cue", sizeof( "sound/jk2/locked_cue" ) );
	settings.scriptRunners = &hint;
	testFile_t hintOutput;
	Check( WriteMap( bsp, 0, hintOutput, settings, report ), "sound-only trigger export failed" );
	hintOutput.bytes.Append( 0 );
	const char *hintMap = reinterpret_cast<const char *>( hintOutput.bytes.Ptr( ) );
	Check( strstr( hintMap, "\"source_targetname\" \"locked_trigger\"" ) != NULL &&
			   strstr( hintMap, "\"source_target\" \"\"\n\"wait\" \"2\"" ) != NULL &&
			   strstr( hintMap, "\"require_use\" \"1\"\n\"snd_trigger\" \"sound/jk2/locked_cue\"" ) != NULL &&
			   strstr( hintMap, "\"angleLimit\" \"60\"\n\"angleFacing\" \"360\"" ) != NULL,
		   "sound-only trigger lost its alias, cue, Use, facing or cooldown" );

	mapScriptRunner_t mouse[ 2 ] = { };
	mouse[ 0 ].sourceEntity		 = 644;
	mouse[ 0 ].actorSpawnCombat	 = true;
	mouse[ 0 ].actorCount		 = -1;
	memcpy( mouse[ 0 ].actorSpawnDef, "mouse_droid", sizeof( "mouse_droid" ) );
	memcpy( mouse[ 0 ].relayTarget, "nextmouse", sizeof( "nextmouse" ) );
	Check( mouse[ 0 ].AddBehavior( "spawn_function", "icarus_base_mouse_spawn" ), "mouse callback rejected" );
	mouse[ 0 ].actorYaw			 = 360;
	memcpy( mouse[ 0 ].targetName, "nextmouse", sizeof( "nextmouse" ) );
	memcpy( mouse[ 0 ].scriptTargetName, "mouse", sizeof( "mouse" ) );
	memcpy( mouse[ 0 ].sourceScript, "scripts/kejim_base/mouse_spawn.ibi",
			sizeof( "scripts/kejim_base/mouse_spawn.ibi" ) );
	mouse[ 1 ].sourceEntity	  = 645;
	mouse[ 1 ].triggerModel	  = 1;
	mouse[ 1 ].triggerNPCOnly = true;
	mouse[ 1 ].wait			  = 4.0f;
	memcpy( mouse[ 1 ].relayTarget, "mouse_door2", sizeof( "mouse_door2" ) );
	settings.scriptRunners	   = mouse;
	settings.scriptRunnerCount = 2;
	testFile_t mouseOutput;
	Check( WriteMap( bsp, 0, mouseOutput, settings, report ), "Base mouse circuit export failed" );
	mouseOutput.bytes.Append( 0 );
	const char *mouseMap = reinterpret_cast<const char *>( mouseOutput.bytes.Ptr( ) );
	Check( strstr( mouseMap, "\"classname\" \"combat_actor_spawner\"\n\"name\" \"q3_combat_actor_spawner_644\"" ) !=
				   NULL &&
			   strstr( mouseMap, "\"source_targetname\" \"nextmouse\"" ) &&
			   strstr( mouseMap, "\"spawn_actor_alias\" \"mouse\"" ) &&
			   strstr( mouseMap, "\"source_death_target\" \"nextmouse\"" ) &&
			   strstr( mouseMap, "\"def_spawn_actor\" \"mouse_droid\"" ) &&
			   strstr( mouseMap, "\"spawn_function\" \"icarus_base_mouse_spawn\"" ) != NULL &&
			   strstr( mouseMap, "\"spawn_count\" \"-1\"" ) &&
			   strstr( mouseMap, "\"name\" \"q3_trigger_645\"" ) != NULL &&
			   strstr( mouseMap, "\"source_target\" \"mouse_door2\"\n\"wait\" \"4\"" ) != NULL &&
			   strstr( mouseMap, "\"noClient\" \"1\"\n\"npc_touch\" \"1\"" ) != NULL,
		   "Base mouse circuit lost its actor alias, respawn callback or NPC-only door trigger" );
}

static void SetOfficerCarrier( mapScriptRunner_t &actor, const char *key ) {
	actor.actorSpawnCombat = true;
	actor.campaignCarrier  = true;
	idStr::Copynz( actor.actorSpawnDef, "base_security_officer", sizeof( actor.actorSpawnDef ) );
	idStr::Copynz( actor.keyMessage, key, sizeof( actor.keyMessage ) );
	idStr::Copynz( actor.placedModel, "models/jk2/key.lwo", sizeof( actor.placedModel ) );
	idStr::Copynz( actor.keyPickupSound, "fixture", sizeof( actor.keyPickupSound ) );
}

static void TestBaseSecurityBinding( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "Base security fixture source rejected" );
	mapScriptRunner_t entities[ 2 ] = { };
	entities[ 0 ].baseSecurityPanel = true;
	entities[ 0 ].sourceEntity		= 228;
	entities[ 0 ].origin[ 0 ]		= 64;
	entities[ 0 ].origin[ 1 ]		= 80;
	entities[ 0 ].origin[ 2 ]		= 40;
	memcpy( entities[ 0 ].relayTarget, "keydoor1", sizeof( "keydoor1" ) );
	SetOfficerCarrier( entities[ 1 ], "key1" );
	entities[ 1 ].actorSpawnOnStart = true;
	entities[ 1 ].sourceEntity = 229;
	entities[ 1 ].origin[ 0 ]  = 132;
	entities[ 1 ].origin[ 1 ]  = 148;
	entities[ 1 ].origin[ 2 ]  = 24;
	memcpy( entities[ 1 ].scriptTargetName, "ambush_io", sizeof( "ambush_io" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = entities;
	settings.scriptRunnerCount = 2;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "Base security map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"base_security_panel\"\n\"name\" \"q3_base_security_panel_228\"" ) != NULL &&
			   strstr( map, "\"security_key\" \"key1\"\n\"source_target\" \"keydoor1\"" ) != NULL &&
			   strstr( map, "\"origin\" \"64 80 40\"" ) != NULL &&
			   strstr( map, "\"def_spawn_actor\" \"base_security_officer\"" ) &&
			   strstr( map, "\"spawn_actor_alias\" \"ambush_io\"" ) &&
			   strstr( map, "\"message\" \"key1\"\n\"def_security_key\" \"campaign_key\"" ) &&
			   strstr( map, "\"spawn_on_start\" \"1\"" ) &&
			   strstr( map, "\"source_origin\" \"132 148 24\"\n\"origin\" \"132 148 24\"" ),
		   "Base security export must preserve the panel, door, officer and key identities" );
}

static void TestCameraAliases( ) {
	const char			  source[] = "{ classname worldspawn }\n"
									 "{ classname misc_camera target moving target2 sec_cam2 }\n";
	idList<unsigned char> bytes	   = EntityFixture( source, sizeof( source ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "camera target fixture" );
	mapScriptRunner_t runner  = { };
	runner.sourceEntity		  = 1;
	runner.securityCamera	  = true;
	runner.securityNextEntity = 2;
	memcpy( runner.securityAim, "moving", sizeof( "moving" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.entities		   = &entities;
	settings.scriptRunners	   = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "camera export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"source_target\" \"moving\"" ) && strstr( map, "\"source_target2\" \"sec_cam2\"" ) &&
			   !strstr( map, "security_aim_entity" ) && !strstr( map, "security_next_entity" ),
		   "camera bypassed dynamic target lookup" );
}

static void TestAdditionalBaseKeys( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "Base additional-key fixture source rejected" );
	mapScriptRunner_t runners[ 3 ] = { };
	runners[ 0 ].sourceEntity	   = 215;
	runners[ 0 ].securityKey	   = 2;
	runners[ 0 ].baseSecurityPanel = true;
	memcpy( runners[ 0 ].relayTarget, "keydoor2", sizeof( "keydoor2" ) );
	runners[ 1 ].sourceEntity = 208;
	SetOfficerCarrier( runners[ 1 ], "key3" );
	memcpy( runners[ 1 ].targetName, "lab_enemies", sizeof( "lab_enemies" ) );
	runners[ 2 ].sourceEntity		= 192;
	SetOfficerCarrier( runners[ 2 ], "key4" );
	Check( runners[ 2 ].AddBehavior( "spawn_function", "icarus_spawn_192" ), "key carrier callback" );
	memcpy( runners[ 2 ].targetName, "explosion_victims", sizeof( "explosion_victims" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = runners;
	settings.scriptRunnerCount = 3;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "Base additional-key map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"security_key\" \"key2\"\n\"security_inventory_name\" \"#str_981109\""
						"\n\"source_target\" \"keydoor2\"" ) != NULL &&
			   strstr( map, "\"message\" \"key3\"" ) && strstr( map, "\"source_targetname\" \"lab_enemies\"" ) &&
			   strstr( map, "\"message\" \"key4\"" ) && strstr( map, "\"spawn_function\" \"icarus_spawn_192\"" ) &&
			   strstr( map, "\"source_targetname\" \"explosion_victims\"" ) && !strstr( map, "\"spawn_on_start\"" ) &&
			   !strstr( map, "\"show_on_release\"" ),
		   "Base security conversion lost key identity or authored acquisition gates" );
}

static void TestScriptedCrystalModel( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "cutter crystal fixture BSP rejected" );
	mapScriptRunner_t runner = { };
	runner.sourceEntity		 = 149;
	runner.scriptedMover	 = true;
	memcpy( runner.scriptedModel, "models/jk2/base_cutter_crystal.lwo",
			sizeof( "models/jk2/base_cutter_crystal.lwo" ) );
	memcpy( runner.scriptTargetName, "cutter_crystal", sizeof( "cutter_crystal" ) );
	memcpy( runner.scriptedModelParms[ 0 ], "crystal_in", sizeof( "crystal_in" ) );
	memcpy( runner.scriptedModelParms[ 1 ], "crystal_out", sizeof( "crystal_out" ) );
	const float origin[ 3 ]		 = { -3968, -2016, -28 };
	const float bounds[ 2 ][ 3 ] = { { -12, -13, 1 }, { 12, 12, 258 } };
	memcpy( runner.origin, origin, sizeof( origin ) );
	memcpy( runner.scriptedModelBounds, bounds, sizeof( bounds ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "cutter crystal mover map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"func_mover\"\n\"name\" \"q3_mover_149\"" ) != NULL &&
			   strstr( map, "\"scripted_mover\" \"1\"\n\"solid\" \"1\"" ) != NULL &&
			   strstr( map, "\"source_script_targetname\" \"cutter_crystal\"" ) != NULL &&
			   strstr( map, "\"source_origin\" \"-3968 -2016 -28\"" ) != NULL &&
			   strstr( map, "\"source_parm1\" \"crystal_in\"\n\"source_parm2\" \"crystal_out\"" ) != NULL &&
			   strstr( map, "\"origin\" \"-3968 -2016 -28\"\n\"mins\" \"-12 -13 1\"\n\"maxs\" \"12 12 258\"" ) != NULL,
		   "cutter crystal export lost mover bounds, source alias or parameter tags" );

	mapScriptRunner_t sequence[ 2 ] = { runner, { } };
	sequence[ 0 ].sourceEntity		= 489;
	sequence[ 0 ].crystalPod		= true;
	sequence[ 0 ].origin[ 2 ]		= -112;
	memcpy( sequence[ 0 ].scriptTargetName, "cry01", sizeof( "cry01" ) );
	sequence[ 1 ].sourceEntity	  = 80;
	sequence[ 1 ].crystalCallback = true;
	sequence[ 1 ].excludedSkills  = 6;
	memcpy( sequence[ 1 ].targetName, "crystal_pains", sizeof( "crystal_pains" ) );
	settings.scriptRunners	   = sequence;
	settings.scriptRunnerCount = 2;
	testFile_t sequenceOutput;
	Check( WriteMap( bsp, 0, sequenceOutput, settings, report ), "crystal sequence map export failed" );
	sequenceOutput.bytes.Append( 0 );
	const char *sequenceMap = reinterpret_cast<const char *>( sequenceOutput.bytes.Ptr( ) );
	Check( strstr( sequenceMap, "\"source_script_targetname\" \"cry01\"" ) != NULL &&
			   strstr( sequenceMap, "\"source_mover_speed\" \"15\"\n\"health\" \"20\"" ) != NULL &&
			   strstr( sequenceMap, "\"mover_death_damage\" \"damage_crystal_pod\"" ) != NULL &&
			   strstr( sequenceMap, "\"allow_use_script_switch\"" ) == NULL &&
			   strstr( sequenceMap, "\"alternate_use_script\"" ) == NULL &&
			   strstr( sequenceMap, "\"spawn_excluded_skills\" \"6\"" ) != NULL,
		   "crystal pod export injected an unrelated callback or lost its native binding" );
}

static void TestShotSwitch( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "shot switch fixture BSP rejected" );
	mapScriptRunner_t runner	 = { };
	runner.sourceEntity			 = 189;
	runner.shotSwitch			 = true;
	const float origin[ 3 ]		 = { -640, -828, -28 };
	const float bounds[ 2 ][ 3 ] = { { -64, -4, -68 }, { 64, 4, 68 } };
	memcpy( runner.origin, origin, sizeof( origin ) );
	memcpy( runner.shotSwitchBounds, bounds, sizeof( bounds ) );
	memcpy( runner.relayTarget, "trig_field2", sizeof( "trig_field2" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "shot switch map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"breakable\"\n\"name\" \"q3_shot_switch_189\"" ) != NULL &&
			   strstr( map, "\"shot_switch\" \"1\"\n\"health\" \"1\"\n\"source_target\" \"trig_field2\"" ) != NULL &&
			   strstr( map, "\"origin\" \"-640 -828 -28\"\n\"mins\" \"-64 -4 -68\"\n\"maxs\" \"64 4 68\"" ) != NULL,
		   "shot switch lost its exact clip bounds, one-hit health or target" );
}

static void TestCoolantSteam( ) {
	fixture_t  fixture;
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname fx_runner origin \"0 0 0\" fxFile env/coolant targetname coolant target jet spawnflags 1 }\n"
		"{ classname fx_runner origin \"1 0 0\" fxFile pressurized_steam targetname coolant target jet }\n"
		"{ classname fx_runner origin \"2 0 0\" fxFile large_steam targetname hall_smoke target jet spawnflags 1 }\n"
		"{ classname info_notnull origin \"0 8 0\" targetname jet }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	entityView_t				entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "coolant steam fixture BSP rejected" );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   graphs[] = { { 1, "fx_runner", "effects/fixture/coolant" },
										{ 2, "fx_runner", "effects/fixture/pressure" },
										{ 3, "fx_runner", "effects/fixture/hall" } };
	for ( const mapVolumeCue_t &cue : graphs ) {
		cues.Append( cue );
	}
	mapSettings_t settings;
	settings.jk2Campaign = true;
	settings.entities	 = &entities;
	settings.volumeCues	 = &cues;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "coolant steam map export failed" );
	output.bytes.Append( 0 );
	const char *map	 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *fog	 = strstr( map, "\"name\" \"q3_fx_1\"" );
	const char *jet	 = strstr( map, "\"name\" \"q3_fx_2\"" );
	const char *hall = strstr( map, "\"name\" \"q3_fx_3\"" );
	Check( SwitchKey( fog, "\"fx_runner\" \"effects/fixture/coolant\"" ) &&
			   SwitchKey( fog, "\"source_targetname\" \"coolant\"" ) && SwitchKey( fog, "\"spawnflags\" \"1\"" ) &&
			   SwitchKey( jet, "\"fx_runner\" \"effects/fixture/pressure\"" ) &&
			   SwitchKey( jet, "\"source_targetname\" \"coolant\"" ) && SwitchKey( jet, "\"spawnflags\" \"0\"" ) &&
			   SwitchKey( hall, "\"fx_runner\" \"effects/fixture/hall\"" ) &&
			   SwitchKey( hall, "\"source_targetname\" \"hall_smoke\"" ) && SwitchKey( hall, "\"spawnflags\" \"1\"" ) &&
			   SwitchKey( fog, "\"aim_origin\" \"0 8 0\"" ) && SwitchKey( jet, "\"aim_origin\" \"0 8 0\"" ) &&
			   SwitchKey( hall, "\"aim_origin\" \"0 8 0\"" ) && !strstr( map, "\"classname\" \"func_fx\"" ),
		   "steam lost original runner graph, activation alias, start state or aim point" );
}

static void TestPostFuelPulseWriter( ) {
	fixture_t  fixture;
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname fx_runner origin \"1 0 0\" fxFile black_smoke2 targetname fuel_smoke target jet spawnflags 1 }\n"
		"{ classname fx_runner origin \"2 0 0\" fxFile env/mini_flamejet2 targetname fuel_smoke target jet "
		"spawnflags 5 soundSet flamejet_lp }\n"
		"{ classname fx_runner origin \"3 0 0\" fxFile env/mini_flamejet2 targetname fuel_pipe_fx target jet "
		"spawnflags 5 delay 2500 random 750 }\n"
		"{ classname fx_runner origin \"4 0 0\" fxFile env/mini_flamejet2 targetname fuel_pipe_fx target jet "
		"spawnflags 5 delay 3100 random 500 }\n"
		"{ classname fx_runner origin \"5 0 0\" fxFile env/mini_flamejet targetname broken_pipes_fx target jet "
		"spawnflags 5 soundSet flamejet_lp }\n"
		"{ classname info_notnull origin \"0 1 0\" targetname jet }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	entityView_t				entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "Post fuel fixture rejected" );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   bindings[] = {
		{ 1, "fx_runner", "effects/fixture/smoke" }, { 2, "fx_runner", "effects/fixture/jet" },
		{ 3, "fx_runner", "effects/fixture/jet" },	 { 4, "fx_runner", "effects/fixture/jet" },
		{ 5, "fx_runner", "effects/fixture/large" }, { 2, "snd_mid", "sound/fixture/loop" },
		{ 5, "snd_mid", "sound/fixture/loop" } };
	for ( const mapVolumeCue_t &cue : bindings ) {
		cues.Append( cue );
	}
	mapSettings_t settings;
	settings.jk2Campaign = true;
	settings.entities	 = &entities;
	settings.volumeCues	 = &cues;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "Post fuel runner export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	for ( int i = 1; i <= 5; ++i ) {
		char key[ 128 ];
		snprintf( key, sizeof( key ), "\"classname\" \"fx_runner\"\n\"name\" \"q3_fx_%d\"", i );
		const char *runner = strstr( map, key );
		snprintf( key, sizeof( key ), "\"fx_runner\" \"%s\"", bindings[ i - 1 ].shader );
		Check( SwitchKey( runner, key ) && SwitchKey( runner, "\"aim_origin\" \"0 1 0\"" ) &&
				   SwitchKey( runner, i == 1 ? "\"spawnflags\" \"1\"" : "\"spawnflags\" \"5\"" ) &&
				   !SwitchKey( runner, "\"fuel_pulse\"" ),
			   "Post fuel must use the aimed shared runner with damage only for the jets" );
		const bool loop = i == 2 || i == 5;
		Check( SwitchKey( runner, "\"soundSet\" \"flamejet_lp\"" ) == loop &&
				   SwitchKey( runner, "\"snd_mid\" \"sound/fixture/loop\"" ) == loop,
			   "fuel loop escaped its authored emitters" );
		if ( i == 3 || i == 4 ) {
			Check( SwitchKey( runner, i == 3 ? "\"delay\" \"2500\"" : "\"delay\" \"3100\"" ) &&
					   SwitchKey( runner, i == 3 ? "\"random\" \"750\"" : "\"random\" \"500\"" ),
				   "fuel pipe lost authored pulse interval or jitter" );
		} else {
			Check( !SwitchKey( runner, "\"delay\"" ) && !SwitchKey( runner, "\"random\"" ),
				   "fuel runner overrode the shared campaign cadence" );
		}
	}
}

static void TestFixedTargetBeam( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "fixed beam fixture BSP rejected" );
	mapScriptRunner_t beam = { };
	beam.sourceEntity	   = 1207;
	beam.fixedBeam		   = true;
	beam.fixedBeamDamage   = 20;
	beam.fixedBeamWait	   = 600;
	beam.fixedBeamRandom   = 300;
	memcpy( beam.targetName, "lasers_bad", sizeof( "lasers_bad" ) );
	const float endpoint[ 3 ] = { -3880, -1788, 40 };
	memcpy( beam.fixedBeamEndpoint, endpoint, sizeof( endpoint ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &beam;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "fixed beam map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"fixed_beam\"\n\"name\" \"q3_fixed_beam_1207\"" ) != NULL &&
			   strstr( map, "\"source_targetname\" \"lasers_bad\"" ) != NULL &&
			   strstr( map, "\"beam_damage\" \"20\"\n\"beam_wait_ms\" \"600\"" ) != NULL &&
			   strstr( map, "\"beam_random_ms\" \"300\"" ) != NULL &&
			   strstr( map, "\"beam_endpoint\" \"-3880 -1788 40\"" ) != NULL,
		   "fixed beam export lost its activation group, endpoint or authored timing" );
}

static void TestCampaignRunnerBeams( ) {
	fixture_t  fixture;
	const char source[] =
		"{ classname worldspawn }\n"
		"{ classname fx_runner origin \"1 0 0\" fxFile env/beam targetname info_beam_one target aim spawnflags 1 }\n"
		"{ classname fx_runner origin \"2 0 0\" fxFile env/electricity targetname generator_electricity "
		"target aim delay 1750 random 300 }\n"
		"{ classname fx_runner origin \"3 0 0\" fxFile env/huge_lightning targetname gen_fx "
		"target aim delay 500 random 200 spawnflags 1 }\n"
		"{ classname fx_runner origin \"4 0 0\" fxFile env/kejim_bolts targetname mousebolt target aim spawnflags 1 }\n"
		"{ classname fx_runner origin \"5 0 0\" fxFile env/huge_explosion targetname hall_floor2 spawnflags 2 }\n"
		"{ classname fx_runner origin \"6 0 0\" fxFile env/ion_cannon_explosion targetname generator_explosion1 "
		"spawnflags 3 }\n"
		"{ classname info_notnull origin \"0 1 0\" targetname aim }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	entityView_t				entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "beam runner fixture rejected" );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   bindings[] = { { 1, "fx_runner", "effects/fixture/core" },
										  { 2, "fx_runner", "effects/fixture/arc" },
										  { 3, "fx_runner", "effects/fixture/wide" },
										  { 4, "fx_runner", "effects/fixture/green" },
										  { 5, "fx_runner", "effects/fixture/huge" },
										  { 6, "fx_runner", "effects/fixture/ion" },
										  { 2, "fx_trace", "1" } };
	for ( const mapVolumeCue_t &cue : bindings ) {
		cues.Append( cue );
	}
	mapSettings_t settings;
	settings.jk2Campaign = true;
	settings.entities	 = &entities;
	settings.volumeCues	 = &cues;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "beam runner export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	for ( int i = 1; i <= 6; ++i ) {
		char key[ 128 ];
		snprintf( key, sizeof( key ), "\"classname\" \"fx_runner\"\n\"name\" \"q3_fx_%d\"", i );
		const char *runner = strstr( map, key );
		snprintf( key, sizeof( key ), "\"fx_runner\" \"%s\"", bindings[ i - 1 ].shader );
		Check( SwitchKey( runner, key ) && SwitchKey( runner, "\"aim_origin\" \"0 1 0\"" ) == ( i <= 4 ) &&
				   SwitchKey( runner, "\"fx_trace\" \"1\"" ) == ( i == 2 ) && !SwitchKey( runner, "\"beam_damage\"" ) &&
				   !SwitchKey( runner, "\"def_damage\"" ),
			   "runner lost its graph, endpoint owner or visual-only policy" );
		const int flags[] = { 1, 0, 1, 1, 2, 3 };
		snprintf( key, sizeof( key ), "\"spawnflags\" \"%d\"", flags[ i - 1 ] );
		Check( SwitchKey( runner, key ), "beam or explosion lost its STARTOFF or ONESHOT policy" );
		if ( i == 2 || i == 3 ) {
			Check( SwitchKey( runner, i == 2 ? "\"delay\" \"1750\"" : "\"delay\" \"500\"" ) &&
					   SwitchKey( runner, i == 2 ? "\"random\" \"300\"" : "\"random\" \"200\"" ),
				   "generator lost authored pulse interval or jitter" );
		}
	}
}

static void TestMovingTargetBeam( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "moving beam fixture BSP rejected" );
	mapScriptRunner_t  records[ 2 ]			= { };
	mapScriptRunner_t &train				= records[ 0 ];
	train.sourceEntity						= 1221;
	train.beamTrainCount					= 2;
	train.beamTrainCorners[ 0 ].speed		= 30;
	train.beamTrainCorners[ 0 ].wait		= 2;
	train.beamTrainCorners[ 0 ].flags		= 4;
	train.beamTrainCorners[ 1 ].speed		= 10;
	train.beamTrainCorners[ 1 ].origin[ 0 ] = 32;
	memcpy( train.beamTrainCorners[ 0 ].fire, "door_corner", sizeof( "door_corner" ) );
	memcpy( train.targetName, "moving_laser_end2", sizeof( "moving_laser_end2" ) );
	mapScriptRunner_t &beam = records[ 1 ];
	beam.sourceEntity		= 1209;
	beam.fixedBeam			= true;
	memcpy( beam.targetName, "lasers_bad", sizeof( "lasers_bad" ) );
	memcpy( beam.movingBeamTarget, train.targetName, sizeof( "moving_laser_end2" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = records;
	settings.scriptRunnerCount = 2;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "moving beam map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"moving_beam_target\"\n\"name\" \"q3_beam_target_moving_laser_end2\"" ) !=
				   NULL &&
			   strstr( map, "\"train_count\" \"2\"\n\"train_loop\" \"0\"\n\"train_start_on\" \"0\"" ) != NULL &&
			   strstr( map, "\"train_speed_0\" \"30\"\n\"train_fire_0\" \"door_corner\"" ) != NULL &&
			   strstr( map, "\"train_wait_0\" \"2\"\n\"train_flags_0\" \"4\"" ) != NULL &&
			   strstr( map, "\"train_wait_1\"" ) == NULL &&
			   strstr( map, "\"train_corner_1\" \"32 0 0\"\n\"train_speed_1\" \"10\"" ) != NULL &&
			   strstr( map, "\"beam_target_alias\" \"moving_laser_end2\"" ) != NULL &&
			   strstr( map, "\"train_fire_1\"" ) == NULL && strstr( map, "\"beam_endpoint\"" ) == NULL,
		   "moving beam lost path order, departure outputs or live endpoint alias" );
}

static void TestKejimArmedJanModel( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "Post Jan fixture source rejected" );
	mapScriptRunner_t actor	 = { };
	actor.sourceEntity		 = 347;
	actor.actorKind			 = MAP_ACTOR_JAN_ARMED_READY;
	memcpy( actor.scriptTargetName, "jan", sizeof( "jan" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &actor;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "Post booth Jan export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"name\" \"q3_jan_347\"" ) != NULL && strstr( map, "\"model\" \"jan_armed_model\"" ) != NULL &&
			   strstr( map, "\"action_rangedAttack_anim\" \"ranged_attack\"" ) != NULL,
		   "Scripted Jan must retain her armed model" );
}

static void TestKejimPostExit( ) {
	fixture_t	   fixture;
	const char	   stub[]	 = "{\"classname\" \"fixture\"}";
	const char	   exit[]	 = "{\"classname\" \"target_level_change\" \"targetname\" \"to_kejim_base\" "
							   "\"mapname\" \"kejim_base\" \"origin\" \"4 -12 36\"}";
	const char	   trigger[] = "{\"model\" \"*118\" \"classname\" \"trigger_once\" "
							   "\"spawnflags\" \"1\" \"target\" \"to_kejim_base\"}";
	const int	   stubBytes = 5 * ( sizeof( stub ) - 1 );
	const int	   exitBytes = sizeof( exit ) - 1;
	unsigned char *text		 = fixture.Allocate( LUMP_ENTITIES, stubBytes + exitBytes + sizeof( trigger ) );
	for ( int i = 0; i < 5; ++i ) {
		memcpy( text + i * ( sizeof( stub ) - 1 ), stub, sizeof( stub ) - 1 );
	}
	memcpy( text + stubBytes, exit, exitBytes );
	memcpy( text + stubBytes + exitBytes, trigger, sizeof( trigger ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) && IsKejimPostExit( entities ),
		   "authored Post exit pair must accept a different source position" );
	text[ stubBytes + exitBytes + 12 ] = '9';
	bytes							   = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) && IsKejimPostExit( entities ),
		   "Post exit must survive brush model renumbering" );
	text[ stubBytes + exitBytes + sizeof( trigger ) - 4 ] = 'x';
	bytes												  = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) && !IsKejimPostExit( entities ),
		   "Post exit accepted an unrelated trigger target" );
	text[ stubBytes + exitBytes + sizeof( trigger ) - 4 ] = 'e';
	bytes												  = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "restore exit pair" );
	mapScriptRunner_t runner = { };
	runner.sourceEntity		 = 5;
	memcpy( runner.targetName, "to_kejim_base", sizeof( "to_kejim_base" ) );
	memcpy( runner.nextMap, "q3convert/explicit_base", sizeof( "q3convert/explicit_base" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &runner;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "authored Post exit native map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"post_exit\"\n\"name\" \"q3_exit_5\"" ) != NULL &&
			   strstr( map, "\"source_targetname\" \"to_kejim_base\"" ) != NULL &&
			   strstr( map, "\"nextMap\" \"q3convert/explicit_base\"" ) != NULL &&
			   strstr( map, "artus_mine" ) == NULL && !strstr( map, "\"spawntarget\"" ),
		   "Post exit lost its explicit native destination or source identity" );
	idStr::Copynz( runner.exitSpawnTarget, "landing", sizeof( runner.exitSpawnTarget ) );
	testFile_t named;
	Check( WriteMap( bsp, 0, named, settings, report ), "named exit export failed" );
	named.bytes.Append( 0 );
	const char *namedMap = reinterpret_cast<const char *>( named.bytes.Ptr( ) );
	Check( strstr( namedMap, "\"source_targetname\" \"to_kejim_base\"" ) &&
			   strstr( namedMap, "\"spawntarget\" \"landing\"" ) && !strstr( namedMap, "\"spawn_target\"" ),
		   "exit confused its activation name with the incoming destination" );
	memcpy( runner.nextMap, "+ingameMissionSelect", sizeof( "+ingameMissionSelect" ) );
	memcpy( runner.tierStory, "++", sizeof( "++" ) );
	memcpy( runner.storyHead, "luke", sizeof( "luke" ) );
	memcpy( runner.weaponMenu, "1", sizeof( "1" ) );
	memcpy( runner.exitFlags, "2", sizeof( "2" ) );
	testFile_t menu;
	Check( WriteMap( bsp, 0, menu, settings, report ), "menu exit export failed" );
	menu.bytes.Append( 0 );
	const char *textMenu = reinterpret_cast<const char *>( menu.bytes.Ptr( ) );
	Check( !strstr( textMenu, "\"spawntarget\"" ) && strstr( textMenu, "\"nextMap\" \"+ingameMissionSelect\"" ) &&
			   strstr( textMenu, "\"tier_storyinfo\" \"++\"" ) && strstr( textMenu, "\"storyhead\" \"luke\"" ) &&
			   strstr( textMenu, "\"weapon_menu\" \"1\"" ) && strstr( textMenu, "\"spawnflags\" \"2\"" ),
		   "menu exit metadata changed" );
}

static void TestMaglockWriter( ) {
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "maglock fixture BSP rejected" );
	mapScriptRunner_t lock = { };
	lock.maglock		   = true;
	lock.sourceEntity	   = 217;
	lock.actorYaw		   = 360;
	memcpy( lock.relayTarget, "m2", sizeof( "m2" ) );
	memcpy( lock.placedModel, "models/jk2/door_lock.lwo", sizeof( "models/jk2/door_lock.lwo" ) );
	memcpy( lock.breakableSound, "sound/jk2/lock_explosion", sizeof( "sound/jk2/lock_explosion" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &lock;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "maglock export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"misc_maglock\"\n\"name\" \"q3_maglock_217\"" ) != NULL &&
			   strstr( map, "\"model\" \"models/jk2/door_lock.lwo\"" ) != NULL &&
			   strstr( map, "\"source_target\" \"m2\"" ) != NULL &&
			   strstr( map, "\"snd_break\" \"sound/jk2/lock_explosion\"" ) != NULL,
		   "maglock export lost its actor, model, target or sound" );
	lock.breakableSplashDamage = 21;
	lock.breakableSplashRadius = 64;
	lock.maglockEffect		   = true;
	memcpy( lock.targetName, "lock_a", sizeof( "lock_a" ) );
	idList<mapVolumeCue_t> cues;
	const mapVolumeCue_t   wrong = { 216, "fx_break", "effects/other" };
	const mapVolumeCue_t   blast = { 217, "fx_break", "effects/test/maglock" };
	cues.Append( wrong );
	cues.Append( blast );
	settings.volumeCues = &cues;
	for ( int variant = 0; variant < 3; ++variant ) {
		settings.jk2Campaign	  = variant == 0;
		settings.academyScene	  = variant != 0;
		settings.multiplayerArena = variant == 2;
		testFile_t converted;
		Check( WriteMap( bsp, 0, converted, settings, report ), "maglock variant export failed" );
		converted.bytes.Append( 0 );
		const char *text	 = reinterpret_cast<const char *>( converted.bytes.Ptr( ) );
		const bool	campaign = !settings.multiplayerArena;
		Check( strstr( text, "\"source_targetname\" \"lock_a\"" ) && strstr( text, "\"source_target\" \"m2\"" ) &&
				   !strstr( text, "effects/other" ) &&
				   ( strstr( text, "\"fx_break\" \"effects/test/maglock\"" ) != NULL ) == campaign &&
				   ( strstr( text, "\"snd_break\" \"sound/jk2/lock_explosion\"" ) != NULL ) == campaign &&
				   ( strstr( text, "\"splashDamage\" \"21\"" ) != NULL ) == campaign &&
				   ( strstr( text, "\"splashRadius\" \"64\"" ) != NULL ) == campaign,
			   "maglock receiver or campaign explosion fields crossed mode boundaries" );
	}
	settings.multiplayerArena = false;
	lock.maglockEffect		  = false;
	settings.volumeCues		  = NULL;
	lock.breakableSound[ 0 ]  = '\0';
	testFile_t silent;
	Check( WriteMap( bsp, 0, silent, settings, report ), "custom lock without explosion rejected" );
	silent.bytes.Append( 0 );
	const char *bare = reinterpret_cast<const char *>( silent.bytes.Ptr( ) );
	Check( !strstr( bare, "\"snd_break\"" ) && !strstr( bare, "\"fx_break\"" ),
		   "missing lock media produced empty keys" );
	lock.placedModel[ 0 ] = '\0';
	testFile_t incomplete;
	Check( !WriteMap( bsp, 0, incomplete, settings, report ), "maglock export accepted missing model" );
}

static void TestCockpitSpeaker( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "cockpit speaker fixture source rejected" );
	mapScriptRunner_t speaker = { };
	speaker.sourceEntity	  = 1742;
	memcpy( speaker.targetName, "cin1_sound1", sizeof( "cin1_sound1" ) );
	memcpy( speaker.cockpitSound, "sound/jk2/fixture_cue_0", sizeof( "sound/jk2/fixture_cue_0" ) );
	speaker.origin[ 0 ] = 4092;
	speaker.origin[ 1 ] = -1764;
	speaker.origin[ 2 ] = 58;
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &speaker;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "cockpit speaker map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"speaker\"\n\"name\" \"q3_cockpit_speaker_1742\"" ) != NULL &&
			   strstr( map, "\"source_targetname\" \"cin1_sound1\"" ) != NULL &&
			   strstr( map, "\"s_shader\" \"sound/jk2/fixture_cue_0\"" ) != NULL &&
			   strstr( map, "\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"0\"\n\"s_global\" \"0\"" ) != NULL &&
			   strstr( map, "\"origin\" \"4092 -1764 58\"" ) != NULL,
		   "cockpit speaker must export a positional autostart loop and preserve its cleanup alias" );
}

static void TestCinematic2Audio( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "cinematic2 audio fixture source rejected" );
	mapScriptRunner_t audio[ 4 ]  = { };
	const char		 *aliases[]	  = { "restart_music02", "music02", "cin2_bridgenoise2", "cin2_bridgenoise" };
	const int		  sourceIds[] = { 1, 37, 1716, 1717 };
	for ( int i = 0; i < 4; ++i ) {
		audio[ i ].sourceEntity		  = sourceIds[ i ];
		audio[ i ].cinematicAudio	  = true;
		audio[ i ].cinematicMusic	  = i < 2;
		audio[ i ].speakerOnActivator = i == 2;
		snprintf( audio[ i ].targetName, sizeof( audio[ i ].targetName ), "%s", aliases[ i ] );
		snprintf( audio[ i ].cockpitSound, sizeof( audio[ i ].cockpitSound ), "sound/jk2/audio_%d", i );
	}
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = audio;
	settings.scriptRunnerCount = 4;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "cinematic2 audio map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	for ( int i = 0; i < 4; ++i ) {
		const char *namePrefix = i < 2 ? "q3_cinematic_music_" : "q3_cinematic_speaker_";
		const char *classname  = i < 2 ? "cinematic_music" : "speaker";
		char		header[ 128 ];
		snprintf( header, sizeof( header ), "\"classname\" \"%s\"\n\"name\" \"%s%d\"", classname, namePrefix,
				  sourceIds[ i ] );
		const char *entity = strstr( map, header );
		Check( entity != NULL, "cinematic2 native audio classname and source name must match" );
		if ( entity == NULL ) {
			continue;
		}
		const char *end = strchr( entity, '}' );
		char		body[ 1024 ];
		Check( end != NULL && size_t( end - entity ) < sizeof( body ), "cinematic2 audio entity must close" );
		if ( end == NULL || size_t( end - entity ) >= sizeof( body ) ) {
			continue;
		}
		memcpy( body, entity, end - entity );
		body[ end - entity ] = '\0';
		char alias[ 128 ];
		snprintf( alias, sizeof( alias ), "\"source_targetname\" \"%s\"", aliases[ i ] );
		char sound[ 128 ];
		snprintf( sound, sizeof( sound ), "\"s_shader\" \"sound/jk2/audio_%d\"", i );
		Check( strstr( body, alias ) != NULL && strstr( body, sound ) != NULL &&
				   strstr( body, "\"s_waitfortrigger\" \"1\"" ) != NULL &&
				   strstr( body, "\"cinematic\" \"1\"" ) != NULL &&
				   ( strstr( body, "\"s_looping\" \"1\"\n\"s_waitfortrigger\" \"1\"\n\"s_global\" \"0\"" ) != NULL ) ==
					   ( i >= 2 ) &&
				   ( strstr( body, "\"cinematic_speaker_loop\" \"1\"" ) != NULL ) == ( i >= 2 ) &&
				   ( strstr( body, "\"speaker_on_activator\" \"1\"" ) != NULL ) == ( i == 2 ),
			   "cinematic2 audio must preserve exact alias, trigger state and activator mode" );
	}
}

static void TestCinematicLookPoint( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "look-point fixture source rejected" );
	mapScriptRunner_t marker = { };
	marker.lookPoint		 = true;
	marker.sourceEntity		 = 1399;
	memcpy( marker.targetName, "kyle_focus1", sizeof( "kyle_focus1" ) );
	marker.origin[ 0 ] = 4134;
	marker.origin[ 1 ] = -1730;
	marker.origin[ 2 ] = 26;
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &marker;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "look-point map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"info_map_marker\"\n\"name\" \"q3_look_point_1399\"" ) != NULL &&
			   strstr( map, "\"hide\" \"1\"\n\"solid\" \"0\"" ) != NULL &&
			   strstr( map, "\"source_targetname\" \"kyle_focus1\"" ) != NULL &&
			   strstr( map, "\"origin\" \"4134 -1730 26\"" ) != NULL && strstr( map, "\"ref_tag\"" ) == NULL,
		   "look point must preserve its alias and position as a hidden non-solid receiver" );
}

static void TestCombatPointMap( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "combat-point fixture source rejected" );
	mapScriptRunner_t marker = { };
	marker.combatPoint		 = true;
	marker.combatPointFlags	 = 1;
	marker.sourceEntity		 = 42;
	marker.origin[ 0 ]		 = 24;
	marker.origin[ 1 ]		 = -10;
	marker.origin[ 2 ]		 = 16;
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &marker;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "combat-point map export failed" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"classname\" \"info_map_marker\"\n\"name\" \"q3_combat_point_42\"" ) != NULL &&
			   strstr( map, "\"hide\" \"1\"\n\"solid\" \"0\"\n\"noclipmodel\" \"1\"" ) != NULL &&
			   strstr( map, "\"q3_source_entity\" \"42\"\n\"combat_point\" \"1\"\n\"spawnflags\" \"1\"" ) != NULL &&
			   strstr( map, "\"origin\" \"24 -10 16\"" ) != NULL,
		   "combat point must retain source identity, authored coordinates and duck flag without collision" );
}

static void TestPlacedModelMap( ) {
	fixture_t	   fixture;
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 6 * 16 );
	unsigned char *sides  = fixture.Allocate( LUMP_BRUSH_SIDES, 6 * 12 );
	for ( int i = 0; i < 6; ++i ) {
		PutFloat( planes + i * 16 + ( i / 2 ) * 4, ( i & 1 ) != 0 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, 16.0f );
		PutInt( sides + i * 12, i );
		PutInt( sides + i * 12 + 8, -1 );
	}
	unsigned char *brush = fixture.Allocate( LUMP_BRUSHES, 12 );
	PutInt( brush + 4, 6 );
	unsigned char *models = fixture.Allocate( LUMP_MODELS, 2 * 40 );
	PutInt( models + 28, 1 );
	PutInt( models + 40 + 36, 1 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "placed model fixture source rejected" );
	mapScriptRunner_t props[ 2 ] = { };
	props[ 0 ].sourceEntity		 = 42;
	props[ 0 ].forceVisible		 = true;
	props[ 0 ].origin[ 0 ]		 = 96;
	props[ 0 ].origin[ 1 ]		 = -20;
	props[ 0 ].origin[ 2 ]		 = 7;
	props[ 0 ].placedAngles[ 1 ] = 90;
	props[ 0 ].placedSolid		 = true;
	const float bounds[ 2 ][ 3 ] = { { -8, -17, 0 }, { 10, 18, 32 } };
	memcpy( props[ 0 ].placedBounds, bounds, sizeof( bounds ) );
	memcpy( props[ 0 ].placedSource, "models/test/crate.md3", sizeof( "models/test/crate.md3" ) );
	memcpy( props[ 0 ].placedModel, "models/jk2/placed_crate.lwo", sizeof( "models/jk2/placed_crate.lwo" ) );
	props[ 1 ]				= props[ 0 ];
	props[ 1 ].sourceEntity = 43;
	props[ 1 ].forceVisible = false;
	props[ 1 ].placedSolid	= false;
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = props;
	settings.scriptRunnerCount = 2;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "placed model export failed" );
	output.bytes.Append( 0 );
	const char *text	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *solid	= strstr( text, "\"name\" \"q3_placed_model_42\"" );
	const char *scenery = strstr( text, "\"name\" \"q3_placed_model_43\"" );
	Check( solid && scenery && strstr( solid, "\"forcevisible\" \"1\"" ) && !strstr( scenery, "\"forcevisible\"" ),
		   "placed model lost its individual Sight hint" );
	const char *mins	= solid != NULL ? strstr( solid, "\"mins\" \"-8 -17 0\"" ) : NULL;
	const char *maxs	= solid != NULL ? strstr( solid, "\"maxs\" \"10 18 32\"" ) : NULL;
	Check( solid != NULL && scenery != NULL && mins != NULL && maxs != NULL && mins < scenery && maxs < scenery &&
			   strstr( solid, "\"solid\" \"1\"\n\"origin\" \"96 -20 7\"" ) != NULL &&
			   strstr( scenery, "\"solid\" \"0\"\n\"noclipmodel\" \"1\"" ) != NULL &&
			   strstr( scenery, "\"mins\"" ) == NULL && strstr( solid, "\"angle\"" ) == NULL &&
			   strstr( solid, "\"inline\"" ) == NULL,
		   "placed model changed authored bounds or turned its render pose into a structural/rotated clip" );
	props[ 0 ].placedModel[ 0 ] = '\0';
	testFile_t missing;
	Check( !WriteMap( bsp, 0, missing, settings, report ) && report.error == MAP_BAD_INPUT,
		   "placed model emitted a dangling native asset reference" );

	mapScriptRunner_t examiner = { };
	examiner.sourceEntity	   = 44;
	examiner.scriptedMover	   = true;
	examiner.usableModel	   = 1;
	memcpy( examiner.placedSource, "models/test/examiner.md3", sizeof( "models/test/examiner.md3" ) );
	memcpy( examiner.placedModel, "models/jk2/examiner.lwo", sizeof( "models/jk2/examiner.lwo" ) );
	memcpy( examiner.scriptTargetName, "bed1_model", sizeof( "bed1_model" ) );
	settings.campaignModelStem = "fixture";
	settings.scriptRunners	   = &examiner;
	settings.scriptRunnerCount = 1;
	testFile_t moverOutput;
	Check( WriteMap( bsp, 0, moverOutput, settings, report ), "placed brush mover export failed" );
	moverOutput.bytes.Append( 0 );
	const char *mover = reinterpret_cast<const char *>( moverOutput.bytes.Ptr( ) );
	Check( strstr( mover, "\"classname\" \"func_mover\"\n\"name\" \"q3_mover_44\"\n"
						  "\"clipmodel\" \"q3_usable_clip_44\"\n\"model\" \"models/jk2/examiner.lwo\"" ) != NULL &&
			   strstr( mover, "\"source_script_targetname\" \"bed1_model\"" ) != NULL &&
			   strstr( mover, "\"name\" \"q3_usable_clip_44\"\n\"model\" \"q3_usable_clip_44\"" ) != NULL &&
			   strstr( mover, "q3_placed_model_44" ) == NULL && strstr( mover, "_b1.lwo" ) == NULL,
		   "placed brush mover lost its native movement, visual model, or source brush collision" );
	examiner.placedModel[ 0 ] = '\0';
	testFile_t missingMover;
	Check( !WriteMap( bsp, 0, missingMover, settings, report ) && report.error == MAP_BAD_INPUT,
		   "placed brush mover emitted a missing visual model" );

	mapScriptRunner_t panel = { };
	panel.sourceEntity		= 45;
	panel.scriptedMover		= true;
	panel.hologram			= true;
	panel.usableModel		= 1;
	settings.scriptRunners	= &panel;
	testFile_t panelOutput;
	Check( WriteMap( bsp, 0, panelOutput, settings, report ), "hologram panel export failed" );
	panelOutput.bytes.Append( 0 );
	const char *panelMap = reinterpret_cast<const char *>( panelOutput.bytes.Ptr( ) );
	Check( strstr( panelMap, "\"name\" \"q3_mover_45\"\n\"model\" \"models/jk2/fixture_b1.lwo\"\n"
							 "\"solid\" \"0\"" ) != NULL &&
			   strstr( panelMap, "\"nopush\" \"1\"\n\"cinematic\" \"1\"" ) != NULL &&
			   strstr( panelMap, "q3_usable_clip_45" ) == NULL,
		   "hologram panel must move during cinematics without a collision model" );
}

static void TestRackMap( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "rack fixture source rejected" );
	mapScriptRunner_t rack = { };
	rack.sourceEntity	   = 63;
	rack.rackKind		   = MAP_RACK_AMMO;
	rack.rackFlags		   = 16 | 64;
	rack.excludedSkills	   = 1;
	memcpy( rack.placedSource, "models/map_objects/kejim/weaponsrung.md3",
			sizeof( "models/map_objects/kejim/weaponsrung.md3" ) );
	memcpy( rack.placedModel, "models/jk2/rack.lwo", sizeof( "models/jk2/rack.lwo" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.campaignModelStem = "fixture";
	settings.scriptRunners	   = &rack;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "ammo rack export failed" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "\"classname\" \"campaign_rack\"" ) && strstr( text, "\"not_easy\" \"1\"" ) &&
			   strstr( text, "\"def_goods0\" \"jk2_fixture_rack_4\"" ) &&
			   strstr( text, "\"def_goods1\" \"jk2_fixture_rack_8\"" ) && !strstr( text, "def_goods2" ) &&
			   strstr( text, "\"rack_pose0\" \"-8 7 0\"" ),
		   "no-fill rack has one cell and a medpac" );
	settings.academyScene	= true;
	settings.jk2Campaign	= false;
	settings.assetNamespace = "jk3";
	rack.rackFlags			= 63;
	testFile_t academy;
	Check( WriteMap( bsp, 0, academy, settings, report ), "Academy rack export failed" );
	academy.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( academy.bytes.Ptr( ) );
	Check( strstr( text, "\"def_goods3\" \"jk3_fixture_rack_7\"" ) &&
			   strstr( text, "\"def_goods4\" \"jk3_fixture_rack_1\"" ) &&
			   strstr( text, "\"def_goods5\" \"jk3_fixture_rack_8\"" ),
		   "Academy rack retains fourth ammo, weakest gun and medpac" );
}

static void TestCargoMap( ) {
	fixture_t  fixture;
	const char source[] = "{\n\"classname\" \"worldspawn\"\n}\n{\n\"classname\" \"misc_model_breakable\"\n"
						  "\"parm1\" \"4\"\n\"parm2\" \"200\"\n\"parm3\" \"switch_relay\"\n\"parm16\" \"end\"\n"
						  "\"health\" \"9\"\n\"gravity\" \"1\"\n}\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( source ) ), source, sizeof( source ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "cargo fixture source rejected" );
	mapScriptRunner_t cargo		 = { };
	cargo.sourceEntity			 = 1640;
	cargo.cargo					 = true;
	cargo.cargoDrops			 = 8;
	cargo.excludedSkills		 = 6;
	cargo.placedBounds[ 1 ][ 2 ] = 73;
	memcpy( cargo.placedModel, "models/jk2/cargo.lwo", sizeof( "models/jk2/cargo.lwo" ) );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = &cargo;
	settings.scriptRunnerCount = 1;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "cargo export failed" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "\"classname\" \"breakable_model\"\n\"name\" \"q3_cargo_1640\"" ) != NULL &&
			   strstr( text, "\"source_spawnflags\" \"8\"" ) != NULL &&
			   strstr( text, "\"maxs\" \"0 0 73\"\n\"not_medium\" \"1\"\n\"not_hard\" \"1\"" ) != NULL &&
			   strstr( text, "\"def_batteries\" \"cargo_battery\"" ) != NULL &&
			   strstr( text, "q3_cargo_drop_" ) == NULL,
		   "cargo must declare a battery without preplacing a pickup" );
	cargo.cargo				= false;
	cargo.cargoDrops		= 0;
	entityView_t entities;
	Check( entities.Open( bsp ), "switch entity data rejected" );
	settings.entities  = &entities;
	cargo.sourceEntity = 1;
	cargo.modelFrames  = 5;
	memcpy( cargo.actorUseFunction, "jk3::icarus_prop_use_1", sizeof( "jk3::icarus_prop_use_1" ) );
	memcpy( cargo.actorPainFunction, "jk3::icarus_prop_pain_1", sizeof( "jk3::icarus_prop_pain_1" ) );
	memcpy( cargo.actorDeathFunction, "jk3::icarus_prop_death_1", sizeof( "jk3::icarus_prop_death_1" ) );
	cargo.modelFlags		= 225;
	cargo.replacementMask	= 3;
	cargo.placedAngles[ 1 ] = 45;
	memcpy( cargo.sourceModelClass, "misc_model_breakable", sizeof( "misc_model_breakable" ) );
	memcpy( cargo.replacementStem, "models/jk3/switch_", sizeof( "models/jk3/switch_" ) );
	settings.jk2Campaign  = false;
	settings.academyScene = true;
	testFile_t campaign;
	Check( WriteMap( bsp, 0, campaign, settings, report ), "campaign model export failed" );
	campaign.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( campaign.bytes.Ptr( ) );
	Check( strstr( text, "\"model_use\" \"models/jk3/switch_1.lwo\"" ) &&
			   strstr( text, "\"model_broken\" \"models/jk3/switch_0.lwo\"" ) &&
			   strstr( text, "\"angles\" \"0 45 0\"" ),
		   "missing campaign model variants or rotation" );
	Check( strstr( text, "\"function\" \"jk3::icarus_prop_use_1\"" ) &&
			   strstr( text, "\"pain_function\" \"jk3::icarus_prop_pain_1\"" ) &&
			   strstr( text, "\"death_function\" \"jk3::icarus_prop_death_1\"" ) &&
			   strstr( text, "\"model_frames\" \"5\"" ) && strstr( text, "\"source_parm1\" \"4\"" ) &&
			   strstr( text, "\"source_parm2\" \"200\"" ) && strstr( text, "\"source_parm3\" \"switch_relay\"" ) &&
			   strstr( text, "\"source_parm16\" \"end\"" ),
		   "missing campaign model callbacks or parameters" );
	settings.multiplayerArena = true;
	testFile_t arena;
	Check( WriteMap( bsp, 0, arena, settings, report ), "arena model export failed" );
	arena.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( arena.bytes.Ptr( ) );
	Check( strstr( text, "\"classname\" \"arena_model\"" ) && strstr( text, "\"q3_spawnflags\" \"225\"" ) &&
			   strstr( text, "\"health\" \"9\"" ) && strstr( text, "\"gravity\" \"1\"" ) &&
			   !strstr( text, "icarus_prop_" ) && !strstr( text, "source_parm" ) && !strstr( text, "model_frames" ) &&
			   !strstr( text, "\"model_use\"" ) && !strstr( text, "\"model_broken\"" ),
		   "arena inherited campaign damage states" );
	settings.multiplayerArena = false;
	settings.entities		  = NULL;
	cargo.sourceEntity		  = 1640;
	cargo.modelFlags		  = 97;
	cargo.modelFrames		  = 0;
	memcpy( cargo.sourceModelClass, "misc_crystal_crate", sizeof( "misc_crystal_crate" ) );
	cargo.replacementMask = 0;
	testFile_t crystals;
	Check( WriteMap( bsp, 0, crystals, settings, report ), "crystal crate export failed" );
	crystals.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( crystals.bytes.Ptr( ) );
	Check( strstr( text, "\"health\" \"80\"" ) && strstr( text, "\"splashDamage\" \"40\"" ) &&
			   strstr( text, "\"splashRadius\" \"80\"" ),
		   "crystal crate destruction inherited pain damage" );
	memcpy( cargo.sourceModelClass, "misc_replicator_item", sizeof( "misc_replicator_item" ) );
	cargo.replacementMask  = 6;
	cargo.placedModel[ 0 ] = 0;
	testFile_t replicator;
	Check( WriteMap( bsp, 0, replicator, settings, report ), "replicator export failed" );
	replicator.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( replicator.bytes.Ptr( ) );
	Check( strstr( text, "\"model_choice6\" \"models/jk3/switch_6.lwo\"" ) && !strstr( text, "model_choice7" ),
		   "replicator must keep six choices" );
}

static void TestStructuralMap( ) {
	fixture_t	   fixture;
	unsigned char *leaves = fixture.Allocate( LUMP_LEAVES, 2 * 48 );
	PutInt( leaves, -1 );
	unsigned char *nodes = fixture.Allocate( LUMP_NODES, 72 );
	PutInt( nodes + 4, -2 );
	PutInt( nodes + 8, 1 );
	// The second split visits a tangent cell and a real cell using the same solid leaf.
	PutInt( nodes + 36 + 4, -1 );
	PutInt( nodes + 36 + 8, -1 );
	PutFloat( fixture.lumps[ LUMP_PLANES ].Ptr( ) + 12, 16 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "structural source rejected" );
	mapSettings_t settings;
	settings.structuralCells = true;
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ) && report.structuralBrushes == 1 &&
			   report.brushes == 0,
		   "solid leaf was not reconstructed independently of authored brushes" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "// source solid leaf 0" ) != NULL && strstr( text, "( 1 0 0 -16 )" ) != NULL,
		   "structural split plane has the wrong half-space" );
	settings.geometry.limits.maximumReferences = 2;
	testFile_t limited;
	Check( !WriteMap( bsp, 0, limited, settings, report ) && report.geometry.error == GEOMETRY_WORK_LIMIT,
		   "structural work budget ignored" );
}

static void TestProcAreas( ) {
	procAreaBounds_t bounds;
	const float		 first[ 3 ]			= { -12, 3, 4 };
	const float		 second[ 3 ]		= { 7, -5, 4 };
	const float		 invalidVertex[ 3 ] = { -20, strtof( "inf", NULL ), 8 };
	Check( !bounds.hasVertices && bounds.AddVertex( first ) && bounds.AddVertex( second ) &&
			   !bounds.AddVertex( invalidVertex ) && bounds.hasVertices && bounds.minimum[ 0 ] == -12 &&
			   bounds.minimum[ 1 ] == -5 && bounds.minimum[ 2 ] == 4 && bounds.maximum[ 0 ] == 7 &&
			   bounds.maximum[ 1 ] == 3 && bounds.maximum[ 2 ] == 4,
		   "native PROC vertex bounds mishandled an extremum or partially applied an invalid vertex" );

	idList<procAreaNode_t> source;
	source.SetNum( 2 );
	const procAreaNode_t root  = { { 1, 0, 0, -4 }, { 1, -1 } };
	const procAreaNode_t split = { { 0, 0, 1, -2 }, { -2, 0 } };
	source[ 0 ]				   = root;
	source[ 1 ]				   = split;
	bspSettings_t		 limits;
	procAreaDiagnostic_t diagnostic;
	uint64_t			 work = 2;
	procAreaView_t		 view;
	const double		 area0[ 3 ]	  = { 4, 0, 0 };
	const double		 area1[ 3 ]	  = { 5, 0, 3 };
	const double		 solid[ 3 ]	  = { 5, 0, 2 };
	const double		 invalid[ 3 ] = { 1e300, 0, 0 };
	Check( view.Adopt( source, 2, limits, work, diagnostic ) && source.Num( ) == 0 && work == 0 &&
			   diagnostic.depth == 2 && view.NodeCount( ) == 2 && view.AreaCount( ) == 2 && view.AreaAt( area0 ) == 0 &&
			   view.AreaAt( area1 ) == 1 && view.AreaAt( solid ) == procAreaView_t::SOLID &&
			   view.AreaAt( invalid ) == procAreaView_t::INVALID,
		   "native PROC ownership or halfspace tie rule changed" );
	source.SetNum( 2 );
	source[ 0 ]				  = root;
	source[ 1 ]				  = split;
	source[ 1 ].children[ 1 ] = 1;
	work					  = 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_BAD_TREE &&
			   source.Num( ) == 2 && view.AreaAt( area0 ) == procAreaView_t::INVALID,
		   "native PROC accepted a cycle" );
	source[ 1 ]				  = split;
	source[ 0 ].children[ 0 ] = -1;
	work					  = 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_BAD_TREE,
		   "native PROC accepted an unreachable node" );
	source[ 0 ]				  = root;
	source[ 1 ].children[ 0 ] = -3;
	work					  = 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_BAD_TREE,
		   "native PROC accepted an out-of-range area leaf" );
	source[ 1 ]			= split;
	limits.maximumDepth = 1;
	work				= 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_DEPTH_LIMIT,
		   "native PROC ignored its depth limit" );
	limits = bspSettings_t( );
	work   = 1;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_WORK_LIMIT,
		   "native PROC ignored its shared work budget" );
	limits.memoryLimit = 1;
	work			   = 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_MEMORY_LIMIT,
		   "native PROC ignored its memory budget" );
	limits			 = bspSettings_t( );
	int cancelAfter	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancelAfter;
	work			 = 2;
	Check( !view.Adopt( source, 2, limits, work, diagnostic ) && diagnostic.error == PROC_AREA_CANCELLED,
		   "native PROC ignored cancellation" );
	limits						= bspSettings_t( );
	const procAreaNode_t single = { { 0, 0, 0, 0 }, { -1, -1 } };
	source.SetNum( 1 );
	source[ 0 ] = single;
	work		= 1;
	Check( view.Adopt( source, 1, limits, work, diagnostic ) && view.AreaAt( area0 ) == 0 && view.AreaAt( area1 ) == 0,
		   "native dmap single-leaf sentinel did not resolve to area zero" );
}

static void TestProcVolume( ) {
	idList<procAreaNode_t> nodes;
	nodes.SetNum( 2 );
	const procAreaNode_t enter = { { 1, 0, 0, 0.5f }, { 1, -1 } };
	const procAreaNode_t leave = { { 1, 0, 0, -0.5f }, { -1, -2 } };
	nodes[ 0 ]				   = enter;
	nodes[ 1 ]				   = leave;
	bspSettings_t		 limits;
	procAreaDiagnostic_t diagnostic;
	uint64_t			 work = 100000;
	procAreaView_t		 view;
	Check( view.Adopt( nodes, 2, limits, work, diagnostic ), "native PROC slab did not load" );

	const double   start[ 3 ]	 = { -2, 0, 0 };
	const double   end[ 3 ]		 = { 2, 0, 0 };
	const double   boundary[ 3 ] = { -0.5, 0, 0 };
	procAreaExit_t exit;
	Check( view.FirstExit( start, end, 0, limits, work, exit, diagnostic ) && exit.hit && exit.area == 1 &&
			   exit.fraction == 0.375 && exit.normal[ 0 ] == 1 && exit.point[ 0 ] == -0.5,
		   "forward PROC segment did not return the first foreign span" );
	Check( view.FirstExit( end, start, 0, limits, work, exit, diagnostic ) && exit.hit && exit.area == 1 &&
			   exit.fraction == 0.375 && exit.normal[ 0 ] == -1 && exit.point[ 0 ] == 0.5,
		   "reverse PROC segment did not preserve the closest exit and oriented normal" );
	Check( view.FirstExit( start, boundary, 0, limits, work, exit, diagnostic ) && !exit.hit,
		   "touching a native split at the end of a segment counted as an exit" );
	Check( view.FirstExit( boundary, end, 0, limits, work, exit, diagnostic ) && exit.hit && exit.fraction == 0 &&
			   exit.normal[ 0 ] == 1,
		   "leaving the native split at the segment origin lost its normal" );
	Check( !view.FirstExit( start, end, 1, limits, work, exit, diagnostic ) && diagnostic.error == PROC_AREA_BAD_QUERY,
		   "PROC segment accepted an anchor in a different area" );

	double corners[ 8 ][ 3 ] = { { -2, -1, -1 }, { -2, -1, 1 }, { -2, 1, -1 }, { -2, 1, 1 },
								 { 2, -2, -2 },	 { 2, -2, 2 },	{ 2, 2, -2 },  { 2, 2, 2 } };
	for ( int i = 0; i < 8; ++i ) {
		Check( view.AreaAt( corners[ i ] ) == 0, "slab fixture needs all corners in its owner" );
	}
	procAreaContainment_t volume;
	Check( view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) && !volume.contained &&
			   volume.area == 1 && volume.point[ 0 ] > -0.5 && volume.point[ 0 ] < 0.5 &&
			   view.AreaAt( volume.point ) == 1,
		   "corner-only containment missed a foreign slab through the frustum" );
	for ( int i = 4; i < 8; ++i ) {
		corners[ i ][ 0 ] = -0.5;
	}
	Check( view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) && volume.contained,
		   "touching a foreign area at a shared face rejected an otherwise contained frustum" );
	for ( int i = 0; i < 4; ++i ) {
		corners[ i ][ 1 ] = 0;
		corners[ i ][ 2 ] = 0;
	}
	Check( view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) && volume.contained,
		   "native spotlight with a collapsed near cap was rejected" );
	corners[ 7 ][ 0 ] = -1;
	Check( !view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) &&
			   diagnostic.error == PROC_AREA_BAD_QUERY,
		   "malformed nonplanar frustum was accepted" );
	corners[ 7 ][ 0 ] = -0.5;

	nodes.SetNum( 2 );
	nodes[ 0 ]				 = enter;
	nodes[ 1 ]				 = leave;
	nodes[ 1 ].children[ 1 ] = 0;
	Check( view.Adopt( nodes, 1, limits, work, diagnostic ), "native PROC solid slab did not load" );
	Check( view.FirstExit( start, end, 0, limits, work, exit, diagnostic ) && exit.hit &&
			   exit.area == procAreaView_t::SOLID && exit.fraction == 0.375,
		   "native PROC segment treated solid as owner" );
	for ( int i = 4; i < 8; ++i ) {
		corners[ i ][ 0 ] = 2;
	}
	Check( view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) && !volume.contained &&
			   volume.area == procAreaView_t::SOLID,
		   "native PROC frustum treated solid as owner" );
	limits.memoryLimit = 1;
	Check( !view.FirstExit( start, end, 0, limits, work, exit, diagnostic ) &&
			   diagnostic.error == PROC_AREA_MEMORY_LIMIT,
		   "native PROC segment ignored memory budget" );
	Check( !view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) &&
			   diagnostic.error == PROC_AREA_MEMORY_LIMIT,
		   "native PROC containment ignored memory budget" );
	limits = bspSettings_t( );
	work   = 0;
	Check( !view.FirstExit( start, end, 0, limits, work, exit, diagnostic ) && diagnostic.error == PROC_AREA_WORK_LIMIT,
		   "native PROC segment ignored work budget" );
	Check( !view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) &&
			   diagnostic.error == PROC_AREA_WORK_LIMIT,
		   "native PROC containment ignored work budget" );
	int cancelAfter	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancelAfter;
	work			 = 1000;
	Check( !view.ContainsFrustum( corners, 0, limits, work, volume, diagnostic ) &&
			   diagnostic.error == PROC_AREA_CANCELLED,
		   "native PROC containment ignored cancellation" );
}

static bool CancelEmissionMask( void * ) {
	return true;
}

static void TestEmissionMask( ) {
	const emissionMaskSettings_t *profile = FindEmissionMaskSettings( "TEXTURES/IMPDETENTION/LIGHT_WHITE" );
	Check( profile != NULL && FindEmissionMaskSettings( NULL ) == NULL &&
			   FindEmissionMaskSettings( "textures/test/unprofiled" ) == NULL,
		   "emission mask profile must select only the configured source material" );
	if ( profile == NULL ) {
		return;
	}
	emissionMaskSettings_t unfiltered = *profile;
	unfiltered.blurSigma			  = 0;
	idList<unsigned char> pixels;
	pixels.SetNum( 6 * 4 );
	const unsigned char levels[] = { 0, 80, 102, 115, 128, 255 };
	for ( int i = 0; i < 6; ++i ) {
		pixels[ i * 4 ]		= levels[ i ];
		pixels[ i * 4 + 1 ] = levels[ i ];
		pixels[ i * 4 + 2 ] = levels[ i ];
		pixels[ i * 4 + 3 ] = 255;
	}
	bspSettings_t limits;
	uint64_t	  work = 6;
	Check( GenerateEmissionMask( pixels, 6, 1, unfiltered, limits, work ) && work == 0 && pixels[ 0 ] == 0 &&
			   pixels[ 4 ] == 0 && pixels[ 8 ] == 0 && pixels[ 12 ] > 0 && pixels[ 12 ] < 255 && pixels[ 16 ] == 255 &&
			   pixels[ 20 ] == 255,
		   "mask must remove gray/black housings and retain a smooth white lens" );
	work = 5;
	Check( !GenerateEmissionMask( pixels, 6, 1, unfiltered, limits, work ) && work == 5,
		   "mask generation accepted an insufficient work budget" );
	work			   = 6;
	limits.memoryLimit = 23;
	Check( !GenerateEmissionMask( pixels, 6, 1, unfiltered, limits, work ), "mask ignored memory limit" );
	limits			 = bspSettings_t( );
	limits.cancelled = CancelEmissionMask;
	Check( !GenerateEmissionMask( pixels, 6, 1, unfiltered, limits, work ) && work == 6, "mask ignored cancellation" );
	limits						   = bspSettings_t( );
	emissionMaskSettings_t invalid = *profile;
	invalid.whiteLevel			   = invalid.blackLevel;
	Check( !GenerateEmissionMask( pixels, 6, 1, invalid, limits, work ), "mask accepted a degenerate threshold range" );
	const unsigned char sample[] = { 8, 15, 240, 255, 45, 45, 45, 255 };
	pixels.SetNum( sizeof( sample ) );
	memcpy( pixels.Ptr( ), sample, sizeof( sample ) );
	unfiltered.usePeakChannel = true;
	float tint[ 3 ];
	work = 2;
	Check( GenerateEmissionMask( pixels, 2, 1, unfiltered, limits, work, tint ) && pixels[ 0 ] == 255 &&
			   pixels[ 4 ] == 0 && fabsf( tint[ 0 ] - 8.0f / 240 ) < .001f &&
			   fabsf( tint[ 1 ] - 15.0f / 240 ) < .001f && tint[ 2 ] == 1,
		   "colored panel mask must keep a saturated blue lens and exclude the dark housing from its tint" );
	pixels.SetNum( 3 );
	Check( !GenerateEmissionMask( pixels, 6, 1, unfiltered, limits, work ), "mask accepted a malformed RGBA image" );
}

static void TestEmissionMaskSmoothing( ) {
	emissionMaskSettings_t profile = *FindEmissionMaskSettings( "textures/impdetention/light_white" );
	idList<unsigned char>  pixels;
	pixels.SetNum( 7 * 5 * 4 );
	memset( pixels.Ptr( ), 0, pixels.Num( ) );
	for ( int i = 0; i < 35; ++i ) {
		pixels[ i * 4 + 3 ] = 255;
	}
	pixels[ 14 * 4 ]	 = 255;
	pixels[ 14 * 4 + 1 ] = 255;
	pixels[ 14 * 4 + 2 ] = 255;
	bspSettings_t limits;
	uint64_t	  work = 10000;
	Check( GenerateEmissionMask( pixels, 7, 5, profile, limits, work ) && pixels[ 14 * 4 ] > 0 &&
			   pixels[ 14 * 4 ] < 255 && pixels[ 15 * 4 ] > 0 && pixels[ 15 * 4 ] == pixels[ 20 * 4 ],
		   "Gaussian mask must soften edges symmetrically across the repeated tile seam" );
	int energy = 0;
	for ( int i = 0; i < 35; ++i ) {
		energy += pixels[ i * 4 ];
	}
	Check( abs( energy - 255 ) <= 18, "normalized smoothing changed mask energy beyond byte rounding" );
	memset( pixels.Ptr( ), 255, pixels.Num( ) );
	work = 10000;
	Check( GenerateEmissionMask( pixels, 7, 5, profile, limits, work ) && pixels[ 0 ] == 255 && pixels[ 136 ] == 255,
		   "normalized Gaussian smoothing dimmed a constant white mask" );
	work			   = 10000;
	limits.memoryLimit = pixels.NumAllocated( ) + 35 * sizeof( float ) - 1;
	Check( !GenerateEmissionMask( pixels, 7, 5, profile, limits, work ) && work == 10000,
		   "smoothing failed to budget its scratch buffer" );
	limits = bspSettings_t( );
	work   = 35;
	Check( !GenerateEmissionMask( pixels, 7, 5, profile, limits, work ) && work == 35,
		   "smoothing failed to reserve filter work" );
	work			  = 10000;
	profile.blurSigma = 5;
	Check( !GenerateEmissionMask( pixels, 7, 5, profile, limits, work ), "unbounded blur radius accepted" );
}

static void TestFiniteEmissionProjection( ) {
	idList<unsigned char> mask;
	mask.SetNum( 8 );
	memset( mask.Ptr( ), 255, 4 );
	memset( mask.Ptr( ) + 4, 0, 4 );
	idList<unsigned char> ramp;
	ramp.SetNum( 7 * 16 * 4 );
	memset( ramp.Ptr( ), 128, ramp.Num( ) );
	const float	  uv[ 2 ][ 3 ] = { { 1, 0, 0 }, { 0, 2, 0 } };
	bspSettings_t limits;
	uint64_t	  work = 7 * 16 * 5;
	Check( ComposeEmissionProjection( mask, 1, 2, ramp, 7, 16, uv, limits, work ) && work == 0,
		   "finite emission projection failed to compose a repeated shared mask" );
	for ( int y = 0; y < 16; ++y ) {
		for ( int x = 0; x < 7; ++x ) {
			const int pixel = ( y * 7 + x ) * 4;
			Check( ramp[ pixel ] <= 128, "mask composition amplified the original attenuation" );
			if ( x == 0 || x == 6 || y == 0 || y == 15 ) {
				Check( ramp[ pixel ] == 0 && ramp[ pixel + 1 ] == 0 && ramp[ pixel + 2 ] == 0,
					   "finite projection leaked across its native texture border" );
			}
		}
	}
	Check( ramp[ ( 2 * 7 + 3 ) * 4 ] == ramp[ ( 10 * 7 + 3 ) * 4 ] &&
			   ramp[ ( 2 * 7 + 3 ) * 4 ] > ramp[ ( 6 * 7 + 3 ) * 4 ],
		   "finite projection lost the two authored repeated rows" );
	work = 1;
	Check( !ComposeEmissionProjection( mask, 1, 2, ramp, 7, 16, uv, limits, work ) && work == 1,
		   "finite projection ignored its work budget" );
	work			 = 10000;
	limits.cancelled = CancelEmissionMask;
	Check( !ComposeEmissionProjection( mask, 1, 2, ramp, 7, 16, uv, limits, work ) && work == 10000,
		   "finite projection ignored cancellation" );
	limits			   = bspSettings_t( );
	limits.memoryLimit = 1;
	Check( !ComposeEmissionProjection( mask, 1, 2, ramp, 7, 16, uv, limits, work ),
		   "finite projection ignored resident image memory" );
	limits					= bspSettings_t( );
	float invalid[ 2 ][ 3 ] = { { 1, 0, 0 }, { 0, 2, 0 } };
	invalid[ 1 ][ 2 ]		= 65537;
	Check( !ComposeEmissionProjection( mask, 1, 2, ramp, 7, 16, invalid, limits, work ),
		   "finite projection accepted an unbounded UV transform" );
	Check( !ComposeEmissionProjection( mask, 1, 3, ramp, 7, 16, uv, limits, work ),
		   "finite projection accepted malformed mask dimensions" );
}

static void TestSurfaceLightSettings( ) {
	const surfaceLightSettings_t &defaults = FindSurfaceLightSettings( "textures/test/panel" );
	const surfaceLightSettings_t &fixture  = FindSurfaceLightSettings( "TEXTURES/KEJIM/FLATWHITE" );
	Check( defaults.projectorSpreadDegrees == 30 && defaults.flare.materialSuffix == NULL &&
			   fixture.projectorSpreadDegrees == defaults.projectorSpreadDegrees &&
			   fixture.flare.materialSuffix != NULL && fixture.flare.intensity == 0.25f && fixture.flare.spread == 8,
		   "default surface light should widen without adding a fixture flare" );

	mapSurfaceLight_t light		   = { };
	light.apexOffset			   = 100;
	light.projector.direction[ 1 ] = 1;
	light.projector.origin[ 1 ]	   = -100;
	light.projector.target[ 0 ]	   = 3;
	light.projector.target[ 1 ]	   = 100;
	light.projector.start[ 1 ]	   = 100;
	light.projector.end[ 1 ]	   = 150;
	light.projector.right[ 0 ]	   = 10;
	light.projector.up[ 2 ]		   = 20;
	light.projector.targetDepth	   = 100;
	light.projector.nearDepth	   = 100;
	light.projector.farDepth	   = 150;
	mapSurfaceLight_t recessed	   = light;
	recessed.projector.nearDepth   = 110;
	recessed.projector.start[ 1 ]  = 110;
	recessed.projector.right[ 0 ]  = 2;
	Check( WidenSurfaceLightProjector( recessed, defaults.projectorSpreadDegrees ) && recessed.apexOffset >= 1 &&
			   recessed.projector.origin[ 1 ] < 0 &&
			   fabsf( recessed.projector.origin[ 1 ] + recessed.projector.start[ 1 ] - 10 ) < .0001f,
		   "widening a recessed lamp moved the apex past the source mask or shifted the cap" );
	Check( WidenSurfaceLightProjector( light, defaults.projectorSpreadDegrees ),
		   "surface projector spread rejected a rotated, asymmetric beam" );
	const lightProjector_t &spot	 = light.projector;
	const double			increase = atan( spot.right[ 0 ] / spot.targetDepth ) - atan( 0.1 );
	Check( fabs( increase - 0.2617993878 ) < 1e-6 && fabs( spot.origin[ 1 ] + spot.start[ 1 ] ) < 1e-4 &&
			   fabs( spot.origin[ 1 ] + spot.end[ 1 ] - 50 ) < 1e-4 && spot.target[ 0 ] == 3 && spot.right[ 0 ] == 10 &&
			   spot.up[ 2 ] == 20 && spot.right[ 0 ] * spot.farDepth / spot.targetDepth > 15 &&
			   fabs( spot.farDepth - light.apexOffset - 50 ) < 1e-4,
		   "widened projector lost its aperture, cap depths or falloff range" );
	mapSurfaceLight_t			  fitted		 = light;
	const surfaceLightSettings_t &row			 = FindSurfaceLightSettings( "textures/impdetention/light_white" );
	const float					  aim[]			 = { .65f, 0, 0 };
	const float					  beforeNear	 = spot.origin[ 1 ] + spot.start[ 1 ];
	const float					  beforeFar		 = spot.origin[ 1 ] + spot.end[ 1 ];
	const float					  beforeAperture = spot.right[ 0 ] * light.apexOffset / spot.targetDepth;
	Check( row.sourceOffset == 0 && SetSurfaceLightSourceOffset( light, 250, aim, 18 ) &&
			   fabs( sqrt( spot.target[ 0 ] * spot.target[ 0 ] + spot.target[ 1 ] * spot.target[ 1 ] ) - 250 ) < 1e-4 &&
			   fabs( spot.origin[ 1 ] + spot.start[ 1 ] - beforeNear ) < 1e-4 &&
			   fabs( spot.origin[ 1 ] + spot.end[ 1 ] - beforeFar ) < 1e-4 &&
			   fabs( spot.right[ 0 ] - beforeAperture - 18 ) < 1e-4 &&
			   spot.right[ 0 ] * spot.farDepth / spot.targetDepth > spot.right[ 0 ],
		   "surface setback did not preserve world cap positions or perspective widening" );
	idList<procAreaNode_t> nodes;
	const procAreaNode_t   split = { { 0, 1, 0, 80 }, { -1, -2 } };
	nodes.Append( split );
	procAreaView_t		 areas;
	procAreaDiagnostic_t diagnostic;
	bspSettings_t		 limits;
	uint64_t			 work		= limits.maximumReferences;
	const float			 straight[] = { 0, 0, 0 };
	float				 applied	= 0;
	Check( areas.Adopt( nodes, 2, limits, work, diagnostic ) &&
			   FitSurfaceLightSourceOffset( fitted, 250, straight, 0, areas, limits, work, applied ) && applied > 60 &&
			   applied < 80 && fitted.projector.origin[ 1 ] > -80 &&
			   fabs( fitted.projector.origin[ 1 ] + fitted.projector.end[ 1 ] - beforeFar ) < 1e-4,
		   "surface setback in a foreign render area was not capped before the split" );
}

static void TestSurfaceRectangleMask( ) {
	mapSurfaceLight_t light		   = { };
	light.projector.direction[ 2 ] = 1;
	light.projector.origin[ 2 ]	   = -10;
	light.projector.target[ 2 ]	   = 10;
	light.projector.right[ 0 ]	   = 8;
	light.projector.up[ 1 ]		   = 16;
	light.flareRight[ 0 ]		   = 8;
	light.flareUp[ 1 ]			   = 16;
	surfaceRectangleMask_t mask;
	Check( SurfaceRectangleMaskBounds( light, mask.bounds ) && mask.bounds[ 0 ][ 0 ] == 8 &&
			   mask.bounds[ 0 ][ 1 ] == 248 && mask.bounds[ 1 ][ 0 ] == 8 && mask.bounds[ 1 ][ 1 ] == 248,
		   "rectangle mask lost its fixture border" );
	GenerateSurfaceRectangleMask( mask );
	Check( mask.coverage[ 0 ][ 0 ] == 0 && mask.coverage[ 0 ][ 255 ] == 0 && mask.coverage[ 0 ][ 128 ] == 255 &&
			   mask.coverage[ 0 ][ 6 ] > 0 && mask.coverage[ 0 ][ 6 ] < mask.coverage[ 0 ][ 8 ] &&
			   mask.coverage[ 0 ][ 8 ] < mask.coverage[ 0 ][ 12 ] &&
			   mask.coverage[ 0 ][ 8 ] == mask.coverage[ 1 ][ 247 ],
		   "rectangle mask border must blur symmetrically without dimming its center" );
	light.projector.origin[ 0 ] = 300;
	light.flareCenter[ 0 ]		= 300;
	int translated[ 2 ][ 2 ];
	Check( SurfaceRectangleMaskBounds( light, translated ) && translated[ 0 ][ 0 ] == mask.bounds[ 0 ][ 0 ] &&
			   translated[ 0 ][ 1 ] == mask.bounds[ 0 ][ 1 ] && translated[ 1 ][ 0 ] == mask.bounds[ 1 ][ 0 ] &&
			   translated[ 1 ][ 1 ] == mask.bounds[ 1 ][ 1 ],
		   "translation changed the rectangle mask cache key" );
}

static void TestMapLightRemovalGuard( ) {
	const char text[] =
		"{\n\"classname\" \"worldspawn\"\n}\n{\n\"classname\" \"light\"\n\"target\" \"doorlight1\"\n}\n";
	idList<unsigned char> bytes = EntityFixture( text, sizeof( text ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "map light removal fixture" );
	mapLightRemoval_t removal = { 1, 261, "doorlight1", "fixture" };
	Check( removal.Matches( entities, true ) && !removal.Matches( entities, false ),
		   "light removal must have an active replacement" );
	removal.expectedTarget = "doorlight2";
	Check( !removal.Matches( entities, true ), "light removal changed target guard" );
	removal.sourceEntity = 3;
	Check( !removal.Matches( entities, true ), "invalid removal index" );
}

static void TestModelLightProfile( ) {
	const modelLightSettings_t *profile = FindModelLightSettings( "MODELS/MAP_OBJECTS/CAIRN/FLOORLIGHT.MD3" );
	Check( profile != NULL && FindModelLightSettings( "unknown.md3" ) == NULL && FindModelLightSettings( NULL ) == NULL,
		   "model fixture profile lookup failed" );
	if ( profile == NULL ) {
		return;
	}
	const modelLightSettings_t *wall = FindModelLightSettings( "models/map_objects/cairn/light.md3" );
	Check( wall != NULL && wall != profile && wall->headCount == 2 && wall->range == profile->range &&
			   wall->pulseFraction == profile->pulseFraction && strcmp( wall->maskImage, profile->maskImage ) == 0,
		   "wall fixture did not receive its independent matching lens-light profile" );
	Check( profile->headCount == 2 && profile->range == 1024 && profile->pulseHz == 50 &&
			   profile->pulseFraction == .05f,
		   "floorlight profile differs from its documented defaults" );
	Check( fabsf( ModelLightPulse( *profile, .005f ) - 1.05f ) < .00001f &&
			   fabsf( ModelLightPulse( *profile, .015f ) - .95f ) < .00001f &&
			   fabsf( ModelLightPulse( *profile, .02f ) - 1 ) < .00001f,
		   "fixture glow frequency or relative amplitude differs from the enhanced lens profile" );
	for ( int axis = 0; axis < 3; ++axis ) {
		for ( int sign = -1; sign <= 1; sign += 2 ) {
			lightProjector_t spot		   = { };
			spot.direction[ axis ]		   = float( sign );
			spot.target[ axis ]			   = float( sign * 64 );
			spot.right[ ( axis + 1 ) % 3 ] = 4;
			spot.up[ ( axis + 2 ) % 3 ]	   = 8;
			spot.targetDepth			   = 64;
			spot.nearDepth				   = 8;
			spot.start[ axis ]			   = float( sign * 8 );
			const lightProjector_t before  = spot;
			Check( ApplyModelLightSettings( *profile, spot ) && spot.farDepth == 1024 &&
					   fabsf( spot.right[ ( axis + 1 ) % 3 ] - 36.950417f ) < .0001f &&
					   spot.end[ axis ] == sign * 1024 &&
					   memcmp( spot.origin, before.origin, sizeof( spot.origin ) ) == 0 &&
					   memcmp( spot.start, before.start, sizeof( spot.start ) ) == 0,
				   "model profile did not retain pose and set the rotated cone consistently" );
			modelLightSettings_t invalid = *profile;
			invalid.range				 = 1;
			const lightProjector_t valid = spot;
			Check( !ApplyModelLightSettings( invalid, spot ) && memcmp( &valid, &spot, sizeof( spot ) ) == 0,
				   "invalid model fixture profile modified the projector" );
		}
	}
}

static void TestSurfaceFixtureProjector( ) {
	const modelLightSettings_t *profile = FindSurfaceFixtureSettings( "TEXTURES/IMPDETENTION/DEATHCONLIGHT" );
	Check( profile != NULL && profile->repeatMask && profile->rectangularMask &&
			   FindSurfaceFixtureSettings( NULL ) == NULL && FindSurfaceFixtureSettings( "other" ) == NULL,
		   "rectangular fixture material selection failed" );
	if ( profile == NULL ) {
		return;
	}
	surfaceMesh_t mesh;
	mesh.vertices.SetNum( 4 );
	mesh.indices.SetNum( 6 );
	const float xy[ 4 ][ 2 ] = { { -24, -32 }, { 24, -32 }, { 24, 32 }, { -24, 32 } };
	const int	indices[ 6 ] = { 0, 1, 2, 0, 2, 3 };
	for ( int i = 0; i < 6; ++i ) {
		mesh.indices[ i ] = indices[ i ];
	}
	for ( int rotation = 0; rotation < 3; ++rotation ) {
		for ( int v = 0; v < 4; ++v ) {
			meshVertex_t &vertex				  = mesh.vertices[ v ];
			vertex								  = meshVertex_t( );
			vertex.xyz[ rotation ]				  = xy[ v ][ 0 ];
			vertex.xyz[ ( rotation + 1 ) % 3 ]	  = xy[ v ][ 1 ];
			vertex.xyz[ ( rotation + 2 ) % 3 ]	  = 100;
			vertex.normal[ ( rotation + 2 ) % 3 ] = -1;
			vertex.st[ 0 ]						  = ( xy[ v ][ 0 ] + 24 ) / 48;
			vertex.st[ 1 ]						  = ( xy[ v ][ 1 ] + 32 ) / 64;
		}
		bspSettings_t	 limits;
		uint64_t		 work = 1000;
		lightProjector_t spot = { };
		fixtureLens_t	 lens;
		Check( BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "rotated rectangular aperture failed" );
		const float depth = 24 / tanf( 30 * 0.017453292519943295f );
		Check( fabsf( spot.nearDepth - depth - 1 ) < .001f && spot.farDepth == 1024 &&
				   spot.origin[ ( rotation + 2 ) % 3 ] > 100,
			   "rectangular fixture did not keep apex behind panel and near cap ahead" );
		float uv[ 2 ];
		Check( FixtureLensUv( mesh, lens, spot, .25f, .75f, uv ) && fabsf( uv[ 0 ] - .25f ) < .001f &&
				   fabsf( uv[ 1 ] - .75f ) < .001f,
			   "rectangular aperture mask aspect or UV orientation is wrong" );
		work = 0;
		Check( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "fixture ignored work limit" );
		work			   = 1000;
		limits.memoryLimit = 1;
		Check( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "fixture ignored memory limit" );
		limits			 = bspSettings_t( );
		int remaining	 = 1;
		limits.cancelled = Cancel;
		limits.context	 = &remaining;
		Check( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "fixture ignored cancellation" );
		limits			  = bspSettings_t( );
		mesh.indices[ 0 ] = 4;
		Check( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "fixture accepted invalid triangle index" );
		mesh.indices[ 0 ] = 0;
		work			  = 1000;
		mesh.vertices[ 0 ].xyz[ ( rotation + 2 ) % 3 ] += 1;
		Check( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ),
			   "nonplanar fixture was accepted" );
	}
}

static void TestModelFixtureLens( ) {
	const modelLightSettings_t *profile = FindModelLightSettings( "models/map_objects/cairn/floorlight.md3" );
	Check( profile != NULL, "lens fixture profile missing" );
	if ( profile == NULL ) {
		return;
	}
	idList<surfaceMesh_t> meshes;
	meshes.SetNum( 2 );
	strcpy( meshes[ 0 ].shader.name, "models/map_objects/cairn/lightfaces.tga" );
	strcpy( meshes[ 1 ].shader.name, "housing" );
	meshes[ 0 ].vertices.SetNum( 4 );
	meshes[ 0 ].indices.SetNum( 6 );
	const float xy[ 4 ][ 2 ] = { { -2, -2 }, { 2, -2 }, { 2, 2 }, { -2, 2 } };
	const int	indices[ 6 ] = { 0, 1, 2, 0, 2, 3 };
	for ( int i = 0; i < 4; ++i ) {
		meshVertex_t &v = meshes[ 0 ].vertices[ i ];
		v				= meshVertex_t( );
		v.xyz[ 0 ]		= xy[ i ][ 0 ];
		v.xyz[ 1 ]		= xy[ i ][ 1 ];
		v.xyz[ 2 ]		= 10;
		v.st[ 0 ]		= ( xy[ i ][ 0 ] + 2 ) / 4;
		v.st[ 1 ]		= ( xy[ i ][ 1 ] + 2 ) / 4;
	}
	for ( int i = 0; i < 6; ++i ) {
		meshes[ 0 ].indices[ i ] = indices[ i ];
	}
	meshes[ 1 ].vertices.SetNum( 1 );
	meshes[ 1 ].vertices[ 0 ]		   = meshVertex_t( );
	meshes[ 1 ].vertices[ 0 ].xyz[ 2 ] = 12;
	lightProjector_t spot			   = { };
	spot.direction[ 2 ]				   = 1;
	spot.targetDepth				   = 64;
	spot.nearDepth					   = 4;
	spot.right[ 0 ]					   = 1;
	spot.up[ 1 ]					   = 1;
	Check( ApplyModelLightSettings( *profile, spot ), "lens profile application failed" );
	bspSettings_t limits;
	uint64_t	  work = 1000;
	fixtureLens_t lens;
	Check( PlaceModelFixtureEmitter( meshes, *profile, limits, work, spot, lens ) && lens.mesh == 0 &&
			   spot.origin[ 2 ] == 13 && spot.nearDepth == 1 && spot.start[ 2 ] == 1 && spot.end[ 2 ] == 1024,
		   "fixture emitter did not clear all solid housing geometry" );
	float uv[ 2 ];
	Check( FixtureLensUv( meshes[ 0 ], lens, spot, .5f, .5f, uv ) && fabsf( uv[ 0 ] - .5f ) < .00001f &&
			   fabsf( uv[ 1 ] - .5f ) < .00001f,
		   "lens mask center did not follow authored UVs" );
	Check( FixtureLensUv( meshes[ 0 ], lens, spot, .25f, .75f, uv ) && fabsf( uv[ 0 ] - .25f ) < .00001f &&
			   fabsf( uv[ 1 ] - .75f ) < .00001f,
		   "lens mask orientation or UV interpolation failed" );
	Check( !FixtureLensUv( meshes[ 0 ], lens, spot, 2, .5f, uv ), "outside aperture did not become black" );
	const lightProjector_t before = spot;
	work						  = 0;
	Check( !PlaceModelFixtureEmitter( meshes, *profile, limits, work, spot, lens ) &&
			   memcmp( &before, &spot, sizeof( spot ) ) == 0,
		   "exhausted lens placement mutated its projector" );
	work			 = 1000;
	int cancellation = 1;
	limits.context	 = &cancellation;
	limits.cancelled = Cancel;
	Check( !PlaceModelFixtureEmitter( meshes, *profile, limits, work, spot, lens ),
		   "lens placement ignored cancellation" );
}

static void TestFixtureBeam( ) {
	bspSettings_t limits;
	surfaceMesh_t mesh;
	mesh.vertices.SetNum( 16 );
	mesh.indices.SetNum( 24 );
	const float corners[ 4 ][ 2 ] = { { -1, -0.5f }, { 1, -0.5f }, { 1, 0.5f }, { -1, 0.5f } };
	for ( int face = 0; face < 4; ++face ) {
		const int next = ( face + 1 ) % 4;
		for ( int j = 0; j < 4; ++j ) {
			const int	  corner = j == 0 || j == 3 ? face : next;
			const float	  scale	 = j < 2 ? 1.0f : 10.0f;
			meshVertex_t &v		 = mesh.vertices[ face * 4 + j ];
			v					 = meshVertex_t( );
			v.xyz[ 0 ]			 = corners[ corner ][ 0 ] * scale;
			v.xyz[ 1 ]			 = corners[ corner ][ 1 ] * scale;
			v.xyz[ 2 ]			 = 10 * scale;
		}
		const int indices[ 6 ] = { 0, 1, 2, 0, 2, 3 };
		for ( int j = 0; j < 6; ++j ) {
			mesh.indices[ face * 6 + j ] = face * 4 + indices[ j ];
		}
	}
	fixtureBeam_t beam;
	uint64_t	  work = 1024;
	Check( BuildFixtureBeam( mesh, limits, work, beam ) && beam.planeResidual < 0.0001f &&
			   fabsf( beam.projector.direction[ 2 ] - 1 ) < 0.0001f &&
			   fabsf( beam.projector.nearDepth - 11 ) < 0.0001f && fabsf( beam.projector.farDepth - 100 ) < 0.0001f,
		   "fixture shell did not recover its apex, axis and near aperture" );
	for ( int vertex = 0; vertex < mesh.vertices.Num( ); ++vertex ) {
		meshVertex_t &v = mesh.vertices[ vertex ];
		const float	  x = v.xyz[ 0 ];
		v.xyz[ 0 ]		= v.xyz[ 2 ] + 100;
		v.xyz[ 2 ]		= -x + 50;
	}
	Check( BuildFixtureBeam( mesh, limits, work, beam ) && fabsf( beam.projector.direction[ 0 ] - 1 ) < 0.0001f &&
			   fabsf( beam.projector.origin[ 0 ] - 100 ) < 0.0001f &&
			   fabsf( beam.projector.origin[ 2 ] - 50 ) < 0.0001f,
		   "fixture fitting lost a rotated and translated pose" );
	work = 63;
	Check( !BuildFixtureBeam( mesh, limits, work, beam ), "fixture fitting ignored exhausted work" );
	work			  = 1024;
	mesh.indices[ 0 ] = 100;
	Check( !BuildFixtureBeam( mesh, limits, work, beam ), "fixture fitting accepted an invalid vertex index" );
	mesh.indices[ 0 ]  = 0;
	limits.memoryLimit = 1;
	Check( !BuildFixtureBeam( mesh, limits, work, beam ), "fixture fitting ignored its memory budget" );
	limits			 = bspSettings_t( );
	int cancellation = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancellation;
	Check( !BuildFixtureBeam( mesh, limits, work, beam ), "fixture fitting ignored cancellation" );
}

static void TestSurfaceLightHousing( ) {
	const fixtureFlareSettings_t &fixture = FindSurfaceLightSettings( "textures/kejim/flatwhite" ).flare;
	for ( int axis = 0; axis < 3; ++axis ) {
		for ( int sign = -1; sign <= 1; sign += 2 ) {
			for ( int tilted = 0; tilted < 2; ++tilted ) {
				mapSurfaceLight_t light					  = { };
				light.fixtureFlare						  = &fixture;
				light.flareOffset						  = 12.875f;
				light.flareCenter[ axis ]				  = 200;
				light.flareRight[ ( axis + 1 ) % 3 ]	  = 4;
				light.flareUp[ ( axis + 2 ) % 3 ]		  = 8;
				light.projector.origin[ axis ]			  = 200 - sign * 10;
				light.projector.direction[ axis ]		  = float( sign );
				light.projector.start[ axis ]			  = float( sign * 11 );
				light.projector.end[ axis ]				  = float( sign * 100 );
				light.projector.start[ ( axis + 1 ) % 3 ] = float( tilted * 5 );
				light.projector.end[ ( axis + 1 ) % 3 ]	  = float( tilted * 20 );
				light.projector.nearDepth				  = 11;
				light.projector.farDepth				  = 100;
				const lightProjector_t before			  = light.projector;
				Check( ClearSurfaceLightHousing( light ), "rotated housing clearance failed" );
				double minimum = 1e30;
				for ( int r = -1; r <= 1; r += 2 ) {
					for ( int u = -1; u <= 1; u += 2 ) {
						double distance = 0;
						for ( int component = 0; component < 3; ++component ) {
							const double normal = before.end[ component ] - before.start[ component ];
							distance += normal * ( light.projector.start[ component ] + before.origin[ component ] -
												   light.flareCenter[ component ] -
												   light.flareOffset * before.direction[ component ] -
												   r * light.flareRight[ component ] - u * light.flareUp[ component ] );
						}
						minimum = fmin( minimum, distance );
					}
				}
				Check( fabs( minimum ) < 0.01 && memcmp( before.end, light.projector.end, sizeof( before.end ) ) == 0 &&
						   memcmp( before.origin, light.projector.origin, sizeof( before.origin ) ) == 0 &&
						   memcmp( before.target, light.projector.target, sizeof( before.target ) ) == 0,
					   "housing start cap did not clear aperture or moved the projection" );
				const lightProjector_t cleared = light.projector;
				Check( ClearSurfaceLightHousing( light ) &&
						   fabsf( light.projector.nearDepth - cleared.nearDepth ) < 0.0001f,
					   "housing clearance accumulated on repeated application" );
				light.flareOffset = 200;
				Check( !ClearSurfaceLightHousing( light ) &&
						   memcmp( &cleared, &light.projector, sizeof( cleared ) ) == 0,
					   "housing clearance crossed the far cap or changed a rejected projector" );
			}
		}
	}
	mapSurfaceLight_t plain = { };
	Check( ClearSurfaceLightHousing( plain ) && plain.projector.nearDepth == 0,
		   "unconfigured material gained housing clearance" );
}

static void TestProjectorAreaSides( ) {
	idList<procAreaNode_t> nodes;
	const procAreaNode_t   portal = { { 0, 1, 0, -3 }, { -2, -1 } };
	nodes.Append( portal );
	bspSettings_t		 limits;
	procAreaView_t		 areas;
	procAreaDiagnostic_t diagnostic;
	uint64_t			 work = 100000;
	Check( areas.Adopt( nodes, 2, limits, work, diagnostic ), "side-fit portal fixture did not load" );

	lightProjector_t spot			= { };
	spot.direction[ 0 ]				= 1;
	spot.target[ 0 ]				= 8;
	spot.right[ 1 ]					= 4;
	spot.up[ 2 ]					= 2;
	spot.end[ 0 ]					= 8;
	const lightProjector_t original = spot;
	bool				   trimmed;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && !trimmed && spot.target[ 1 ] == 0 &&
			   spot.right[ 1 ] == original.right[ 1 ] && spot.up[ 2 ] == original.up[ 2 ] &&
			   spot.end[ 0 ] == original.end[ 0 ],
		   "open side portal shortened an unobstructed beam" );

	spot			 = original;
	spot.origin[ 1 ] = 3;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && !trimmed &&
			   spot.right[ 1 ] == original.right[ 1 ],
		   "side fit clipped a central beam on an area boundary" );

	spot = original;
	work = 0;
	Check( !FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && !trimmed &&
			   spot.right[ 1 ] == original.right[ 1 ],
		   "side fit ignored work exhaustion or partially changed the beam" );

	const procAreaNode_t depthPortal = { { 1, 0, 0, -3 }, { -2, -1 } };
	nodes.Append( depthPortal );
	work = 100000;
	Check( areas.Adopt( nodes, 2, limits, work, diagnostic ), "depth-fit portal fixture did not load" );
	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && !trimmed &&
			   spot.end[ 0 ] == original.end[ 0 ] && spot.right[ 1 ] == original.right[ 1 ],
		   "open depth portal shortened an unobstructed beam" );

	const procAreaNode_t portalThenWall = { { 1, 0, 0, -3 }, { 1, -1 } };
	const procAreaNode_t receiverWall	= { { 1, 0, 0, -6 }, { 0, -2 } };
	nodes.Append( portalThenWall );
	nodes.Append( receiverWall );
	work = 100000;
	Check( areas.Adopt( nodes, 2, limits, work, diagnostic ), "portal and receiver wall fixture did not load" );
	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && trimmed && spot.start[ 0 ] == 0 &&
			   spot.end[ 0 ] == 7 && spot.end[ 0 ] == spot.farDepth && spot.right[ 1 ] == original.right[ 1 ],
		   "projector failed to cross an open portal and include the far receiver" );

	const procAreaNode_t firstWall = { { 1, 0, 0, -3 }, { 1, -1 } };
	const procAreaNode_t thinWall  = { { 1, 0, 0, -3.5f }, { -2, 0 } };
	nodes.Append( firstWall );
	nodes.Append( thinWall );
	work = 100000;
	Check( areas.Adopt( nodes, 2, limits, work, diagnostic ), "thin wall fixture did not load" );
	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && trimmed && spot.end[ 0 ] < 3 &&
			   spot.end[ 0 ] > 2.9f,
		   "one-unit padding opened an unrelated area across a thin solid wall" );

	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed, NULL, NULL, NULL, -1, true ) && trimmed &&
			   spot.end[ 0 ] < 3,
		   "receiver depth preservation crossed the thin wall into another area" );

	const procAreaNode_t treadSplit = { { 0, 1, 0, 0 }, { 1, 2 } };
	const procAreaNode_t nearTread	= { { 1, 0, 0, -3 }, { 0, -1 } };
	const procAreaNode_t farTread	= { { 1, 0, 0, -7 }, { 0, -1 } };
	nodes.Append( treadSplit );
	nodes.Append( nearTread );
	nodes.Append( farTread );
	work = 100000;
	Check( areas.Adopt( nodes, 1, limits, work, diagnostic ), "stepped receiver fixture did not load" );
	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed, NULL, NULL, NULL, -1, true ) &&
			   spot.end[ 0 ] == original.end[ 0 ],
		   "native solid cap shortened a sampled stepped receiver envelope" );

	const procAreaNode_t depthSolid = { { 1, 0, 0, -3 }, { 0, -1 } };
	nodes.Append( depthSolid );
	work = 100000;
	Check( areas.Adopt( nodes, 1, limits, work, diagnostic ), "single-area solid cap fixture did not load" );
	spot = original;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && trimmed && spot.start[ 0 ] == 0 &&
			   spot.end[ 0 ] == 4 && spot.end[ 0 ] == spot.farDepth && spot.right[ 1 ] == original.right[ 1 ] &&
			   spot.origin[ 0 ] == original.origin[ 0 ],
		   "single-area fit did not cap the central beam at its first solid leaf" );

	areas.Clear( );
	spot = original;
	work = 0;
	Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed ) && !trimmed && work == 0 &&
			   spot.end[ 0 ] == original.end[ 0 ] && spot.right[ 1 ] == original.right[ 1 ],
		   "no-PROC projector fallback changed the authored beam" );
}

static void TestProjectorSourceWalls( ) {
	const uint32_t opaque	   = raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE | raven::CONTENTS_DETAIL;
	const uint32_t translucent = opaque | raven::CONTENTS_TRANSLUCENT;

	struct wallCase_t {
		uint32_t contents;
		float	 distance;
		bool	 portal;
		float	 expectedMaximum;
		float	 triangleDistance = 0;
	};

	const wallCase_t cases[] = { { opaque, 2, false, 3.0f },	  { opaque, 2, true, 3.0f },
								 { opaque, 3.5f, true, 4 },		  { translucent, 2, true, 4 },
								 { translucent, 2, false, 4 },	  { opaque, 2.5f, true, 2.5f, 1.5f },
								 { opaque, 2, true, 3.0f, 2.5f }, { opaque, 3.6f, true, 4, 3.5f } };
	for ( int i = 0; i < int( sizeof( cases ) / sizeof( cases[ 0 ] ) ); ++i ) {
		const wallCase_t &test = cases[ i ];
		fixture_t		  fixture;
		unsigned char	 *shader = fixture.lumps[ LUMP_SHADERS ].Ptr( );
		PutInt( shader + 64, 0 );
		PutInt( shader + 68, int( test.contents ) );
		unsigned char *planes = fixture.Allocate( LUMP_PLANES, 7 * 16 );
		PutFloat( planes, 1 );
		unsigned char *sides = fixture.Allocate( LUMP_BRUSH_SIDES, 6 * 12 );
		for ( int side = 0; side < 6; ++side ) {
			unsigned char *plane = planes + ( side + 1 ) * 16;
			PutFloat( plane + ( side / 2 ) * 4, ( side & 1 ) != 0 ? -1 : 1 );
			PutFloat( plane + 12, side == 3 ? -test.distance : 16 );
			PutInt( sides + side * 12, side + 1 );
			PutInt( sides + side * 12 + 8, -1 );
		}
		PutInt( fixture.Allocate( LUMP_BRUSHES, 12 ) + 4, 6 );
		fixture.Allocate( LUMP_LEAF_BRUSHES, 4 );
		PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ) + 44, 1 );
		PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 36, 1 );

		if ( test.triangleDistance != 0 ) {
			unsigned char *vertices = fixture.lumps[ LUMP_VERTICES ].Ptr( );
			const float	   x[ 3 ]	= { -20, 40, -20 };
			const float	   z[ 3 ]	= { -20, -20, 40 };
			for ( int vertex = 0; vertex < 3; ++vertex ) {
				PutFloat( vertices + vertex * 80, x[ vertex ] );
				PutFloat( vertices + vertex * 80 + 4, test.triangleDistance );
				PutFloat( vertices + vertex * 80 + 8, z[ vertex ] );
			}
		}
		const idList<unsigned char> bytes = fixture.Build( );
		bspView_t					bsp;
		bspModel_t					world;
		if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !bsp.ReadModel( 0, world ) ) {
			Check( false, "source wall projector fixture could not open" );
			return;
		}
		idList<procAreaNode_t> nodes;
		const procAreaNode_t   root =
			test.portal ? procAreaNode_t{ { 0, 1, 0, -3 }, { -2, -1 } } : procAreaNode_t{ { 0, 0, 0, 0 }, { -1, -1 } };
		nodes.Append( root );
		bspSettings_t		 limits;
		procAreaView_t		 areas;
		procAreaDiagnostic_t diagnostic;
		uint64_t			 work = 100000;
		Check( areas.Adopt( nodes, test.portal ? 2 : 1, limits, work, diagnostic ),
			   "source wall PROC fixture did not load" );
		lightProjector_t spot = { };
		spot.direction[ 0 ]	  = 1;
		spot.target[ 0 ]	  = 8;
		spot.right[ 1 ]		  = 4;
		spot.up[ 2 ]		  = 2;
		spot.end[ 0 ]		  = 8;
		bool	   trimmed;
		worldTriangleTrace_t		triangles;
		const bool					materials[ 1 ] = { true };
		const worldTriangleTrace_t *triangleTrace  = NULL;
		if ( test.triangleDistance != 0 ) {
			Check( triangles.Build( bsp, materials, 1, geometrySettings_t( ), work ) && triangles.TriangleCount( ) == 1,
				   "source wall triangle was not indexed" );
			triangleTrace = &triangles;
		}
		const bool expectTrim = test.expectedMaximum < 4;
		Check( FitProjectorAreaSides( areas, limits, work, spot, trimmed, &bsp, &world, triangleTrace ) &&
				   trimmed == expectTrim && spot.target[ 1 ] + spot.right[ 1 ] <= test.expectedMaximum &&
				   spot.target[ 1 ] + spot.right[ 1 ] > test.expectedMaximum - 0.08f &&
				   spot.target[ 1 ] - spot.right[ 1 ] == -4 && spot.up[ 2 ] == 2 && spot.end[ 0 ] == 8,
			   "side fan did not preserve the nearest opaque brush or native boundary" );
	}
}

static void TestWorldTriangleOcclusion( ) {
	fixture_t fixture;
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, 0 );
	unsigned char *verts = fixture.lumps[ LUMP_VERTICES ].Ptr( );
	PutFloat( verts + 8, 20 );
	PutFloat( verts + 80, 64 );
	PutFloat( verts + 80 + 8, 20 );
	PutFloat( verts + 160, 0 );
	PutFloat( verts + 160 + 4, 64 );
	PutFloat( verts + 160 + 8, 20 );
	const char pairText[] = "{\"classname\" \"worldspawn\"}\n"
							"{\"classname\" \"light\" \"origin\" \"8 8 0\" \"light\" \"16\"}\n"
							"{\"classname\" \"light\" \"origin\" \"8 8 40\" \"light\" \"16\"}\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( pairText ) ), pairText, sizeof( pairText ) );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "triangle trace source rejected" );
	bspModel_t world;
	Check( bsp.ReadModel( 0, world ), "triangle trace world model rejected" );
	geometrySettings_t	 settings;
	uint64_t			 work		 = settings.limits.maximumReferences;
	bool				 opaque[ 1 ] = { true };
	worldTriangleTrace_t trace;
	Check( trace.Build( bsp, opaque, 1, settings, work ) && trace.TriangleCount( ) == 1 && trace.MemoryBytes( ) > 0,
		   "opaque model 0 triangle was not indexed" );
	const double	   start[ 3 ] = { 8, 8, 0 };
	const double	   end[ 3 ]	  = { 8, 8, 40 };
	worldTriangleHit_t hit;
	Check( trace.Trace( start, end, -1, settings.limits, work, hit ) && hit.surface == 0 && hit.fraction == 0.5 &&
			   hit.normal[ 2 ] == 1,
		   "opaque triangle did not intercept the ray at its source plane" );
	Check( trace.Trace( end, start, -1, settings.limits, work, hit ) && hit.surface == 0 && hit.fraction == 0.5 &&
			   hit.normal[ 2 ] == -1,
		   "opaque triangle trace was not two-sided" );
	Check( trace.Trace( start, end, 0, settings.limits, work, hit ) && hit.surface < 0,
		   "source emitter occluded itself" );
	idList<staticOccluderTriangle_t> native;
	const staticOccluderTriangle_t	 prop = { { { 0, 0, 10 }, { 64, 0, 10 }, { 0, 64, 10 } } };
	native.Append( prop );
	worldTriangleTrace_t combined;
	Check( combined.Build( bsp, opaque, 1, settings, work, &native ) && combined.TriangleCount( ) == 2 &&
			   combined.Trace( start, end, 0, settings.limits, work, hit ) &&
			   hit.surface == bsp.RecordCount( LUMP_SURFACES ) && hit.fraction == 0.25,
		   "static native triangle did not take precedence or was filtered by BSP self-ignore" );
	Check( combined.Trace( end, start, -1, settings.limits, work, hit ) && hit.surface == 0 && hit.fraction == 0.5,
		   "world triangle did not take precedence from the opposite direction" );
	worldTriangleTrace_t nativeOnly;
	Check( nativeOnly.Build( bsp, NULL, 0, settings, work, &native ) && nativeOnly.TriangleCount( ) == 1 &&
			   nativeOnly.Trace( end, start, -1, settings.limits, work, hit ) &&
			   hit.surface == bsp.RecordCount( LUMP_SURFACES ) && hit.fraction == 0.75,
		   "native-only trace did not exclude the closer BSP triangle" );
	retainedLightSet_t pair;
	entityView_t	   pairEntities;
	Check( pairEntities.Open( bsp ) && pair.Open( pairEntities, bytes.Num( ) ),
		   "triangle visibility fixture lights rejected" );
	idList<bool> visibility;
	Check( BuildBespinPairVisibility( bsp, pair, 64, trace, settings.limits, work, visibility ) &&
			   visibility.Num( ) == 4 && !visibility[ 1 ] && !visibility[ 2 ],
		   "Bespin grouping saw through an opaque triangle" );
	opaque[ 0 ] = false;
	worldTriangleTrace_t clearTrace;
	Check( clearTrace.Build( bsp, opaque, 1, settings, work ) &&
			   BuildBespinPairVisibility( bsp, pair, 64, clearTrace, settings.limits, work, visibility ) &&
			   visibility.Num( ) == 4 && visibility[ 1 ] && visibility[ 2 ],
		   "Bespin grouping blocked a pair across a non-opaque triangle" );
	retainedLight_t light;
	light.origin[ 0 ]		= 8;
	light.origin[ 1 ]		= 8;
	light.direction[ 2 ]	= 1;
	light.targetDistance	= 40;
	light.targetVector[ 2 ] = 40;
	light.targetRadius		= 4;
	light.nativeRadius		= 40;
	lightProjector_t   spot = SpotlightProjector( light );
	lightRaySettings_t rays;
	projectorTrim_t	   trim;
	Check( TrimProjectorDepth( bsp, world, rays, settings.limits, work, spot, trim, &trace ) && trim.trimmed &&
			   !trim.tilted && spot.end[ 2 ] == 29,
		   "world triangle did not supply a conservative projector cap" );
	spot = SpotlightProjector( light );
	Check( TrimProjectorDepth( bsp, world, rays, settings.limits, work, spot, trim, &trace, 0 ) && !trim.trimmed &&
			   spot.end[ 2 ] == 40,
		   "excluded surface supplied a projector cap" );
	lightProjector_t panel = SpotlightProjector( light );
	panel.nearDepth		   = 9;
	panel.start[ 2 ]	   = 9;
	Check( TrimProjectorDepth( bsp, world, rays, settings.limits, work, panel, trim, &trace, -1, 8 ) && trim.trimmed &&
			   panel.end[ 2 ] == 29,
		   "surface projector did not trim valid near-plane samples" );
	lightProjector_t strip = SpotlightProjector( light );
	for ( int axis = 0; axis < 3; ++axis ) {
		strip.right[ axis ] *= 100;
	}
	uint64_t shortBudget = 32;
	Check( !TrimProjectorDepth( bsp, world, rays, settings.limits, shortBudget, strip, trim, &trace, -1, 8 ),
		   "large surface grid ignored the trace work budget" );
	Check( TrimProjectorDepth( bsp, world, rays, settings.limits, work, strip, trim, &trace, -1, 8 ) && trim.rays > 0,
		   "wide emitter rejected despite fitting the sampling budget" );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ), -1 );
	const idList<unsigned char> exteriorBytes = fixture.Build( );
	bspView_t					exterior;
	panel			 = SpotlightProjector( light );
	panel.nearDepth	 = 9;
	panel.start[ 2 ] = 9;
	Check( exterior.Open( exteriorBytes.Ptr( ), exteriorBytes.Num( ) ) &&
			   TrimProjectorDepth( exterior, world, rays, settings.limits, work, panel, trim, &trace, -1, 8 ) &&
			   !trim.trimmed && panel.end[ 2 ] == 40,
		   "surface projector used an exterior near-plane sample as a receiver" );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ), 0 );
	uint64_t tinyWork = 1;
	Check( !trace.Trace( start, end, -1, settings.limits, tinyWork, hit ) && hit.surface < 0,
		   "triangle traversal work limit published a partial hit" );
	opaque[ 0 ] = false;
	Check( trace.Build( bsp, opaque, 1, settings, work ) && trace.TriangleCount( ) == 0,
		   "ineligible material was indexed" );
	opaque[ 0 ]					= true;
	settings.limits.memoryLimit = size_t( bytes.Num( ) ) + 4096;
	Check( !trace.Build( bsp, opaque, 1, settings, work ) && trace.TriangleCount( ) == 0,
		   "triangle index exceeded memory limit or published partial data" );
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, raven::SURF_SKY );
	const idList<unsigned char> skyBytes = fixture.Build( );
	bspView_t					skyBsp;
	Check( skyBsp.Open( skyBytes.Ptr( ), skyBytes.Num( ) ) &&
			   trace.Build( skyBsp, opaque, 1, geometrySettings_t( ), work ) && trace.TriangleCount( ) == 0,
		   "source sky blocked a projector ray" );
	settings				  = geometrySettings_t( );
	int cancelAfter			  = 1;
	settings.limits.cancelled = Cancel;
	settings.limits.context	  = &cancelAfter;
	Check( !trace.Build( bsp, opaque, 1, settings, work ) && trace.TriangleCount( ) == 0,
		   "triangle index ignored cancellation" );
}

static void TestPointTriangleOcclusion( ) {
	fixture_t fixture;
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, 0 );
	unsigned char *vertices		= fixture.lumps[ LUMP_VERTICES ].Ptr( );
	const float	   xy[ 3 ][ 2 ] = { { -128, -128 }, { 256, -128 }, { -128, 256 } };
	for ( int i = 0; i < 3; ++i ) {
		PutFloat( vertices + i * 80, xy[ i ][ 0 ] );
		PutFloat( vertices + i * 80 + 4, xy[ i ][ 1 ] );
		PutFloat( vertices + i * 80 + 8, 20 );
	}
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	bspModel_t					world;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !bsp.ReadModel( 0, world ) ) {
		Check( false, "point triangle fixture could not open" );
		return;
	}
	const geometrySettings_t settings;
	uint64_t				 work = settings.limits.maximumReferences;
	worldTriangleTrace_t	 trace;
	bool					 opaque[] = { true };
	Check( trace.Build( bsp, opaque, 1, settings, work ) && trace.TriangleCount( ) == 1,
		   "point triangle fixture did not index the non-brush ceiling" );
	retainedLight_t light;
	light.nativeRadius = 40;
	lightRaySettings_t rays;
	rays.spacing = 32;
	pointLightBounds_t bounds;
	Check( TrimPointLight( bsp, world, light, rays, settings.limits, work, bounds ) && !bounds.trimmed,
		   "brush-only trim changed a light without a solid brush" );
	Check( TrimPointLight( bsp, world, light, rays, settings.limits, work, bounds, &trace ) && bounds.trimmed &&
			   bounds.radius[ 0 ] == 40 && bounds.radius[ 1 ] == 40 && bounds.radius[ 2 ] == 34.5f &&
			   bounds.origin[ 2 ] == -5.5f && bounds.center[ 2 ] == 5.5f && ( bounds.escapedFaces & 16 ) != 0 &&
			   ( bounds.escapedFaces & 32 ) == 0,
		   "triangle-only ceiling failed to trim one side with a fixed emitter and retained escapes" );
	opaque[ 0 ] = false;
	Check( trace.Build( bsp, opaque, 1, settings, work ) &&
			   TrimPointLight( bsp, world, light, rays, settings.limits, work, bounds, &trace ) && !bounds.trimmed,
		   "ineligible material trimmed a point light" );
}

static void TestEncounterSources( ) {
	static const char	  text[] = R"map({ classname worldspawn }
{ classname NPC_Stormtrooper targetname wave }
{ classname NPC_Stormtrooper spawnscript first }
{ classname NPC_Stormtrooper closetarget next }
{ classname NPC_Stormtrooper message key }
)map";
	idList<unsigned char> bytes	 = EntityFixture( text, sizeof( text ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ), "encounter sources" );
	mapSettings_t settings;
	settings.entities		= &entities;
	mapScriptRunner_t actor = { };
	actor.actorSpawnCombat	= true;
	idStr::Copynz( actor.targetName, "wave", sizeof( actor.targetName ) );
	for ( int title = 0; title < 2; ++title ) {
		settings.academyScene = title != 0;
		settings.jk2Campaign  = !settings.academyScene;
		idStr::Copynz( actor.actorSpawnDef, title ? "academy_snowtrooper" : "stormtrooper",
					   sizeof( actor.actorSpawnDef ) );
		const encounterDecision_t expected[] = { ENCOUNTER_ELIGIBLE, ENCOUNTER_SCRIPT, ENCOUNTER_OBJECTIVE,
												 ENCOUNTER_CARRIER };
		for ( int i = 1; i <= 4; ++i ) {
			actor.sourceEntity = i;
			Check( EncounterDecision( settings, actor ) == expected[ i - 1 ], "wave, raw script, target and carrier" );
		}
		actor.sourceEntity		  = 1;
		settings.multiplayerArena = true;
		Check( EncounterDecision( settings, actor ) == ENCOUNTER_UNSUPPORTED, "no MP encounters" );
		settings.multiplayerArena = false;
		actor.actorSpawnFlags	  = 32;
		Check( EncounterDecision( settings, actor ) == ENCOUNTER_CINEMATIC, "cinematic infantry" );
		actor.actorSpawnFlags = 0;
		actor.actorCount	  = -1;
		Check( EncounterDecision( settings, actor ) == ENCOUNTER_REPEAT, "no unbounded reinforcement waves" );
		actor.actorCount			 = 1;
		const char *protectedRoles[] = { "jan",
										 "rosh_penin_noforce",
										 "academy_kyle",
										 "academy_boba_fett",
										 "tavion",
										 "academy_stormtrooper_boss",
										 "gonk",
										 "academy_mouse",
										 "default_imperial",
										 title ? "outcast_storm_pair" : "academy_storm_pair" };
		for ( const char *role : protectedRoles ) {
			Check( jkx::EncounterRole( role, settings.academyScene ) == jkx::encounterRole_t::Protected,
				   "protected encounter profile" );
		}
	}
	settings.academyScene	 = false;
	settings.jk2Campaign	 = true;
	actor.actorSpawnDef[ 0 ] = 0;
	actor.actorKind			 = MAP_ACTOR_STORMTROOPER;
	Check( EncounterDecision( settings, actor ) == ENCOUNTER_SCRIPT, "direct actor identity" );
	actor.targetName[ 0 ] = 0;
	Check( EncounterDecision( settings, actor ) == ENCOUNTER_ELIGIBLE, "direct ordinary infantry" );
	actor.actorKind = MAP_ACTOR_JAN_ARMED_READY;
	Check( EncounterDecision( settings, actor ) == ENCOUNTER_PROTECTED, "direct companion" );
}

#include "Q3EncounterGeometryTest.inl"
#include "Q3FormationTest.inl"

static void TestWorldRay( ) {
	fixture_t	   fixture;
	const int	   brushCount = 4;
	unsigned char *planes	  = fixture.Allocate( LUMP_PLANES, ( brushCount * 6 + 1 ) * 16 );
	PutFloat( planes, 1 );
	PutFloat( planes + 12, 32 );
	unsigned char *shaders = fixture.Allocate( LUMP_SHADERS, 3 * 72 );
	for ( int i = 0; i < 3; ++i ) {
		memcpy( shaders + i * 72, "textures/test/brush", sizeof( "textures/test/brush" ) );
		PutInt( shaders + i * 72 + 68,
				i == 0 ? raven::CONTENTS_PLAYERCLIP : raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE );
	}
	PutInt( shaders + 72 + 64, raven::SURF_SKY );
	unsigned char *brushes				= fixture.Allocate( LUMP_BRUSHES, brushCount * 12 );
	unsigned char *sides				= fixture.Allocate( LUMP_BRUSH_SIDES, brushCount * 6 * 12 );
	const float	   startX[ brushCount ] = { 10, 25, 40, 60 };
	for ( int i = 0; i < brushCount; ++i ) {
		PutInt( brushes + i * 12, i * 6 );
		PutInt( brushes + i * 12 + 4, 6 );
		PutInt( brushes + i * 12 + 8, i < 2 ? i : 2 );
		for ( int side = 0; side < 6; ++side ) {
			const int	   index	= i * 6 + side;
			const bool	   negative = ( side & 1 ) != 0;
			unsigned char *plane	= planes + ( index + 1 ) * 16;
			PutFloat( plane + ( side / 2 ) * 4, negative ? -1 : 1 );
			PutFloat( plane + 12, side >= 2 ? 128 : ( negative ? -startX[ i ] : startX[ i ] + 10 ) );
			PutInt( sides + index * 12, index + 1 );
			PutInt( sides + index * 12 + 4, i < 2 ? i : 2 );
			PutInt( sides + index * 12 + 8, -1 );
		}
	}
	unsigned char *leaves = fixture.Allocate( LUMP_LEAVES, 2 * 48 );
	PutInt( fixture.lumps[ LUMP_NODES ].Ptr( ) + 8, -2 );
	PutInt( leaves + 40, 0 );
	PutInt( leaves + 44, 3 );
	PutInt( leaves + 48 + 40, 3 );
	PutInt( leaves + 48 + 44, 2 );
	unsigned char *references = fixture.Allocate( LUMP_LEAF_BRUSHES, 5 * 4 );
	const int	   order[]	  = { 3, 2, 1, 0, 1 };
	for ( int i = 0; i < 5; ++i ) {
		PutInt( references + i * 4, order[ i ] );
	}
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 36, brushCount );
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	bspModel_t					world;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !bsp.ReadModel( 0, world ) ) {
		Check( false, "world ray fixture could not open" );
		return;
	}
	const double  start[ 3 ]		= { 0, 0, 0 };
	const double  inside[ 3 ]		= { 45, 0, 0 };
	const double  end[ 3 ]			= { 80, 0, 0 };
	const double  shortRay[ 3 ]		= { 36, 0, 0 };
	const double  tangentStart[ 3 ] = { 0, 128, 0 };
	const double  tangentEnd[ 3 ]	= { 80, 128, 0 };
	bspSettings_t limits;
	uint64_t	  work = 1024;
	worldRay_t	  hit;
	Check( TraceWorldRay( bsp, world, start, end, limits, work, hit ) && hit.brush == 2 && hit.side == 13 &&
			   hit.fraction == 0.5 && !hit.startSolid && work < 1024,
		   "world ray did not select nearest opaque hit through BSP split" );
	Check( TraceWorldRay( bsp, world, start, shortRay, limits, work, hit ) && hit.brush == -1 && hit.fraction == 1,
		   "world ray hit sky or playerclip" );
	Check( TraceWorldRay( bsp, world, tangentStart, tangentEnd, limits, work, hit ) && hit.brush == -1,
		   "world ray tangent was counted as an obstruction" );
	Check( TraceWorldRay( bsp, world, inside, end, limits, work, hit ) && hit.startSolid && hit.brush == 2 &&
			   hit.fraction == 0,
		   "world ray failed to mark a solid start" );
	work = 1;
	Check( !TraceWorldRay( bsp, world, start, end, limits, work, hit ) && hit.brush == -1,
		   "world ray exposed a partial hit after budget exhaustion" );
	int cancelled	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancelled;
	work			 = 1024;
	Check( !TraceWorldRay( bsp, world, start, end, limits, work, hit ) && work == 1024,
		   "world ray ignored cancellation" );

	limits.cancelled = NULL;
	work			 = 100000;
	retainedLight_t		light;
	lightRaySettings_t	settings;
	settings.spacing = 32;
	pointLightBounds_t bounds;
	Check( TrimPointLight( bsp, world, light, settings, limits, work, bounds ) && bounds.trimmed &&
			   bounds.radius[ 0 ] == 56.5f && bounds.radius[ 1 ] == 64 && bounds.radius[ 2 ] == 64 &&
			   bounds.origin[ 0 ] == -7.5f && bounds.center[ 0 ] == 7.5f && ( bounds.escapedFaces & 2 ) == 0 &&
			   ( bounds.escapedFaces & 1 ) != 0,
		   "point trim lost the emitter offset, wall margin or escaped bound" );
	const float face[ 3 ][ 2 ]	 = { { -128, -128 }, { 256, -128 }, { -128, 256 } };
	const float triangleDepths[] = { 20, 55 };
	const float expectedRadii[]	 = { 46.5f, 56.5f };
	for ( int i = 0; i < 2; ++i ) {
		unsigned char *vertices = fixture.lumps[ LUMP_VERTICES ].Ptr( );
		for ( int vertex = 0; vertex < 3; ++vertex ) {
			PutFloat( vertices + vertex * 80, triangleDepths[ i ] );
			PutFloat( vertices + vertex * 80 + 4, face[ vertex ][ 0 ] );
			PutFloat( vertices + vertex * 80 + 8, face[ vertex ][ 1 ] );
		}
		const idList<unsigned char> geometryBytes = fixture.Build( );
		bspView_t					geometryBsp;
		bspModel_t					geometryWorld;
		worldTriangleTrace_t		geometryTrace;
		const bool					materialEligibility[] = { true, false, false };
		geometrySettings_t			geometrySettings;
		uint64_t					geometryWork = geometrySettings.limits.maximumReferences;
		Check( geometryBsp.Open( geometryBytes.Ptr( ), geometryBytes.Num( ) ) &&
				   geometryBsp.ReadModel( 0, geometryWorld ) &&
				   geometryTrace.Build( geometryBsp, materialEligibility, 3, geometrySettings, geometryWork ) &&
				   TrimPointLight( geometryBsp, geometryWorld, light, settings, limits, geometryWork, bounds,
								   &geometryTrace ) &&
				   bounds.trimmed && bounds.radius[ 0 ] == expectedRadii[ i ] &&
				   bounds.origin[ 0 ] + bounds.center[ 0 ] == light.origin[ 0 ],
			   "point trim did not preserve the nearer of brush and triangle hits" );
		idList<staticOccluderTriangle_t> native;
		staticOccluderTriangle_t		 prop;
		for ( int vertex = 0; vertex < 3; ++vertex ) {
			prop.points[ vertex ][ 0 ] = triangleDepths[ i ];
			prop.points[ vertex ][ 1 ] = face[ vertex ][ 0 ];
			prop.points[ vertex ][ 2 ] = face[ vertex ][ 1 ];
		}
		native.Append( prop );
		const bool noWorldMaterials[] = { false, false, false };
		Check( geometryTrace.Build( geometryBsp, noWorldMaterials, 3, geometrySettings, geometryWork, &native ) &&
				   TrimPointLight( geometryBsp, geometryWorld, light, settings, limits, geometryWork, bounds,
								   &geometryTrace ) &&
				   bounds.trimmed && bounds.radius[ 0 ] == expectedRadii[ i ] &&
				   bounds.origin[ 0 ] + bounds.center[ 0 ] == light.origin[ 0 ] && ( bounds.escapedFaces & 1 ) != 0,
			   "retained static prop trace did not preserve the nearer blocker, emitter or escaped face" );
	}
	light.protectedSource		= true;
	const uint64_t previousWork = work;
	Check( TrimPointLight( bsp, world, light, settings, limits, work, bounds ) && !bounds.trimmed && bounds.rays == 0 &&
			   previousWork == work,
		   "protected point light was traced or trimmed" );
	light.protectedSource = false;
	light.origin[ 0 ]	  = 45;
	Check( TrimPointLight( bsp, world, light, settings, limits, work, bounds ) && !bounds.trimmed && bounds.rays == 1,
		   "point trim accepted a start inside solid" );

	light.origin[ 0 ]	  = 0;
	light.direction[ 0 ]  = 0.8f;
	light.direction[ 1 ]  = 0.6f;
	light.direction[ 2 ]  = 0;
	light.targetDistance  = 64;
	light.targetRadius	  = 10;
	light.nativeRadius	  = 96;
	lightProjector_t spot = SpotlightProjector( light );
	projectorTrim_t	 projection;
	Check( TrimProjectorDepth( bsp, world, settings, limits, work, spot, projection ) && projection.trimmed &&
			   projection.tilted && spot.end[ 0 ] == 49 && spot.end[ 1 ] == 0 && spot.end[ 2 ] == 0 &&
			   spot.right[ 1 ] < 0,
		   "projector did not use the common oblique receiver cap" );
	light.direction[ 0 ] = -1;
	light.direction[ 1 ] = 0;
	spot				 = SpotlightProjector( light );
	Check( TrimProjectorDepth( bsp, world, settings, limits, work, spot, projection ) && !projection.trimmed &&
			   spot.end[ 0 ] == -96 && projection.rays > 0,
		   "projector did not preserve its original depth on escape" );
}

static void TestPatchCollisionMap( ) {
	fixture_t	   fixture;
	unsigned char *vertices = fixture.Allocate( LUMP_VERTICES, 9 * 80 );
	for ( int y = 0; y < 3; ++y ) {
		for ( int x = 0; x < 3; ++x ) {
			unsigned char *vertex = vertices + ( y * 3 + x ) * 80;
			PutFloat( vertex, float( x ) );
			PutFloat( vertex + 4, float( y ) );
			PutFloat( vertex + 8, x == 1 && y == 1 ? 4.0f : 0.0f );
		}
	}
	unsigned char *surface = fixture.lumps[ LUMP_SURFACES ].Ptr( );
	PutInt( surface + 8, MST_PATCH );
	PutInt( surface + 16, 9 );
	PutInt( surface + 24, 0 );
	PutInt( surface + 140, 3 );
	PutInt( surface + 144, 3 );
	unsigned char *shader = fixture.lumps[ LUMP_SHADERS ].Ptr( );
	PutInt( shader + 64, 0 );
	const unsigned int cases[] = { raven::CONTENTS_SOLID, raven::CONTENTS_TRANSLUCENT };
	for ( unsigned int contents : cases ) {
		PutInt( shader + 68, contents );
		const idList<unsigned char> bytes = fixture.Build( );
		bspView_t					bsp;
		mapReport_t					report;
		testFile_t					output;
		Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && WriteMap( bsp, 0, output, mapSettings_t( ), report ),
			   "collision patch fixture failed to export" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( ( strstr( text, "patchDef2" ) != NULL ) == ( contents == raven::CONTENTS_SOLID ),
			   "collision patch eligibility disagreed with source contents" );
		if ( contents == raven::CONTENTS_SOLID ) {
			Check( strstr( text, "/solid_translucent\"" ) != NULL && strstr( text, "( 1 1 4 0 0 )" ) != NULL,
				   "collision patch lost its collision material or curved control point" );
		}
	}
}

static void TestCollisionMap( ) {
	fixture_t	   fixture;
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 6 * 16 );
	for ( int i = 0; i < 6; ++i ) {
		PutFloat( planes + i * 16 + ( i / 2 ) * 4, i & 1 ? -1.0f : 1.0f );
		PutFloat( planes + i * 16 + 12, 32.0f );
	}
	unsigned char *shaders		 = fixture.Allocate( LUMP_SHADERS, 5 * 72 );
	const uint32_t contents[ 5 ] = { raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE,
									 raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE | raven::CONTENTS_TRANSLUCENT,
									 raven::CONTENTS_PLAYERCLIP | raven::CONTENTS_SHOTCLIP, 0, 0 };
	for ( int i = 0; i < 5; ++i ) {
		const char *name = i == 4 ? "textures/system/areaportal" : "textures/test/brush";
		memcpy( shaders + i * 72, name, strlen( name ) + 1 );
		PutInt( shaders + i * 72 + 68, int32_t( contents[ i ] ) );
	}
	unsigned char *brushes = fixture.Allocate( LUMP_BRUSHES, 5 * 12 );
	unsigned char *sides   = fixture.Allocate( LUMP_BRUSH_SIDES, 5 * 6 * 12 );
	for ( int i = 0; i < 5; ++i ) {
		PutInt( brushes + i * 12, i * 6 );
		PutInt( brushes + i * 12 + 4, 6 );
		PutInt( brushes + i * 12 + 8, i );
		for ( int side = 0; side < 6; ++side ) {
			unsigned char *record = sides + ( i * 6 + side ) * 12;
			PutInt( record, side );
			PutInt( record + 4, i );
			PutInt( record + 8, -1 );
		}
	}
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 36, 5 );
	idList<unsigned char>		bytes	 = fixture.Build( );
	const idList<unsigned char> original = bytes;
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "map fixture invalid" );
	mapSettings_t settings;
	settings.renderModel = "models/jk2/test.lwo";
	mapReport_t report;
	testFile_t	output;
	Check( WriteMap( bsp, 0, output, settings, report ), "native collision map export failed" );
	Check( report.brushes == 3 && report.opaqueBrushes == 1 && report.nonOpaqueBrushes == 1 &&
			   report.filteredBrushes == 1 && report.nonCollisionBrushes == 1 && report.sourceAreaPortals == 1,
		   "map collision classes or source portal provenance lost" );
	Check( report.references == 45 + uint64_t( bsp.RecordCount( LUMP_SURFACES ) ) &&
			   report.bytesWritten == uint64_t( output.bytes.Num( ) ),
		   "map work or output accounting wrong" );
	testFile_t repeat;
	Check( WriteMap( bsp, 0, repeat, settings, report ) && repeat.bytes.Num( ) == output.bytes.Num( ) &&
			   memcmp( repeat.bytes.Ptr( ), output.bytes.Ptr( ), output.bytes.Num( ) ) == 0,
		   "map output not deterministic" );
	PutInt( shaders + 3 * 72 + 68, raven::CONTENTS_NODROP );
	idList<unsigned char> volumeBytes = fixture.Build( );
	bspView_t			  volumeBsp;
	testFile_t			  volumeMap;
	mapReport_t			  volumeReport;
	Check( volumeBsp.Open( volumeBytes.Ptr( ), volumeBytes.Num( ) ) &&
			   WriteMap( volumeBsp, 0, volumeMap, settings, volumeReport ) &&
			   volumeReport.brushes == report.brushes && volumeReport.nonCollisionBrushes == report.nonCollisionBrushes,
		   "no-drop volume changed collision" );
	volumeMap.bytes.Append( 0 );
	const char *volumeText = reinterpret_cast<const char *>( volumeMap.bytes.Ptr( ) );
	Check( strstr( volumeText, "\"model\" \"q3_nodrop_3\"" ) && strstr( volumeText, "\"jkx_noDropVolume\" \"1\"" ) &&
			   strstr( volumeText, "textures/common/trigmulti" ),
		   "no-drop contents lost its trigger hull" );
	PutInt( shaders + 3 * 72 + 68, 0 );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "( 1 0 0 -32 )" ) != NULL && strstr( text, "( -1 0 0 -32 )" ) != NULL,
		   "native plane equation or source side orientation changed" );
	Check( strstr( text, "/solid_translucent\"" ) != NULL && strstr( text, "/filtered_5\"" ) != NULL &&
			   strstr( text, "\"origin\" \"0 0 0\"\n\"noFlood\" \"1\"" ) != NULL &&
			   strstr( text, settings.renderModel ) != NULL,
		   "map material assignment or model transform changed" );
	const char *portal = strstr( text, "textures/editor/visportal" );
	Check( portal != NULL && strstr( portal + 1, "textures/editor/visportal" ) == NULL &&
			   strstr( portal, "textures/common/nodraw" ) != NULL,
		   "source areaportal did not emit exactly one native portal face" );
	settings.inlineWorld = true;
	testFile_t inlined;
	Check( WriteMap( bsp, 0, inlined, settings, report ), "native world inlining export failed" );
	inlined.bytes.Append( 0 );
	const char *inlinedText = reinterpret_cast<const char *>( inlined.bytes.Ptr( ) );
	Check( strstr( text, "\"inline\" \"1\"" ) == NULL &&
			   strstr( inlinedText, "\"inline\" \"1\"\n\"noclipmodel\" \"1\"" ) != NULL,
		   "native world inlining was not confined to the selected output" );
	settings.inlineWorld = false;
	testFile_t materials;
	Check( WriteCollisionMaterials( materials, settings, report ), "collision helpers failed" );
	materials.bytes.Append( 0 );
	const char *definitions = reinterpret_cast<const char *>( materials.bytes.Ptr( ) );
	Check(
		strstr( definitions, "/opaque\n{\nqer_editorimage textures/common/caulk.tga\nnoShadows\nforceOpaque\n}" ) !=
				NULL &&
			strstr(
				definitions,
				"/solid_translucent\n{\nqer_editorimage textures/common/nodrawsolid.tga\nnoShadows\ntranslucent\n}" ) !=
				NULL &&
			strstr( definitions,
					"/filtered_5\n{\nqer_editorimage "
					"textures/common/"
					"player_clip.tga\nnoShadows\ntranslucent\nnonsolid\nplayerclip\nprojectileclip\nshotclip\n}" ) !=
				NULL,
		"helper opacity/filtered collision regression" );
	Check( strstr( definitions, "/filtered_0\n{\nqer_editorimage textures/common/nodraw.tga\n" ) &&
			   strstr( definitions, "/filtered_2\n{\nqer_editorimage textures/common/monster_clip.tga\n"
									"noShadows\ntranslucent\nnonsolid\nmonsterclip\n}" ) &&
			   strstr( definitions, "/filtered_3\n{\nqer_editorimage textures/common/clip.tga\n" ) &&
			   strstr( definitions, "/filtered_4\n{\nqer_editorimage textures/common/shotclip.tga\n" ) &&
			   strstr( definitions, "/filtered_7\n{\nqer_editorimage textures/common/full_clip.tga\n" ) &&
			   strstr( definitions, "/filtered_8\n{\nqer_editorimage textures/editor/aassolid.tga\n"
									"noShadows\ntranslucent\nnonsolid\naassolid\n}" ) &&
			   strstr( definitions, "/filtered_15\n{\nqer_editorimage textures/common/full_clip.tga\n" ),
		   "collision editor images do not distinguish clip contents" );
	testFile_t failure;
	failure.quota = 40;
	Check( !WriteMap( bsp, 0, failure, settings, report ) && report.error == MAP_WRITE_ERROR,
		   "short map write accepted" );
	settings.outputLimit = 32;
	testFile_t limited;
	Check( !WriteMap( bsp, 0, limited, settings, report ) && report.error == MAP_OUTPUT_LIMIT &&
			   limited.bytes.Num( ) <= 32,
		   "map output limit ignored" );
	settings				= mapSettings_t( );
	settings.materialPrefix = "textures/../invalid";
	testFile_t invalid;
	Check( !WriteMap( bsp, 0, invalid, settings, report ) && report.error == MAP_BAD_INPUT &&
			   invalid.bytes.Num( ) == 0,
		   "unsafe material namespace accepted" );
	settings							 = mapSettings_t( );
	settings.geometry.limits.memoryLimit = size_t( bytes.Num( ) );
	Check( !WriteMap( bsp, 0, invalid, settings, report ) && report.geometry.error == GEOMETRY_MEMORY_LIMIT,
		   "map memory limit ignored" );
	settings								   = mapSettings_t( );
	settings.geometry.limits.maximumReferences = 5;
	Check( !WriteMap( bsp, 0, invalid, settings, report ) && report.geometry.error == GEOMETRY_WORK_LIMIT,
		   "map shared work limit ignored" );
	settings = mapSettings_t( );
	testFile_t cancelled;
	settings.geometry.limits.cancelled = CancelAfterWrite;
	settings.geometry.limits.context   = &cancelled;
	Check( !WriteMap( bsp, 0, cancelled, settings, report ) && report.geometry.error == GEOMETRY_CANCELLED,
		   "map mid-output cancellation ignored" );
	Check( bytes.Num( ) == original.Num( ) && memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0,
		   "map export changed source payload" );
	const unsigned int feedbackFlags = raven::SURF_METALSTEPS | raven::SURF_SLICK | raven::SURF_NODAMAGE |
									   raven::SURF_NOIMPACT | raven::SURF_NOMARKS | raven::SURF_NOSTEPS;
	PutInt( shaders + 64, int( feedbackFlags ) );
	PutInt( shaders + 72 + 64, RavenMaterialId( "glass" ) | raven::SURF_NOIMPACT );
	PutInt( shaders + 144 + 64, RavenMaterialId( "solidwood" ) );
	bytes = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "typed collision source invalid" );
	settings			   = mapSettings_t( );
	settings.surfaceSource = &bsp;
	testFile_t typedMap;
	Check( WriteMap( bsp, 0, typedMap, settings, report ) && report.brushes == 3 &&
			   report.opaqueBrushes == 1 && report.nonOpaqueBrushes == 1 && report.filteredBrushes == 1,
		   "surface metadata changed collision/opacity classes" );
	typedMap.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( typedMap.bytes.Ptr( ) );
	Check( strstr( text, "/opaque/surface_95\"" ) && strstr( text, "/solid_translucent/surface_132\"" ) &&
			   strstr( text, "/filtered_5/surface_32\"" ),
		   "per-side collision feedback references lost" );
	testFile_t typedMaterials;
	Check( WriteCollisionMaterials( typedMaterials, settings, report ), "typed collision declarations failed" );
	typedMaterials.bytes.Append( 0 );
	definitions = reinterpret_cast<const char *>( typedMaterials.bytes.Ptr( ) );
	Check( strstr( definitions,
				   "/opaque/"
				   "surface_95\n{\nqer_editorimage "
				   "textures/common/"
				   "caulk.tga\nnoShadows\nmetal\nslick\nnodamage\nnoimpact\nnoOverlays\nnosteps\nforceOpaque\n}" ) &&
			   strstr( definitions, "/solid_translucent/surface_132\n{\nqer_editorimage "
									"textures/common/nodrawsolid.tga\nnoShadows\nglass\nnoimpact\ntranslucent\n}" ),
		   "typed helper feedback changed opaque versus transparent semantics" );
	bspView_t differentSource;
	Check( differentSource.Open( bytes.Ptr( ), bytes.Num( ) ), "secondary typed source invalid" );
	settings.surfaceSource = &differentSource;
	testFile_t mismatched;
	Check( !WriteMap( bsp, 0, mismatched, settings, report ) && report.error == MAP_BAD_INPUT &&
			   mismatched.bytes.Num( ) == 0,
		   "collision geometry accepted another declaration source" );
	for ( unsigned int material = 0; material < 32; ++material ) {
		const nativeSurfaceProfile_t source =
			NativeRavenSurface( material | raven::SURF_SLICK | raven::SURF_FORCEFIELD );
		const nativeSurfaceProfile_t restored = NativeSurfaceFromKey( NativeSurfaceKey( source ) );
		Check( restored.type == source.type && restored.flags == source.flags && restored.step == source.step &&
				   !restored.metalSteps,
			   "Raven surface key lost feedback or flags" );
		const nativeSurfaceProfile_t clank = NativeRavenSurface( material | raven::SURF_METALSTEPS );
		for ( int i = 0; i < 2; ++i ) {
			const bool					 steps = i != 0;
			const nativeSurfaceProfile_t plain = NativeSurfaceFromKey( NativeSurfaceKey( source, steps ), steps );
			const nativeSurfaceProfile_t metal = NativeSurfaceFromKey( NativeSurfaceKey( clank, steps ), steps );
			Check( !plain.metalSteps && metal.metalSteps && plain.type == source.type && metal.type == clank.type,
				   "Outcast metalsteps inferred from Academy material" );
		}
	}
	Check( RavenSurfaceStep( RavenMaterialId( "hollowmetal" ) ) == STEP_PIPE &&
			   RavenSurfaceStep( RavenMaterialId( "longgrass" ) ) == STEP_GRASS &&
			   RavenSurfaceStep( RavenMaterialId( "shortgrass" ) ) == STEP_GRASS &&
			   RavenSurfaceStep( RavenMaterialId( "carpet" ) ) == STEP_RUG &&
			   RavenSurfaceStep( RavenMaterialId( "dirt" ) ) == STEP_DIRT &&
			   RavenSurfaceStep( RavenMaterialId( "gravel" ) ) == STEP_GRAVEL,
		   "Raven ground feedback selection" );
	Check( NativeRavenSurface( feedbackFlags ).type == SURFACE_METAL &&
			   NativeRavenSurface( feedbackFlags ).flags == 31 &&
			   NativeRavenSurface( unsigned( RavenMaterialId( "solidwood" ) ) | raven::SURF_METALSTEPS ).type ==
				   SURFACE_WOOD &&
			   RavenMaterialId( "HOLLOWMETAL" ) == 4 && RavenMaterialId( "not-a-material" ) == -1,
		   "Raven surface type mapping or typed-material precedence failed" );
}

static void TestMd3WeaponTagTrack( ) {
	unsigned char bytes[ 444 ] = { };
	memcpy( bytes, "IDP3", 4 );
	PutInt( bytes + 4, 15 );
	PutInt( bytes + 76, 2 );
	PutInt( bytes + 80, 1 );
	PutInt( bytes + 92, 108 );
	PutInt( bytes + 96, 220 );
	PutInt( bytes + 100, sizeof( bytes ) );
	PutInt( bytes + 104, sizeof( bytes ) );
	const float axes[ 2 ][ 9 ] = { { 1, 0, 0, 0, 1, 0, 0, 0, 1 }, { 0, 1, 0, -1, 0, 0, 0, 0, 1 } };
	for ( int frame = 0; frame < 2; ++frame ) {
		unsigned char *tag = bytes + 220 + frame * 112;
		memcpy( tag, "tag_weapon", sizeof( "tag_weapon" ) );
		PutFloat( tag + 64, float( 1 + frame ) );
		for ( int axis = 0; axis < 9; ++axis ) {
			PutFloat( tag + 76 + axis * 4, axes[ frame ][ axis ] );
		}
	}
	bspSettings_t		 limits;
	idList<md3TagPose_t> track;
	if ( !ReadMd3TagTrack( bytes, sizeof( bytes ), "tag_weapon", true, limits, track ) || track.Num( ) != 2 ) {
		Check( false, "tag-only MD3 weapon track rejected" );
		return;
	}
	Check( track[ 1 ].origin[ 0 ] == 2.0f && track[ 1 ].axis[ 0 ][ 1 ] == 1.0f,
		   "MD3 tag positions and axes were lost" );
	surfaceMesh_t  meshes[ 2 ];
	surfaceMesh_t &mesh = meshes[ 0 ];
	mesh.valid		= true;
	mesh.renderable = true;
	mesh.vertices.SetNum( 3 );
	for ( int vertex = 0; vertex < 3; ++vertex ) {
		mesh.vertices[ vertex ] = meshVertex_t( );
		mesh.indices.Append( vertex );
	}
	mesh.vertices[ 1 ].xyz[ 0 ] = 1;
	mesh.vertices[ 2 ].xyz[ 1 ] = 1;
	meshes[ 1 ]					= mesh;
	for ( int vertex = 0; vertex < meshes[ 1 ].vertices.Num( ); ++vertex ) {
		meshes[ 1 ].vertices[ vertex ].xyz[ 0 ] += 10;
	}
	const char *const  materials[] = { "test/body", "test/scope" };
	const md3TagPose_t flash	= { { 2, 0, 0 }, { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
	testFile_t		   nativeMesh;
	testFile_t		   anim;
	Check( WriteMd5TaggedWeaponMesh( nativeMesh, meshes, 2, materials, track[ 0 ], flash, limits ) &&
			   WriteMd5TaggedWeaponAnim( anim, meshes, 2, track.Ptr( ), track.Num( ), flash, 20, limits ),
		   "rigid native weapon export failed" );
	nativeMesh.bytes.Append( 0 );
	anim.bytes.Append( 0 );
	const char *meshText = reinterpret_cast<const char *>( nativeMesh.bytes.Ptr( ) );
	const char *animText = reinterpret_cast<const char *>( anim.bytes.Ptr( ) );
	Check( strstr( meshText, "numMeshes 2" ) != NULL && strstr( meshText, "\"test/body\"" ) != NULL &&
			   strstr( meshText, "\"test/scope\"" ) != NULL && strstr( animText, "( 12.01 1.01 0.01 )" ) != NULL,
		   "native weapon loses the separate scope material or animation bounds" );
	Check( strstr( meshText, "\"tag_flash\" 1 ( 3 0 0 )" ) != NULL &&
			   strstr( meshText, "weight 1 1 1 ( 1 0 0 )" ) != NULL &&
			   strstr( animText, "\"origin\" -1 0 0\n\"tag_weapon\" 0 63 0\n\"tag_flash\" 1 0 6" ) != NULL &&
			   strstr( animText, "frame 1 {\n2 0 0 " ) != NULL,
		   "native weapon loses fixed root, animated weight or parent-space flash" );
	PutFloat( bytes + 220 + 112 + 76 + 8 * 4, -1 );
	Check( !ReadMd3TagTrack( bytes, sizeof( bytes ), "tag_weapon", true, limits, track ) && track.Num( ) == 0,
		   "reflected MD3 tag accepted" );
	limits.maximumReferences = 1;
	Check( !ReadMd3TagTrack( bytes, sizeof( bytes ), "tag_weapon", true, limits, track ),
		   "MD3 tag track exceeds reference budget" );
}

static void TestStaticMd3( ) {
	unsigned char bytes[ 400 ] = { };
	memcpy( bytes, "IDP3", 4 );
	PutInt( bytes + 4, 15 );
	PutInt( bytes + 76, 1 );
	PutInt( bytes + 84, 1 );
	PutInt( bytes + 92, 108 );
	PutInt( bytes + 96, 164 );
	PutInt( bytes + 100, 164 );
	PutInt( bytes + 104, sizeof( bytes ) );
	unsigned char *surface = bytes + 164;
	memcpy( surface, "IDP3", 4 );
	PutInt( surface + 72, 1 );
	PutInt( surface + 76, 1 );
	PutInt( surface + 80, 3 );
	PutInt( surface + 84, 1 );
	PutInt( surface + 88, 108 );
	PutInt( surface + 92, 120 );
	PutInt( surface + 96, 188 );
	PutInt( surface + 100, 212 );
	PutInt( surface + 104, 236 );
	PutInt( surface + 112, 1 );
	PutInt( surface + 116, 2 );
	memcpy( surface + 120, "models/test/panel.tga", sizeof( "models/test/panel.tga" ) );
	PutFloat( surface + 188, 1.25f );
	PutFloat( surface + 192, -0.75f );
	surface[ 212 ] = 0xc0;
	surface[ 213 ] = 0xff; // -1 on X.
	surface[ 218 ] = 64;   // Approximate +X authored normal.
	surface[ 220 ] = 64;
	surface[ 230 ] = 64;

	bspSettings_t		  limits;
	idList<surfaceMesh_t> meshes;
	idList<unsigned char> animated;
	animated.SetNum( 480 );
	memset( animated.Ptr( ), 0, 480 );
	memcpy( animated.Ptr( ), bytes, 164 );
	memcpy( animated.Ptr( ) + 220, surface, 236 );
	PutInt( animated.Ptr( ) + 76, 2 );
	PutInt( animated.Ptr( ) + 96, 220 );
	PutInt( animated.Ptr( ) + 100, 220 );
	PutInt( animated.Ptr( ) + 104, 480 );
	PutInt( animated.Ptr( ) + 220 + 72, 2 );
	PutInt( animated.Ptr( ) + 220 + 104, 260 );
	animated[ 456 ] = 42;
	int frames		= 0;
	Check( Md3DeclaredFrames( bytes, sizeof( bytes ) ) == 1 &&
			   Md3DeclaredFrames( animated.Ptr( ), animated.Num( ) ) == 2 &&
			   Md3DeclaredFrames( animated.Ptr( ), 79 ) == 0,
		   "scripted prop frame classification" );
	Check( !ReadStaticMd3( animated.Ptr( ), animated.Num( ), limits, meshes ) &&
			   ReadStaticMd3( animated.Ptr( ), animated.Num( ), limits, meshes, &frames ) && frames == 2,
		   "MD3 animation must require explicit frame retention" );
	idList<const char *> bindings;
	bindings.Append( "textures/jk3/switch" );
	Check( BindMd3Frames( animated, bindings ) && animated[ 456 ] == 42 &&
			   strcmp( reinterpret_cast<const char *>( animated.Ptr( ) + 340 ), bindings[ 0 ] ) == 0,
		   "MD3 material binding corrupted a vertex frame" );
	Check( BindMd3Frames( animated, bindings, 0.7f ) && animated[ 456 ] == 29 && animated[ 432 ] == 211 &&
			   animated[ 433 ] == 255 && animated[ 438 ] == 64,
		   "CTF flag must scale both frames without changing packed normals" );
	Check( BindMd3Frames( animated, bindings, 2.0f ) && animated[ 456 ] == 58 && animated[ 432 ] == 166 &&
			   animated[ 433 ] == 255 && animated[ 438 ] == 64,
		   "AUTOANIMATE must scale signed coordinates in every frame without changing normals" );
	animated[ 457 ] = 64;
	Check( !BindMd3Frames( animated, bindings, 2.0f ), "MD3 accepted a scaled vertex past signed 16-bit range" );
	PutInt( animated.Ptr( ) + 220 + 72, 1 );
	Check( !ReadStaticMd3( animated.Ptr( ), animated.Num( ), limits, meshes, &frames ),
		   "MD3 accepted a surface missing a vertex frame" );
	if ( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ) ) {
		Check( false, "static MD3 fixture failed to decode" );
		return;
	}
	const surfaceMesh_t &mesh = meshes[ 0 ];
	Check( meshes.Num( ) == 1 && strcmp( mesh.shader.name, "models/test/panel.tga" ) == 0 &&
			   mesh.vertices[ 0 ].xyz[ 0 ] == -1 && mesh.vertices[ 0 ].normal[ 0 ] > 0.999f &&
			   mesh.vertices[ 0 ].st[ 0 ] == 1.25f && mesh.vertices[ 0 ].st[ 1 ] == -0.75f && mesh.indices[ 0 ] == 0 &&
			   mesh.indices[ 1 ] == 1 && mesh.indices[ 2 ] == 2,
		   "MD3 coordinates, UVs, normal or source winding changed" );
	lwoSettings_t	  settings;
	const char *const materialNames[] = { "textures/jk2/panel" };
	settings.materialNames			  = materialNames;
	settings.materialNameCount		  = 1;
	testFile_t	output;
	lwoReport_t report;
	Check( WriteLwoStaticMeshes( meshes, output, settings, report ) && report.vertices == 3 && report.triangles == 1 &&
			   report.materials == 1,
		   "MD3 native LWO export failed" );
	const unsigned char *tags	 = Chunk( output, "TAGS" );
	const unsigned char *normals = Chunk( output, "VMAP", 2 );
	const unsigned char *uv		 = Chunk( output, "VMAP" );
	Check( tags && memcmp( tags, materialNames[ 0 ], strlen( materialNames[ 0 ] ) ) == 0 && normals &&
			   memcmp( normals, "NORM", 4 ) == 0 && BigFloat( normals + 16 ) > 0.999f && uv &&
			   BigFloat( uv + 12 ) == 1.25f && BigFloat( uv + 16 ) == 1.75f,
		   "MD3 native LWO lost material, normal or UV conversion" );
	testFile_t repeated;
	Check( WriteLwoStaticMeshes( meshes, repeated, settings, report ) && repeated.bytes.Num( ) == output.bytes.Num( ) &&
			   memcmp( output.bytes.Ptr( ), repeated.bytes.Ptr( ), output.bytes.Num( ) ) == 0,
		   "MD3 native LWO export is nondeterministic" );
	// Several retail MD3 surfaces bind the same native material. Identity
	// must not depend on bytes beyond the terminating NUL in a tag buffer.
	idList<surfaceMesh_t> aliases;
	aliases.SetNum( 5 );
	for ( int index = 0; index < aliases.Num( ); ++index ) {
		aliases[ index ] = mesh;
	}
	const char *const aliasNames[] = { "textures/jk2/panel", "textures/jk2/panel", "textures/jk2/panel",
									   "textures/jk2/panel", "textures/jk2/other" };
	lwoSettings_t	  aliasSettings;
	aliasSettings.materialNames		= aliasNames;
	aliasSettings.materialNameCount = 5;
	testFile_t canonical;
	Check( WriteLwoStaticMeshes( aliases, canonical, aliasSettings, report ) && report.materials == 2,
		   "repeated static MD3 surfaces produced duplicate material identities" );
	const unsigned char *aliasGroups = Chunk( canonical, "PTAG" );
	Check( aliasGroups != NULL && Big32( aliasGroups - 4 ) == 24, "static MD3 material ownership table lost faces" );
	if ( aliasGroups != NULL && Big32( aliasGroups - 4 ) == 24 ) {
		for ( int face = 0; face < 5; ++face ) {
			const int tag = ( int( aliasGroups[ 6 + face * 4 ] ) << 8 ) | aliasGroups[ 7 + face * 4 ];
			Check( tag == ( face < 4 ? 1 : 0 ), "deduplication changed static MD3 face material ownership" );
		}
	}
	for ( int round = 0; round < 8; ++round ) {
		idList<unsigned char> churn;
		churn.SetNum( 16 * ( 320 + sizeof( int ) ) );
		for ( int byte = 0; byte < churn.Num( ); ++byte ) {
			churn[ byte ] = static_cast<unsigned char>( byte * 17 + round * 31 );
		}
		churn.Clear( );
		testFile_t shuffled;
		Check( WriteLwoStaticMeshes( aliases, shuffled, aliasSettings, report ) && report.materials == 2 &&
				   shuffled.bytes.Num( ) == canonical.bytes.Num( ) &&
				   memcmp( shuffled.bytes.Ptr( ), canonical.bytes.Ptr( ), canonical.bytes.Num( ) ) == 0,
			   "static MD3 material tags depend on prior allocation contents" );
	}
	const float	  scale[]			  = { 2, 1, 1 };
	const float	  axis[ 3 ][ 3 ]	  = { { 0, 1, 0 }, { -1, 0, 0 }, { 0, 0, 1 } };
	const float	  reflected[ 3 ][ 3 ] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 } };
	meshVertex_t &first				  = meshes[ 0 ].vertices[ 0 ];
	first.normal[ 0 ]				  = 0.70710678f;
	first.normal[ 1 ]				  = 0.70710678f;
	first.normal[ 2 ]				  = 0;
	uint64_t work					  = 2;
	Check( !TransformStaticMd3( meshes, scale, axis, limits, work ) && first.xyz[ 0 ] == -1,
		   "under-budget MD3 transform modified source geometry" );
	work = 3;
	Check( !TransformStaticMd3( meshes, scale, reflected, limits, work ) && work == 3 && first.xyz[ 0 ] == -1,
		   "reflected MD3 transform did not preserve winding on rejection" );
	Check( TransformStaticMd3( meshes, scale, axis, limits, work ) && work == 0 && first.xyz[ 0 ] == 0 &&
			   first.xyz[ 1 ] == -2 && fabs( first.normal[ 0 ] + 0.89442719f ) < 0.00001f &&
			   fabs( first.normal[ 1 ] - 0.4472136f ) < 0.00001f && first.st[ 0 ] == 1.25f && first.st[ 1 ] == -0.75f &&
			   meshes[ 0 ].indices[ 2 ] == 2,
		   "placed MD3 pose lost rotation, inverse-scale smooth normals, UVs or winding" );
	Check( !ReadStaticMd3( bytes, sizeof( bytes ) - 1, limits, meshes ) && meshes.Num( ) == 0,
		   "MD3 parser exposed truncated geometry" );
	PutInt( surface + 116, 3 );
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 accepted an out-of-range index" );
	PutInt( surface + 116, 2 );
	PutInt( surface + 96, 120 );
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 accepted overlapping blocks" );
	PutInt( surface + 96, 188 );
	PutInt( surface + 188, 0x7fc00000 );
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 accepted a nonfinite UV" );
	PutFloat( surface + 188, 1.25f );
	limits.maximumReferences = 1;
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 ignored work budget" );
	limits			   = bspSettings_t( );
	limits.memoryLimit = sizeof( bytes );
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 ignored memory budget" );
	limits			 = bspSettings_t( );
	int cancelAfter	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancelAfter;
	Check( !ReadStaticMd3( bytes, sizeof( bytes ), limits, meshes ), "MD3 ignored cancellation" );
}

static void TestLwoExport( ) {
	fixture_t fixture;
	PutFloat( fixture.lumps[ LUMP_VERTICES ].Ptr( ) + 80 + 4, 7 );
	PutFloat( fixture.lumps[ LUMP_VERTICES ].Ptr( ) + 80 + 8, 11 );
	fixture.lumps[ LUMP_VERTICES ][ 67 ] = 128;
	idList<unsigned char>		bytes	 = fixture.Build( );
	const idList<unsigned char> original = bytes;
	bspView_t					bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "LWO source rejected" );
	testFile_t	output;
	lwoReport_t report;
	Check( WriteLwoModel( bsp, 0, output, lwoSettings_t( ), report ), "LWO export failed" );
	Check( report.materials == 1 && report.vertices == 3 && report.triangles == 1, "LWO counts changed" );
	Check( output.bytes.Num( ) > 12 && Big32( output.bytes.Ptr( ) + 4 ) == uint32_t( output.bytes.Num( ) - 8 ),
		   "FORM length mismatch" );
	Check( report.bytesWritten == uint64_t( output.bytes.Num( ) ), "LWO write accounting mismatch" );
	const unsigned char *points = Chunk( output, "PNTS" );
	const unsigned char *uv		= Chunk( output, "VMAP" );
	const unsigned char *color	= Chunk( output, "VMAP", 1 );
	const unsigned char *normal = Chunk( output, "VMAP", 2 );
	Check( points && BigFloat( points + 12 + 4 ) == 11 && BigFloat( points + 12 + 8 ) == 7,
		   "LWO axis conversion changed" );
	Check( uv && memcmp( uv, "TXUV", 4 ) == 0 && BigFloat( uv + 16 ) == 1, "LWO V coordinate conversion changed" );
	Check( color && memcmp( color, "RGBA", 4 ) == 0 && BigFloat( color + 26 ) == 128.0f / 255.0f,
		   "LWO vertex alpha lost" );
	Check( normal && memcmp( normal, "NORM", 4 ) == 0 && BigFloat( normal + 20 ) == 1, "LWO normal map lost" );
	Check( memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0, "LWO export mutated BSP" );
	testFile_t repeated;
	Check( WriteLwoModel( bsp, 0, repeated, lwoSettings_t( ), report ) &&
			   repeated.bytes.Num( ) == output.bytes.Num( ) &&
			   memcmp( repeated.bytes.Ptr( ), output.bytes.Ptr( ), output.bytes.Num( ) ) == 0,
		   "LWO export is nondeterministic" );
	// Ambiguous or unsupported fragments remain ordinary LWO triangles.
	idList<unsigned char> owners;
	owners.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
	memset( owners.Ptr( ), 0, owners.Num( ) );
	owners[ 0 ] = 1;
	idList<siblingUV_t> materials;
	materials.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
	for ( int i = 0; i < materials.Num( ); ++i ) {
		materials[ i ] = SIBLING_UV_REPEAT;
	}
	lwoSettings_t siblingSettings;
	siblingSettings.siblingOwners	 = &owners;
	siblingSettings.siblingMaterials = materials.Ptr( );
	testFile_t marked;
	Check( WriteLwoModel( bsp, 0, marked, siblingSettings, report ), "sibling metadata export failed" );
	const unsigned char *range = Chunk( marked, "Q3SG" );
	Check( range && Big32( range ) == 0 && Big32( range + 4 ) == 0 && Big32( range + 8 ) == 1 &&
			   Big32( range + 12 ) == 1 && report.triangles == 1,
		   "sibling metadata lost its source polygon" );
	owners[ 0 ] = 2;
	testFile_t ambiguous;
	Check( WriteLwoModel( bsp, 0, ambiguous, siblingSettings, report ) && !Chunk( ambiguous, "Q3SG" ) &&
			   report.triangles == 1,
		   "ambiguous sibling was nominated" );
	testFile_t shortWrite;
	shortWrite.quota = 40;
	Check( !WriteLwoModel( bsp, 0, shortWrite, lwoSettings_t( ), report ) && report.error == LWO_WRITE_ERROR &&
			   report.bytesWritten == 40,
		   "short write accepted" );
	lwoSettings_t settings;
	settings.outputLimit = 100;
	testFile_t untouched;
	Check( !WriteLwoModel( bsp, 0, untouched, settings, report ) && report.error == LWO_FORMAT_LIMIT &&
			   untouched.bytes.Num( ) == 0,
		   "output limit failed after writing" );
	settings							 = lwoSettings_t( );
	settings.geometry.limits.memoryLimit = bytes.Num( );
	Check( !WriteLwoModel( bsp, 0, untouched, settings, report ) && report.error == LWO_MEMORY_LIMIT,
		   "LWO memory budget ignored" );
	settings				= lwoSettings_t( );
	settings.materialPrefix = "../outside/";
	Check( !WriteLwoModel( bsp, 0, untouched, settings, report ) && report.error == LWO_BAD_MATERIAL &&
			   untouched.bytes.Num( ) == 0,
		   "unsafe material identity accepted" );

	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 68, raven::CONTENTS_FOG );
	const idList<unsigned char> fogBytes = fixture.Build( );
	bspView_t					fogBsp;
	Check( fogBsp.Open( fogBytes.Ptr( ), fogBytes.Num( ) ), "fog surface model source rejected" );
	const char *materialNames[] = { NULL };
	settings					= lwoSettings_t( );
	settings.omitFogBoundaries	= true;
	settings.materialNames		= materialNames;
	settings.materialNameCount	= 1;
	Check( !WriteLwoModel( fogBsp, 0, untouched, settings, report ) && report.error == LWO_BAD_MODEL &&
			   report.nonDrawingSurfaces == 1 && untouched.bytes.Num( ) == 0,
		   "volume-only fog emitted a drawing surface" );
	materialNames[ 0 ] = "textures/test/fogwater";
	testFile_t fogWater;
	Check( WriteLwoModel( fogBsp, 0, fogWater, settings, report ) && report.triangles == 1 &&
			   report.nonDrawingSurfaces == 0,
		   "fog-marked surface with a drawable material was omitted" );
}

static void TestLwoLargeIndices( ) {
	fixture_t fixture;
	fixture.Allocate( LUMP_VERTICES, 0xff01 * 80 );
	PutInt( fixture.lumps[ LUMP_SURFACES ].Ptr( ) + 16, 0xff01 );
	PutInt( fixture.lumps[ LUMP_INDICES ].Ptr( ), 0xff00 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "large-index BSP rejected" );
	testFile_t	output;
	lwoReport_t report;
	Check( WriteLwoModel( bsp, 0, output, lwoSettings_t( ), report ), "large-index LWO failed" );
	const unsigned char *polygons = Chunk( output, "POLS" );
	Check( polygons && Big32( polygons + 6 ) == 0xff00ff00u, "LWO VX boundary encoded incorrectly" );
	testFile_t	  cancelled;
	lwoSettings_t settings;
	settings.geometry.limits.cancelled = CancelAfterWrite;
	settings.geometry.limits.context   = &cancelled;
	Check( !WriteLwoModel( bsp, 0, cancelled, settings, report ) && report.geometry.error == GEOMETRY_CANCELLED &&
			   cancelled.bytes.Num( ) > 0,
		   "mid-stream cancellation ignored" );
}

static void TestLwoMaterialIdentity( ) {
	fixture_t	   fixture;
	unsigned char *shaders = fixture.Allocate( LUMP_SHADERS, 144 );
	memcpy( shaders, "Textures/Test/Lamp", sizeof( "Textures/Test/Lamp" ) );
	memcpy( shaders + 72, "textures/test/lamp", sizeof( "textures/test/lamp" ) );
	const idList<unsigned char> originalSurface = fixture.lumps[ LUMP_SURFACES ];
	unsigned char			   *surfaces		= fixture.Allocate( LUMP_SURFACES, 296 );
	memcpy( surfaces, originalSurface.Ptr( ), 148 );
	memcpy( surfaces + 148, originalSurface.Ptr( ), 148 );
	PutInt( surfaces + 148, 1 );
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 28, 2 );
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "material identity fixture rejected" );
	testFile_t	file;
	lwoReport_t report;
	Check( WriteLwoModel( bsp, 0, file, lwoSettings_t( ), report ) && report.materials == 1,
		   "canonical material identity was not deduplicated" );
	memset( shaders + 72, 0, 64 );
	memcpy( shaders + 72, "textures/aaa", sizeof( "textures/aaa" ) );
	bytes = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "sorted material fixture rejected" );
	testFile_t sorted;
	Check( WriteLwoModel( bsp, 0, sorted, lwoSettings_t( ), report ) && report.materials == 2,
		   "distinct materials merged" );
	const unsigned char *tags	= Chunk( sorted, "TAGS" );
	const unsigned char *groups = Chunk( sorted, "PTAG" );
	Check( tags && memcmp( tags, "textures/aaa", sizeof( "textures/aaa" ) ) == 0,
		   "material tags not deterministically sorted" );
	Check( groups && groups[ 7 ] == 1 && groups[ 11 ] == 0, "sorting changed polygon material ownership" );
	const char	 *bindings[ 2 ] = { "textures/jk2/fixture/one", "textures/jk2/fixture/two" };
	lwoSettings_t settings;
	settings.materialNames	   = bindings;
	settings.materialNameCount = 2;
	testFile_t bound;
	Check( WriteLwoModel( bsp, 0, bound, settings, report ) && report.materials == 2,
		   "native material table could not bind model" );
	tags   = Chunk( bound, "TAGS" );
	groups = Chunk( bound, "PTAG" );
	Check( tags && strcmp( reinterpret_cast<const char *>( tags ), bindings[ 0 ] ) == 0 && groups && groups[ 7 ] == 0 &&
			   groups[ 11 ] == 1,
		   "bound materials changed source-face ownership" );
	const char *chunks[ 3 ] = { "PNTS", "POLS", "VMAP" };
	for ( int i = 0; i < 3; ++i ) {
		const int count = i == 2 ? 3 : 1;
		for ( int j = 0; j < count; ++j ) {
			const unsigned char *before = Chunk( sorted, chunks[ i ], j );
			const unsigned char *after	= Chunk( bound, chunks[ i ], j );
			Check( before && after && Big32( before - 4 ) == Big32( after - 4 ) &&
					   memcmp( before, after, Big32( before - 4 ) ) == 0,
				   "material binding mutated geometry or attributes" );
		}
	}
	bindings[ 1 ] = bindings[ 0 ];
	testFile_t alias;
	Check( WriteLwoModel( bsp, 0, alias, settings, report ) && report.materials == 1,
		   "native material aliases were not deduplicated" );
	bindings[ 1 ] = NULL;
	testFile_t missing;
	Check( !WriteLwoModel( bsp, 0, missing, settings, report ) && report.error == LWO_BAD_MATERIAL &&
			   missing.bytes.Num( ) == 0,
		   "missing used binding silently fell back to source shader" );
	bindings[ 1 ] = "textures/../unsafe";
	Check( !WriteLwoModel( bsp, 0, missing, settings, report ) && report.error == LWO_BAD_MATERIAL,
		   "unsafe bound material path accepted" );
	settings.materialNameCount = 1;
	Check( !WriteLwoModel( bsp, 0, missing, settings, report ) && report.error == LWO_BAD_MATERIAL &&
			   missing.bytes.Num( ) == 0,
		   "incomplete material binding table accepted" );
	settings.materialNames	   = NULL;
	settings.materialNameCount = 2;
	Check( !WriteLwoModel( bsp, 0, missing, settings, report ) && report.error == LWO_BAD_MATERIAL,
		   "nonzero binding count without a table accepted" );
	settings.materialNames = bindings;
	bindings[ 1 ]		   = NULL;
	PutInt( shaders + 72 + 64, int( raven::SURF_NODRAW ) );
	bytes = fixture.Build( );
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "unused-binding fixture rejected" );
	testFile_t unused;
	Check( WriteLwoModel( bsp, 0, unused, settings, report ) && report.materials == 1 && report.nonDrawingSurfaces == 1,
		   "unused nodraw shader incorrectly required a native binding" );
}

static bool DecodeLightText( const char *text, retainedLightSet_t &lights,
							 const lightSettings_t &settings = lightSettings_t( ) ) {
	fixture_t fixture;
	const int length = int( strlen( text ) );
	memcpy( fixture.Allocate( LUMP_ENTITIES, length + 1 ), text, size_t( length ) + 1 );
	idList<unsigned char>		bytes	 = fixture.Build( );
	const idList<unsigned char> original = bytes;
	bspView_t					bsp;
	entityView_t				entities;
	const bool					opened = bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp );
	Check( opened, "light fixture envelope invalid" );
	const bool result = opened && lights.Open( entities, uint64_t( bytes.Num( ) ), settings );
	Check( bytes.Num( ) == original.Num( ) && memcmp( bytes.Ptr( ), original.Ptr( ), bytes.Num( ) ) == 0,
		   "retained light decoding changed source payload" );
	return result;
}

static void TestAmbientLight( ) {
	const char *cases[] = { "{\"classname\" \"worldspawn\"}",
							"{\"classname\" \"worldspawn\" \"ambient\" \"25.5\" \"_color\" \"1 .5 0\"}",
							"{\"classname\" \"worldspawn\" \"ambient\" \"-1\"}" };
	for ( int i = 0; i < 3; ++i ) {
		fixture_t fixture;
		const int length = int( strlen( cases[ i ] ) ) + 1;
		memcpy( fixture.Allocate( LUMP_ENTITIES, length ), cases[ i ], length );
		PutFloat( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 12, 128 );
		const idList<unsigned char> bytes = fixture.Build( );
		bspView_t					bsp;
		entityView_t				entities;
		bspModel_t					world;
		if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) || !bsp.ReadModel( 0, world ) ) {
			Check( false, "ambient fixture could not open" );
			return;
		}
		ambientLight_t ambient;
		const bool	   decoded = DecodeAmbientLight( entities, world, ambient );
		Check( decoded == ( i != 2 ) && ambient.present == ( i == 1 ),
			   "explicit, absent or invalid world ambient state changed" );
		if ( !decoded ) {
			continue;
		}
		mapSettings_t settings;
		settings.ambient = &ambient;
		testFile_t	map;
		testFile_t	materials;
		mapReport_t report;
		Check( WriteMap( bsp, 0, map, settings, report ) &&
				   WriteCollisionMaterials( materials, settings, report ),
			   "ambient export failed" );
		map.bytes.Append( 0 );
		materials.bytes.Append( 0 );
		const char *mapText		 = reinterpret_cast<const char *>( map.bytes.Ptr( ) );
		const char *materialText = reinterpret_cast<const char *>( materials.bytes.Ptr( ) );
		Check( ( strstr( mapText, "\"name\" \"q3_ambient\"" ) != NULL ) == ambient.present &&
				   ( strstr( materialText, "ambientLight" ) != NULL ) == ambient.present,
			   "ambient entity and material presence must match authored setting" );
		if ( ambient.present ) {
			Check( ambient.origin[ 0 ] == 64 && ambient.radius[ 0 ] == 128 && ambient.color[ 0 ] == 0.1f &&
					   ambient.color[ 1 ] == 0.05f && ambient.color[ 2 ] == 0 &&
					   strstr( mapText, "\"nospecular\" \"1\"" ) != NULL,
				   "ambient light bounds, RGB or native specular policy changed" );
		}
	}
}

static void TestGridSun( ) {
	fixture_t  fixture;
	const char text[] = "{\"classname\" \"worldspawn\"}";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( text ) ), text, sizeof( text ) );
	unsigned char *model = fixture.lumps[ LUMP_MODELS ].Ptr( );
	PutFloat( model + 12, 576 );
	PutFloat( model + 16, 576 );
	unsigned char *palette = fixture.Allocate( LUMP_LIGHT_GRID, 60 );
	for ( int i = 0; i < 2; ++i ) {
		unsigned char *cell = palette + i * 30;
		cell[ 12 ]			= 255;
		cell[ 13 ]			= 254;
		cell[ 14 ]			= 198;
		memset( cell + 25, 255, 3 );
		cell[ 28 ] = 9;
		cell[ 29 ] = i == 0 ? 235 : 45;
	}
	unsigned char *indices = fixture.Allocate( LUMP_LIGHT_ARRAY, 200 );
	for ( int n = 0; n < 3; ++n ) {
		if ( n == 1 ) {
			for ( int i = 0; i < 50; ++i ) {
				indices[ i * 2 ] = 1;
			}
		} else if ( n == 2 ) {
			memset( indices, 0, 200 );
			palette[ 28 ] = 128;
		}
		const idList<unsigned char> bytes = fixture.Build( );
		bspView_t					bsp;
		entityView_t				entities;
		sourceGridView_t			grid;
		bspModel_t					world;
		uint64_t					work = 10000;
		if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) || !bsp.ReadModel( 0, world ) ||
			 !grid.Open( bsp, entities, bspSettings_t( ), work ) ) {
			Check( false, "sun fixture failed to open" );
			return;
		}
		sunLight_t sun;
		uint64_t   shortBudget = 199;
		Check( !RecoverGridSun( grid, world, world.minimum, shortBudget, sun ), "sun exceeded work budget" );
		const bool found = RecoverGridSun( grid, world, world.minimum, work, sun );
		Check( found == ( n == 0 ), "ambiguous or downward grid sun decision" );
		if ( found ) {
			Check( sun.direction[ 0 ] > 0.19f && sun.direction[ 1 ] < -0.10f && sun.direction[ 2 ] > 0.97f &&
					   sun.color[ 0 ] == 0.5f && sun.color[ 2 ] < 0.4f && sun.origin[ 0 ] == world.minimum[ 0 ] &&
					   sun.origin[ 0 ] + sun.radius[ 0 ] > 576,
				   "sun direction, extent or chromaticity changed" );
		}
	}
}

static void TestSourceGrid( ) {
	fixture_t  fixture;
	const char text[] = "{\"classname\" \"worldspawn\" \"gridsize\" \"10 10 20\" "
						"\"ls_2r\" \"sz\" \"ls_2g\" \"az\" \"ls_2b\" \"zz\"}";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( text ) ), text, sizeof( text ) );
	unsigned char *model = fixture.lumps[ LUMP_MODELS ].Ptr( );
	PutFloat( model, 1 );
	PutFloat( model + 4, -5 );
	PutFloat( model + 12, 20 );
	PutFloat( model + 16, 10 );

	const int	   recordCount = 258;
	unsigned char *palette	   = fixture.Allocate( LUMP_LIGHT_GRID, recordCount * 30 );
	for ( int i = 0; i < recordCount; ++i ) {
		memset( palette + i * 30 + 24, 255, 4 );
	}
	palette[ 2 * 30 + 24 ] = 0; // Valid black cell.
	unsigned char *styled  = palette + 257 * 30;
	for ( int slot = 0; slot < 2; ++slot ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			styled[ slot * 3 + channel ]	  = static_cast<unsigned char>( 51 * ( channel + 1 ) );
			styled[ 12 + slot * 3 + channel ] = static_cast<unsigned char>( 25 * ( channel + 1 ) );
		}
	}
	styled[ 24 ]					  = 0;
	styled[ 25 ]					  = 2;
	unsigned char *indices			  = fixture.Allocate( LUMP_LIGHT_ARRAY, 8 );
	indices[ 0 ]					  = 1;
	indices[ 1 ]					  = 1;
	indices[ 4 ]					  = 1;
	indices[ 5 ]					  = 1;
	indices[ 6 ]					  = 2;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	entityView_t				entities;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ) {
		Check( false, "source grid fixture BSP failed to open" );
		return;
	}
	bspSettings_t	 limits;
	uint64_t		 work = 10000;
	sourceGridView_t grid;
	Check( grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_OK &&
			   grid.Layout( ).cellCount == 4 && grid.Layout( ).dimensions[ 0 ] == 2 &&
			   grid.Layout( ).dimensions[ 1 ] == 2 && grid.Layout( ).dimensions[ 2 ] == 1 &&
			   grid.Layout( ).origin[ 0 ] == 10 && grid.Layout( ).origin[ 1 ] == 0 &&
			   grid.Layout( ).spacing[ 2 ] == 20 && work < 10000,
		   "source grid layout or work accounting changed" );
	sourceGridCell_t cell;
	Check( grid.ReadCell( 0, cell ) && cell.ambient[ 1 ][ 2 ] == 153 && cell.styles[ 1 ] == 2 &&
			   grid.ReadCell( 2, cell ) && cell.direct[ 1 ][ 2 ] == 75 && !grid.ReadCell( 4, cell ),
		   "source grid lost 16-bit shared palette indirection" );
	sourceGridSample_t sample;
	const double	   origin[ 3 ]	= { 10, 0, 0 };
	const double	   middle[ 3 ]	= { 15, 5, 0 };
	const double	   missing[ 3 ] = { 20, 0, 0 };
	const double	   black[ 3 ]	= { 20, 10, 0 };
	const double	   clamped[ 3 ] = { -100, -50, 200 };
	const double	   styledRed	= 1 + 183.0 / 255;
	Check( grid.Sample( origin, sample ) && sample.validWeight == 1 && sample.direction[ 2 ] == 1 &&
			   fabs( sample.ambient[ 0 ] - 0.2 * styledRed ) < 1e-8 && fabs( sample.ambient[ 1 ] - 0.4 ) < 1e-12 &&
			   fabs( sample.ambient[ 2 ] - 1.2 ) < 1e-12 && fabs( sample.direct[ 0 ] - 25 * styledRed / 255 ) < 1e-8,
		   "source grid did not preserve styles, channel scale or ambient/direct separation" );
	Check( grid.Sample( middle, sample ) && sample.validWeight == 0.75 &&
			   fabs( sample.ambient[ 0 ] - 0.4 * styledRed / 3 ) < 1e-8 &&
			   fabs( sample.direct[ 0 ] - 50 * styledRed / 765 ) < 1e-8,
		   "source grid did not renormalize across a sparse two-axis neighborhood" );
	Check( grid.Sample( missing, sample ) && sample.validWeight == 0 && sample.ambient[ 0 ] == 0 &&
			   grid.Sample( black, sample ) && sample.validWeight == 1 && sample.ambient[ 0 ] == 0,
		   "source grid conflated missing and valid black cells" );
	Check( grid.Sample( clamped, sample ) && sample.validWeight == 1 &&
			   fabs( sample.ambient[ 0 ] - 0.2 * styledRed ) < 1e-8,
		   "source grid edge clamping changed" );

	work = 1;
	Check( !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_WORK_LIMIT &&
			   !grid.Sample( origin, sample ),
		   "source grid exposed a sample after budget failure" );
	work			   = 10000;
	limits.memoryLimit = 1;
	Check( !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_MEMORY_LIMIT,
		   "source grid ignored its memory limit" );
	limits			 = bspSettings_t( );
	int cancelAfter	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &cancelAfter;
	Check( !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_CANCELLED,
		   "source grid ignored cancellation" );
	limits = bspSettings_t( );
	PutFloat( model + 12, 30 );
	const idList<unsigned char> mismatch = fixture.Build( );
	Check( bsp.Open( mismatch.Ptr( ), mismatch.Num( ) ) && entities.Open( bsp ) &&
			   !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_BAD_LAYOUT,
		   "source grid accepted a cell count inconsistent with world bounds" );
	PutFloat( model + 12, 20 );
	const char invalidStyle[] = "{\"classname\" \"worldspawn\" \"gridsize\" \"10 10 20\" "
								"\"ls_2r\" \"z!\" \"ls_2g\" \"zz\" \"ls_2b\" \"zz\"}";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( invalidStyle ) ), invalidStyle, sizeof( invalidStyle ) );
	const idList<unsigned char> malformed = fixture.Build( );
	Check( bsp.Open( malformed.Ptr( ), malformed.Num( ) ) && entities.Open( bsp ) &&
			   !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_BAD_STYLE,
		   "source grid accepted an invalid active light style" );
	const char unequalStyle[] = "{\"classname\" \"worldspawn\" \"gridsize\" \"10 10 20\" \"ls_2r\" \"zz\"}";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( unequalStyle ) ), unequalStyle, sizeof( unequalStyle ) );
	const idList<unsigned char> unequal = fixture.Build( );
	Check( bsp.Open( unequal.Ptr( ), unequal.Num( ) ) && entities.Open( bsp ) &&
			   !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_BAD_STYLE,
		   "source grid accepted RGB styles with unequal pattern lengths" );
	const char defaultStyle[] = "{\"classname\" \"worldspawn\" \"gridsize\" \"10 10 20\"}";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( defaultStyle ) ), defaultStyle, sizeof( defaultStyle ) );
	const idList<unsigned char> defaults = fixture.Build( );
	work								 = 10000;
	Check( bsp.Open( defaults.Ptr( ), defaults.Num( ) ) && entities.Open( bsp ) &&
			   grid.Open( bsp, entities, limits, work ) && grid.Sample( origin, sample ) &&
			   fabs( sample.ambient[ 0 ] - 0.2 ) < 1e-12 && fabs( sample.ambient[ 2 ] - 0.6 ) < 1e-12,
		   "source grid did not apply Raven's default pulse at time zero" );
	styled[ 25 ]							 = 254;
	const idList<unsigned char> invalidIndex = fixture.Build( );
	Check( bsp.Open( invalidIndex.Ptr( ), invalidIndex.Num( ) ) && entities.Open( bsp ) &&
			   !grid.Open( bsp, entities, limits, work ) && grid.Error( ) == SOURCE_GRID_BAD_STYLE,
		   "source grid accepted an out-of-range active style index" );
}

static void TestAuthoredLightOverlapVolumes( ) {
	double pyramid[ 8 ][ 3 ] = { };
	double shifted[ 8 ][ 3 ] = { };
	double tilted[ 8 ][ 3 ]	 = { };
	double upperBox[ 8 ][ 3 ];
	double touchBox[ 8 ][ 3 ];
	for ( int i = 0; i < 8; ++i ) {
		pyramid[ i ][ 2 ] = ( i & 4 ) != 0 ? 10 : 0;
		pyramid[ i ][ 0 ] = ( i & 1 ) != 0 ? pyramid[ i ][ 2 ] / 5 : -pyramid[ i ][ 2 ] / 5;
		pyramid[ i ][ 1 ] = ( i & 2 ) != 0 ? pyramid[ i ][ 2 ] / 5 : -pyramid[ i ][ 2 ] / 5;
		memcpy( shifted[ i ], pyramid[ i ], sizeof( pyramid[ i ] ) );
		shifted[ i ][ 0 ] += 1;
		memcpy( tilted[ i ], pyramid[ i ], sizeof( pyramid[ i ] ) );
		tilted[ i ][ 0 ] += tilted[ i ][ 2 ] * 0.5;
		upperBox[ i ][ 0 ] = ( i & 1 ) != 0 ? 8 : -3;
		upperBox[ i ][ 1 ] = ( i & 2 ) != 0 ? 3 : -3;
		upperBox[ i ][ 2 ] = ( i & 4 ) != 0 ? 10 : 5;
		touchBox[ i ][ 0 ] = ( i & 1 ) != 0 ? 5 : 2;
		touchBox[ i ][ 1 ] = upperBox[ i ][ 1 ];
		touchBox[ i ][ 2 ] = upperBox[ i ][ 2 ];
	}
	bspSettings_t limits;
	uint64_t	  work = limits.maximumReferences;
	double		  volume;
	Check( ConvexFrustumVolume( pyramid, NULL, limits, work, volume ) && fabs( volume - 160.0 / 3 ) < 1e-8,
		   "collapsed projector apex has incorrect convex volume" );
	Check( ConvexFrustumVolume( tilted, upperBox, limits, work, volume ) && fabs( volume - 140.0 / 3 ) < 1e-8,
		   "tilted projector and box did not intersect at their exact volume" );
	Check( ConvexFrustumVolume( pyramid, shifted, limits, work, volume ) && fabs( volume - 33.75 ) < 1e-8,
		   "two projected lights used their AABBs instead of convex intersection" );
	const double first = volume;
	Check( ConvexFrustumVolume( pyramid, shifted, limits, work, volume ) && volume == first,
		   "convex light overlap was nondeterministic" );
	Check( ConvexFrustumVolume( pyramid, touchBox, limits, work, volume ) && volume == 0,
		   "touching light volumes were grouped" );
	work = 1;
	Check( !ConvexFrustumVolume( pyramid, shifted, limits, work, volume ) && volume == 0,
		   "convex overlap exceeded work budget or published a partial result" );
}

static bool RankFixtureVisibility( void *, const bespinReceiver_t &, const float emitter[ 3 ], uint64_t &,
								   bool &visible ) {
	visible = emitter[ 0 ] != 512;
	return true;
}

static void TestBespinLightShaping( ) {
	bespinLightLayout_t layout;
	bespinLayoutLight_t light = { };
	light.emitter[ 2 ]		  = 32;
	for ( int axis = 0; axis < 3; ++axis ) {
		light.radius[ axis ] = 128;
		light.color[ axis ]	 = 1;
	}
	light.direct  = true;
	light.key	  = true;
	light.shadows = true;
	layout.lights.Append( light );
	const bespinReceiver_t	 right = { { 64, 0, 0 }, { 0, 0, 1 }, 0 };
	const bespinReceiver_t	 left  = { { -64, 0, 0 }, { 0, 0, 1 }, 1 };
	idList<bespinReceiver_t> receivers;
	receivers.Append( right );
	receivers.Append( left );
	bespinLightScores_t scores;
	for ( int i = 0; i < receivers.Num( ); ++i ) {
		const float contribution = BespinReceiverContribution( light, receivers[ i ] );
		scores.reference.Append( contribution );
		scores.contributions.Append( contribution );
	}
	bspSettings_t			 limits;
	uint64_t				 work = limits.maximumReferences;
	bespinShapingReport_t	 report;
	bespinLayoutDiagnostic_t diagnostic;
	Check( ShapeBespinDirectLights( receivers, scores, 1, limits, work, layout, report, diagnostic ) &&
			   report.shaped == 0 && report.originalContribution == report.predictedContribution &&
			   layout.lights[ 0 ].radius[ 0 ] == 128,
		   "full coverage changed source bounds" );
	Check( ShapeBespinDirectLights( receivers, scores, 0.5f, limits, work, layout, report, diagnostic ) &&
			   report.shaped == 1 && report.selectedContribution * 2 == report.originalContribution &&
			   report.predictedContribution > 0,
		   "shape coverage or estimated retained contribution changed" );
	const bespinLayoutLight_t &shaped = layout.lights[ 0 ];
	Check( shaped.origin[ 0 ] == 40 && shaped.radius[ 0 ] == 40 && shaped.radius[ 1 ] == 16 &&
			   shaped.origin[ 2 ] == 8 && shaped.radius[ 2 ] == 24 && shaped.emitter[ 0 ] == 0 &&
			   shaped.emitter[ 2 ] == 32 && shaped.key && shaped.shadows && shaped.direct,
		   "shape lost stable tie, independent radii, physical emitter or roles" );
	work = 0;
	Check( !ShapeBespinDirectLights( receivers, scores, 0.5f, limits, work, layout, report, diagnostic ) &&
			   diagnostic.error == BESPIN_LAYOUT_LIMIT && layout.lights[ 0 ].origin[ 0 ] == 40 && report.shaped == 0,
		   "failed shape exposed partial changes" );
}

static void TestBespinLightRanking( ) {
	const char		   text[] = "{\"classname\" \"worldspawn\"}\n"
								"{\"classname\" \"light\" \"origin\" \"0 0 16\" \"light\" \"16\"}\n"
								"{\"classname\" \"light\" \"origin\" \"256 0 16\" \"light\" \"16\"}\n"
								"{\"classname\" \"light\" \"origin\" \"512 0 16\" \"light\" \"16\"}\n";
	retainedLightSet_t retained;
	Check( DecodeLightText( text, retained ) && retained.Count( ) == 3, "ranking fixture lights rejected" );
	bspSettings_t			 limits;
	bespinLightLayout_t		 layout;
	bespinLayoutDiagnostic_t diagnostic;
	uint64_t				 work = limits.maximumReferences;
	Check( BuildBespinLightGroups( retained, 0, NULL, 0, limits, work, layout, diagnostic ) &&
			   layout.lights.Num( ) == 3,
		   "ranking fixture grouping failed" );
	if ( layout.lights.Num( ) != 3 ) {
		return;
	}
	idList<bespinReceiver_t> receivers;
	for ( int i = 0; i < 3; ++i ) {
		const bespinReceiver_t receiver = { { float( i * 256 ), 0, 0 }, { 0, 0, 1 }, 0 };
		receivers.Append( receiver );
	}
	bespinLightRecipe_t recipe;
	recipe.maxDirect  = 2;
	recipe.shadowless = 1;
	bespinLightScores_t scores;
	Check( RankBespinDirectLights( retained, receivers, recipe, RankFixtureVisibility, NULL, limits, work, layout,
								   scores, diagnostic ) &&
			   scores.reference.Num( ) == 3 && scores.contributions.Num( ) == 9,
		   "ranking fixture evaluation failed" );
	Check( layout.lights[ 0 ].direct && layout.lights[ 0 ].key && layout.lights[ 0 ].shadows &&
			   layout.lights[ 1 ].direct && !layout.lights[ 1 ].key && !layout.lights[ 1 ].shadows &&
			   !layout.lights[ 2 ].direct,
		   "light selection lost stable key, shadow budget or occlusion" );
	if ( scores.contributions.Num( ) == 9 ) {
		Check( scores.contributions[ 0 ] > 0 && scores.contributions[ 4 ] > 0 && scores.contributions[ 8 ] == 0 &&
				   scores.reference[ 2 ] == 0,
			   "receiver occlusion did not reach reference and grouped contributions" );
	}
	work = 1;
	Check( !RankBespinDirectLights( retained, receivers, recipe, RankFixtureVisibility, NULL, limits, work, layout,
									scores, diagnostic ) &&
			   diagnostic.error == BESPIN_LAYOUT_LIMIT && scores.reference.Num( ) == 0 && layout.lights[ 1 ].direct &&
			   !layout.lights[ 1 ].shadows,
		   "ranking exhaustion exposed scores or modified the previous layout" );
}

static void TestBespinLightGroups( ) {
	const char		   text[] = "{\"classname\" \"worldspawn\"}\n"
								"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"16\"}\n"
								"{\"classname\" \"light\" \"origin\" \"48 0 0\" \"light\" \"16\"}\n"
								"{\"classname\" \"light\" \"origin\" \"96 0 0\" \"light\" \"16\"}\n";
	retainedLightSet_t retained;
	Check( DecodeLightText( text, retained ) && retained.Count( ) == 3,
		   "grouping fixture did not decode three lights" );
	bspSettings_t			 limits;
	bespinLightLayout_t		 layout;
	bespinLayoutDiagnostic_t diagnostic;
	uint64_t				 work = limits.maximumReferences;
	Check( BuildBespinLightGroups( retained, 64, NULL, 0, limits, work, layout, diagnostic ) &&
			   layout.lights.Num( ) == 2 && layout.sources.Num( ) == 3,
		   "complete-link grouping changed cluster count" );
	if ( layout.lights.Num( ) == 2 && layout.sources.Num( ) == 3 ) {
		const bespinLayoutLight_t &group	 = layout.lights[ 0 ];
		const bespinLayoutLight_t &singleton = layout.lights[ 1 ];
		const double			   radius	 = retained.Light( 0 )->nativeRadius;
		const double			   power	 = 2 * retained.Light( 0 )->timeZeroColor[ 0 ] * radius * radius * radius;
		Check( group.firstSource == 0 && group.sourceCount == 2 && layout.sources[ 0 ] == 1 &&
				   layout.sources[ 1 ] == 2 && layout.sources[ 2 ] == 3 && group.emitter[ 0 ] == 24 &&
				   group.origin[ 0 ] == 24 && group.radius[ 0 ] == radius + 24 &&
				   fabs( double( group.color[ 0 ] ) * group.radius[ 0 ] * group.radius[ 0 ] * group.radius[ 0 ] -
						 power ) < power * 1e-6 &&
				   singleton.firstSource == 2 && singleton.sourceCount == 1 && singleton.origin[ 0 ] == 96 &&
				   singleton.radius[ 0 ] == radius && singleton.color[ 0 ] == retained.Light( 2 )->timeZeroColor[ 0 ],
			   "group geometry, source order or integrated energy changed" );
	}
	const bool visibility[] = { true, false, true, true, true, true, true, true, true };
	Check( BuildBespinLightGroups( retained, 64, visibility, 9, limits, work, layout, diagnostic ) &&
			   layout.lights.Num( ) == 2 && layout.lights[ 0 ].sourceCount == 1 &&
			   layout.lights[ 1 ].sourceCount == 2 && layout.lights[ 1 ].emitter[ 0 ] == 72,
		   "grouping admitted a non-mutually visible pair" );
	Check( BuildBespinLightGroups( retained, 0, NULL, 0, limits, work, layout, diagnostic ) &&
			   layout.lights.Num( ) == 3,
		   "zero distance did not preserve the three sources" );
	work = 1;
	Check( !BuildBespinLightGroups( retained, 64, NULL, 0, limits, work, layout, diagnostic ) &&
			   diagnostic.error == BESPIN_LAYOUT_LIMIT && layout.lights.Num( ) == 0,
		   "failed grouping exposed a partial layout" );
}

static void TestAuthoredLightGroupProtection( ) {
	const char *text =
		"{\"classname\" \"worldspawn\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"400\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"100\" \"scale\" \".1\" \"_color\" \".5 .5 .5\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"200\" \"_color\" \"1 0 0\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"100\" \"_color\" \".5 0 0\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"50\" \"_color\" \"0 1 0\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"300\" \"target\" \"aim\"}\n"
		"{\"classname\" \"info_null\" \"origin\" \"0 0 -100\" \"targetname\" \"aim\"}\n";
	retainedLightSet_t lights;
	if ( !DecodeLightText( text, lights ) || lights.Count( ) != 6 ) {
		Check( false, "protected light grouping fixture failed to decode" );
		return;
	}
	idList<pointLightBounds_t> bounds;
	idList<lightProjector_t>   projectors;
	bounds.SetNum( lights.Count( ) );
	projectors.SetNum( lights.Count( ) );
	bspSettings_t limits;
	uint64_t	  work = limits.maximumReferences;
	Check( GroupAuthoredLights( lights, projectors, bounds, limits, work ), "protected light grouping failed" );
	Check( bounds[ 0 ].parentEntity == -1 && bounds[ 1 ].parentEntity == 1,
		   "same-colored point lights with different brightness stopped grouping" );
	Check( bounds[ 2 ].parentEntity == -1 && bounds[ 3 ].parentEntity == 3 && bounds[ 4 ].parentEntity == -1,
		   "different colors were excluded as sublights of the white parent" );
	Check( bounds[ 5 ].parentEntity == -1, "an overlapping spotlight was excluded as a sublight" );
}

static void TestRetainedLights( ) {
	const char *text =
		"{\"classname\" \"worldspawn\" \"ls_2r\" \"a\" \"ls_2g\" \"gm\" \"ls_2b\" \"ma\"}\n"
		"{\"classname\" \"light\" \"origin\" \"1 2 3\" \"light\" \"300\" \"scale\" \"1\"}\n"
		"{\"classname\" \"light\" \"origin\" \"1 2 3\" \"light\" \"300\" \"scale\" \".1\"}\n"
		"{\"classname\" \"light\" \"origin\" \"1 2 3\" \"light\" \"300\" \"scale\" \".01\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"scale\" \"0\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"2\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"SPOT\" \"radius\" \"32\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"spawnflags\" \"4\" \"targetname\" \"switch\"}\n"
		"{\"classname\" \"info_null\" \"origin\" \"0 0 -100\" \"targetname\" \"spot\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"spot\" \"radius\" \"32\" \"scale\" \".1\"}\n"
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"spot\" \"radius\" \"32\" \"scale\" \".01\"}\n";
	retainedLightSet_t lights;
	entityView_t	   unopened;
	Check( !lights.Open( unopened, 0 ) && lights.Diagnostic( ).error == LIGHT_BAD_SOURCE,
		   "invalid entity source accepted for lights" );
	Check( DecodeLightText( text, lights ) && lights.Count( ) == 9 && lights.IsValid( ),
		   "authored light decoding/count failed" );
	if ( lights.Count( ) != 9 ) {
		return;
	}
	fixture_t					fixture;
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	mapSettings_t				mapSettings;
	mapSettings.retainedLights = &lights;
	mapSettings.groupPoints		   = true;
	mapSettings.surfaceLightPrefix = "lights/jk2/fixture";
	mapReport_t report;
	testFile_t	output;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && WriteMap( bsp, 0, output, mapSettings, report ) &&
			   report.retainedLights == lights.Count( ) && report.groupedAuthoredLights == 2,
		   "native map lost retained light entities" );
	output.bytes.Append( 0 );
	const char *map = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( map, "\"name\" \"q3_light_4\"" ) != NULL && strstr( map, "\"_color\" \"0 0 0\"" ) != NULL &&
			   strstr( map, "\"light_target\" \"0 0 -100\"" ) != NULL &&
			   strstr( map, "\"q3_source_light_target\" \"8\"" ) != NULL &&
			   strstr( map, "\"start_off\" \"1\"" ) != NULL &&
			   strstr( map, "\"parent_light\" \"q3_light_1\"" ) != NULL &&
			   strstr( map, "lights/jk2/fixture/spot/sublight_fit" ) == NULL &&
			   strstr( map, "\"q3_parent_overlap\" \"1\"" ) != NULL,
		   "native map lost light state, source target or projector orientation" );
	Check( strstr( map, "bake_point" ) == NULL, "ordinary export tagged a live point for bake only" );
	mapSettings.bakeOnlyPoints = true;
	testFile_t bakeOnly;
	Check( WriteMap( bsp, 0, bakeOnly, mapSettings, report ) && report.bakeOnlyPointLights == 3 &&
			   report.retainedLights == lights.Count( ),
		   "bake-only classification changed retained or protected lights" );
	bakeOnly.bytes.Append( 0 );
	const char *bakedMap = reinterpret_cast<const char *>( bakeOnly.bytes.Ptr( ) );
	Check( strstr( bakedMap, "/bake_point\"\n\"bake_only\" \"1\"" ) != NULL &&
			   strstr( bakedMap, "\"parent_light\" \"q3_light_1\"" ) != NULL,
		   "bake-only role did not preserve grouping provenance" );
	const char *const fullMaps[] = { map, bakedMap };
	for ( int i = 0; i < 2; ++i ) {
		mapSettings.bakeOnlyPoints = i != 0;
		testFile_t	lightOnly;
		const char *fullLightTail = strstr( fullMaps[ i ], "{\n\"classname\" \"light\"\n\"name\" \"q3_light_1\"\n" );
		Check( WriteRetainedMapLights( bsp, lightOnly, mapSettings, report ) &&
				   report.retainedLights == lights.Count( ) && report.groupedAuthoredLights == 2 &&
				   report.bakeOnlyPointLights == ( i == 0 ? 0 : 3 ) &&
				   report.bytesWritten == uint64_t( lightOnly.bytes.Num( ) ) && fullLightTail != NULL &&
				   strlen( fullLightTail ) == size_t( lightOnly.bytes.Num( ) ) &&
				   memcmp( fullLightTail, lightOnly.bytes.Ptr( ), lightOnly.bytes.Num( ) ) == 0,
			   "standalone retained light bytes or counters differ from full map" );
	}
	mapSettings.outputLimit = 1;
	testFile_t cappedLights;
	Check( !WriteRetainedMapLights( bsp, cappedLights, mapSettings, report ) && report.error == MAP_OUTPUT_LIMIT &&
			   cappedLights.bytes.Num( ) == 0,
		   "standalone retained light export did not preserve the output cap" );

	const retainedLight_t *first = lights.Light( 0 );
	Check( first->sourceEntity == 1 && first->origin[ 0 ] == 1 && first->origin[ 1 ] == 2 && first->origin[ 2 ] == 3 &&
			   first->nativeRadius > 554 && first->nativeRadius < 555,
		   "retained source identity, position or initialization radius changed" );
	for ( int i = 1; i < 3; ++i ) {
		const retainedLight_t *scaled = lights.Light( i );
		Check( scaled->nativeRadius == first->nativeRadius && scaled->origin[ 0 ] == first->origin[ 0 ] &&
				   scaled->origin[ 1 ] == first->origin[ 1 ] && scaled->origin[ 2 ] == first->origin[ 2 ] &&
				   scaled->timeZeroColor[ 0 ] == scaled->scale,
			   "scale changed range/position or failed to change energy" );
	}
	Check( lights.Light( 3 )->zeroContribution && lights.Light( 3 )->sourceEntity == 4 &&
			   lights.Light( 3 )->nativeRadius == first->nativeRadius,
		   "zero light removed or range reduced" );
	Check( lights.Light( 4 )->styleColor[ 0 ] == 0 && lights.Light( 4 )->styleColor[ 1 ] == .5f &&
			   lights.Light( 4 )->timeZeroColor[ 2 ] == 1 && lights.Light( 4 )->protectedSource,
		   "time-zero RGB style snapshot lost" );
	const retainedLight_t *spot = lights.Light( 5 );
	Check( spot->targetEntity == 8 && spot->targetDistance == 100 && spot->targetRadius == 32 &&
			   spot->targetVector[ 2 ] == -100 && spot->direction[ 2 ] == -1 && !spot->protectedSource,
		   "case-insensitive authored spotlight targeting/cone changed" );
	Check( lights.Light( 6 )->startOff && lights.Light( 6 )->protectedSource && lights.Light( -1 ) == NULL &&
			   lights.Light( 9 ) == NULL,
		   "switch flags or bounded access lost" );
	for ( int i = 7; i < 9; ++i ) {
		const retainedLight_t *scaled = lights.Light( i );
		Check( scaled->nativeRadius == spot->nativeRadius && scaled->targetDistance == spot->targetDistance &&
				   scaled->targetRadius == spot->targetRadius && scaled->direction[ 2 ] == spot->direction[ 2 ] &&
				   scaled->timeZeroColor[ 0 ] == scaled->scale,
			   "spotlight scale changed its native range or cone" );
	}
	const uint64_t	references = lights.Diagnostic( ).references;
	lightSettings_t settings;
	settings.limits.maximumReferences = references - 1;
	Check( !DecodeLightText( text, lights, settings ) && lights.Diagnostic( ).error == LIGHT_WORK_LIMIT &&
			   lights.Count( ) == 0,
		   "light work limit left partial records" );
	settings					= lightSettings_t( );
	settings.limits.memoryLimit = 1;
	Check( !DecodeLightText( text, lights, settings ) && lights.Diagnostic( ).error == LIGHT_MEMORY_LIMIT,
		   "light memory limit ignored" );
	settings			   = lightSettings_t( );
	settings.maximumLights = 6;
	Check( !DecodeLightText( text, lights, settings ) && lights.Diagnostic( ).error == LIGHT_COUNT_LIMIT,
		   "retained light count limit silently dropped lights" );
	settings				  = lightSettings_t( );
	int remaining			  = 30;
	settings.limits.cancelled = Cancel;
	settings.limits.context	  = &remaining;
	Check( !DecodeLightText( text, lights, settings ) && lights.Diagnostic( ).error == LIGHT_CANCELLED &&
			   !lights.IsValid( ) && lights.Count( ) == 0,
		   "mid-decode light cancellation retained a partial result" );
	const char *bad[] = {
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"scale\" \"-1\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"scale\" \"nan\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"254\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \".5\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"spawnflags\" \"2147483648\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"absent\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"same\"}"
		"{\"targetname\" \"same\" \"origin\" \"0 0 0\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"same\"}"
		"{\"targetname\" \"same\" \"origin\" \"0 0 10\"}{\"targetname\" \"SAME\" \"origin\" \"0 0 20\"}",
		"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"1\" \"ls_1r\" \"!\"}" };
	const lightError_t errors[] = { LIGHT_BAD_NUMBER,		 LIGHT_BAD_NUMBER,		 LIGHT_BAD_STYLE,
									LIGHT_BAD_STYLE,		 LIGHT_BAD_NUMBER,		 LIGHT_MISSING_TARGET,
									LIGHT_DEGENERATE_TARGET, LIGHT_AMBIGUOUS_TARGET, LIGHT_BAD_STYLE };
	for ( int i = 0; i < int( sizeof( bad ) / sizeof( bad[ 0 ] ) ); ++i ) {
		Check( !DecodeLightText( bad[ i ], lights ) && lights.Diagnostic( ).error == errors[ i ] &&
				   lights.Count( ) == 0,
			   "malformed source lighting was silently changed or omitted" );
	}
	lightSettings_t sceneSettings;
	sceneSettings.q3map2TargetCompatibility = true;
	const char *orphan						= "{\"classname\" \"light\" \"origin\" \"1 2 3\" \"target\" \"missing\" "
											  "\"light\" \"300\" \"scale\" \"0.5\"}";
	Check( DecodeLightText( orphan, lights, sceneSettings ) && lights.Count( ) == 1,
		   "scene export lost a retained light with an absent target" );
	const retainedLight_t *fallback = lights.Light( 0 );
	Check( fallback != NULL && fallback->missingTargetFallback && fallback->targetEntity == -1 &&
			   fallback->protectedSource && fallback->origin[ 0 ] == 1 && fallback->origin[ 1 ] == 2 &&
			   fallback->origin[ 2 ] == 3 && fallback->timeZeroColor[ 0 ] == 0.5f,
		   "orphaned spotlight changed authored origin or energy" );
	Check( !DecodeLightText( orphan, lights ) && lights.Diagnostic( ).error == LIGHT_MISSING_TARGET,
		   "retained-light audit accepted an orphaned spotlight" );
	for ( int i = 0; i < int( sizeof( bad ) / sizeof( bad[ 0 ] ) ); ++i ) {
		if ( errors[ i ] != LIGHT_MISSING_TARGET && errors[ i ] != LIGHT_AMBIGUOUS_TARGET ) {
			Check( !DecodeLightText( bad[ i ], lights, sceneSettings ) && lights.Diagnostic( ).error == errors[ i ],
				   "scene compatibility accepted malformed source lighting" );
		}
	}
	Check( !DecodeLightText( "{\"classname\" \"light\" \"origin\" \"1 2 3\" \"target\" \"missing\" \"radius\" \"0\"}",
							 lights, sceneSettings ) &&
			   lights.Diagnostic( ).error == LIGHT_BAD_NUMBER,
		   "scene fallback accepted an invalid authored spotlight radius" );
	const char *duplicate = "{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"Lamp\"}"
							"{\"targetname\" \"LAMP\" \"origin\" \"0 0 10\"}"
							"{\"targetname\" \"Lamp\" \"origin\" \"0 0 20\"}"
							"{\"targetname\" \"Lamp\" \"origin\" \"0 0 30\"}";
	Check( DecodeLightText( duplicate, lights, sceneSettings ) && lights.Count( ) == 1 &&
			   lights.Light( 0 )->ambiguousTargetResolved && lights.Light( 0 )->targetEntity == 2 &&
			   lights.Light( 0 )->targetDistance == 20,
		   "q3map2 scene compatibility did not select the first exact target" );
	Check( !DecodeLightText( duplicate, lights ) && lights.Diagnostic( ).error == LIGHT_AMBIGUOUS_TARGET,
		   "retained-light audit resolved a duplicate target" );
	Check( !DecodeLightText( "{\"classname\" \"light\" \"origin\" \"0 0 0\" \"target\" \"Lamp\"}"
							 "{\"targetname\" \"LAMP\" \"origin\" \"0 0 10\"}"
							 "{\"targetname\" \"lamp\" \"origin\" \"0 0 20\"}",
							 lights, sceneSettings ) &&
			   lights.Diagnostic( ).error == LIGHT_AMBIGUOUS_TARGET,
		   "scene compatibility accepted duplicate targets without an exact match" );
	Check( DecodeLightText( "{\"classname\" \"worldspawn\"}", lights ) && lights.Count( ) == 0 && lights.IsValid( ),
		   "zero-retained-light map rejected or populated with speculative lights" );
	Check( DecodeLightText( "{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"-300\"}", lights ) &&
			   lights.Count( ) == 1 && lights.Light( 0 )->subtractive && lights.Light( 0 )->protectedSource &&
			   lights.Light( 0 )->timeZeroColor[ 0 ] == -1 && lights.Light( 0 )->nativeRadius > 554,
		   "subtractive source was omitted or changed to additive" );
	Check( DecodeLightText( "{\"classname\" \"worldspawn\" \"ls_1r\" \"a\" \"ls_1g\" \"a\" \"ls_1b\" \"a\"}"
							"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"1\"}",
							lights ) &&
			   lights.Count( ) == 1 && lights.Light( 0 )->zeroContribution && lights.Light( 0 )->protectedSource,
		   "time-zero-disabled authored light omitted" );
	Check( DecodeLightText( "{\"classname\" \"worldspawn\" \"ls_1r\" \"\" \"ls_1g\" \"\" \"ls_1b\" \"\"}"
							"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"1\" \"_color\" \"0.5 1 0.25\"}",
							lights ) &&
			   lights.Count( ) == 1 && lights.Light( 0 )->protectedSource &&
			   lights.Light( 0 )->timeZeroColor[ 0 ] == 0.5f && lights.Light( 0 )->timeZeroColor[ 1 ] == 1.0f &&
			   lights.Light( 0 )->timeZeroColor[ 2 ] == 0.25f,
		   "explicitly empty world style should preserve lamp intensity" );
	Check( !DecodeLightText( "{\"classname\" \"worldspawn\" \"ls_1r\" \"\"}"
							 "{\"classname\" \"light\" \"origin\" \"0 0 0\" \"style\" \"1\"}",
							 lights ) &&
			   lights.Diagnostic( ).error == LIGHT_BAD_STYLE,
		   "empty red channel accepted alongside nonempty green and blue presets" );
	Check( DecodeLightText( "{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"0\"}"
							"{\"classname\" \"light\" \"origin\" \"0 0 0\" \"light\" \"1e8\"}",
							lights ) &&
			   lights.Count( ) == 2 && lights.Light( 0 )->zeroContribution && lights.Light( 0 )->nativeRadius == 64 &&
			   lights.Light( 1 )->nativeRadius == 4096,
		   "point range bounds or zero intensity retention changed" );
}

static int InspectFile( const char *name, bool geometry, bool inspectEntities = false, bool inspectLights = false ) {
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
	if ( ok && inspectLights ) {
		entityView_t	   entities;
		retainedLightSet_t lights;
		const bool		   decoded	   = entities.Open( view ) && lights.Open( entities, uint64_t( bytes.Num( ) ) );
		int				   targeted	   = 0;
		int				   zero		   = 0;
		int				   startOff	   = 0;
		int				   subtractive = 0;
		for ( int i = 0; i < lights.Count( ); ++i ) {
			targeted += lights.Light( i )->targetEntity != -1 ? 1 : 0;
			zero += lights.Light( i )->zeroContribution ? 1 : 0;
			startOff += lights.Light( i )->startOff ? 1 : 0;
			subtractive += lights.Light( i )->subtractive ? 1 : 0;
		}
		printf( "{\"ok\":%s,\"lights\":%d,\"targeted\":%d,\"zeroContribution\":%d,\"startOff\":%d,\"subtractive\":%d,"
				"\"entityError\":%d,\"error\":%d,\"sourceEntity\":%d,\"targetEntity\":%d,\"references\":%llu,"
				"\"requiredBytes\":%llu}\n",
				decoded ? "true" : "false", lights.Count( ), targeted, zero, startOff, subtractive,
				int( entities.Diagnostic( ).error ), int( lights.Diagnostic( ).error ),
				lights.Diagnostic( ).sourceEntity, lights.Diagnostic( ).targetEntity,
				static_cast<unsigned long long>( lights.Diagnostic( ).references ),
				static_cast<unsigned long long>( lights.Diagnostic( ).requiredBytes ) );
		return decoded ? 0 : 1;
	}
	if ( ok && inspectEntities ) {
		entityView_t entities;
		const bool	 decoded	= entities.Open( view );
		int			 starts		= 0;
		int			 poseErrors = 0;
		for ( int i = 0; i < entities.Count( ); ++i ) {
			const entityString_t *classname = entities.Find( i, "classname" );
			if ( classname != NULL && ( entities.Equal( *classname, "info_player_start" ) ||
										entities.Equal( *classname, "info_player_deathmatch" ) ) ) {
				++starts;
				float origin[ 3 ] = { 0, 0, 0 };
				float angles[ 3 ] = { 0, 0, 0 };
				bool  found;
				if ( !entities.Vector( i, "origin", origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
					 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
					++poseErrors;
				}
			}
		}
		printf( "{\"ok\":%s,\"entities\":%d,\"pairs\":%d,\"starts\":%d,\"poseErrors\":%d,\"entityError\":%d,"
				"\"offset\":%d,\"references\":%llu,\"workingBytes\":%llu}\n",
				decoded && poseErrors == 0 ? "true" : "false", entities.Count( ), entities.PairCount( ), starts,
				poseErrors, int( entities.Diagnostic( ).error ), entities.Diagnostic( ).offset,
				static_cast<unsigned long long>( entities.Diagnostic( ).references ),
				static_cast<unsigned long long>( entities.Diagnostic( ).requiredBytes ) );
		return decoded && poseErrors == 0 ? 0 : 1;
	}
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

static void TestShaderRecords( ) {
	const char			 text[] = "// original source\nTextures/Lamp {\nq3map_surfaceLight 100\n"
								  "q3map_sun 1 0.5 0.25 200 90 45\nq3map_sunExt 1 1 1 100 0 30 2 16\n"
								  "q3map_lightimage Textures/Lamp_Glow.TGA\nq3map_lightRGB 1 0.5 0.25\n"
								  "q3map_lightsubdivide 120\nq3map_lightmapSampleSize 16\n"
								  "lightcolor ( 1 0.5 0.25 )\nq3map_bounce 2\n"
								  "{\nanimMap 4 one.tga two.tga // frames\n/* split\ncomment */ rgbGen vertex\n"
								  "tcGen vector (1 0 0)(0 1 0)\n}\n{ map \"textures\\lamp.tga\" }\n"
								  "customEditorFlag retained\n}\ntextures/lamp{{map $whiteimage}}\n";
	const unsigned char *bytes	= reinterpret_cast<const unsigned char *>( text );
	shaderView_t		 view;
	Check( view.Open( bytes, sizeof( text ) ), "shader source rejected" );
	Check( view.Count( ) == 2 && view.StageCount( ) == 3, "shader/stage records lost" );
	Check( view.FindShader( "TEXTURES/LAMP" ) == 0 && view.FindShader( "textures/lamp", 0 ) == 1,
		   "duplicate shader enumeration imposed precedence or lost names" );
	Check( view.Shader( 0 )->stageCount == 2 && view.Shader( 1 )->firstStage == 2, "shader stage ownership changed" );
	int directive = view.FindDirective( 0, -1, "q3map_surfacelight" );
	Check( directive >= 0 && view.LightingKind( directive ) == SHADER_LIGHT_SURFACE &&
			   view.Equal( view.Directive( directive )->firstToken + 1, "100" ),
		   "surface brightness metadata lost" );
	const char				  *keys[]  = { "q3map_sun",		 "q3map_sunext",		 "q3map_lightimage",
										   "q3map_lightrgb", "q3map_lightsubdivide", "q3map_lightmapsamplesize",
										   "lightcolor",	 "q3map_bounce" };
	const shaderLightingKind_t kinds[] = { SHADER_LIGHT_SUN, SHADER_LIGHT_SUN_EXT,	 SHADER_LIGHT_IMAGE,
										   SHADER_LIGHT_RGB, SHADER_LIGHT_SUBDIVIDE, SHADER_LIGHT_OTHER,
										   SHADER_LIGHT_RGB, SHADER_LIGHT_OTHER };
	for ( int i = 0; i < 8; ++i ) {
		directive = view.FindDirective( 0, -1, keys[ i ] );
		Check( directive >= 0 && view.LightingKind( directive ) == kinds[ i ],
			   "authored lighting metadata unclassified" );
	}
	directive = view.FindDirective( 0, 0, "animmap" );
	Check( directive >= 0 && view.Directive( directive )->tokenCount == 4 &&
			   view.Equal( view.Directive( directive )->firstToken + 3, "two.tga" ),
		   "animation frame list crossed source lines" );
	Check( view.FindDirective( 0, -1, "rgbgen" ) == -1 && view.FindDirective( 0, 0, "rgbgen" ) >= 0,
		   "stage/global directives mixed" );
	directive = view.FindDirective( 0, 1, "map" );
	char token[ 128 ];
	Check( view.CopyToken( view.Directive( directive )->firstToken + 1, token, sizeof( token ) ) &&
			   strcmp( token, "textures\\lamp.tga" ) == 0,
		   "quoted source path was interpreted" );
	Check( !view.CopyToken( view.Shader( 0 )->nameToken, token, 2 ), "short shader token output silently truncated" );
	directive = view.FindDirective( 0, -1, "customeditorflag" );
	Check( directive >= 0 && view.Equal( view.Directive( directive )->firstToken + 1, "retained" ),
		   "unknown directive discarded" );
	shaderView_t repeat;
	Check( repeat.Open( bytes, sizeof( text ) ) && repeat.TokenCount( ) == view.TokenCount( ) &&
			   repeat.DirectiveCount( ) == view.DirectiveCount( ),
		   "shader records not deterministic" );
	for ( int i = 0; i < view.TokenCount( ); ++i ) {
		const shaderToken_t *a = view.Token( i );
		const shaderToken_t *b = repeat.Token( i );
		Check( a->offset == b->offset && a->length == b->length && a->line == b->line && a->kind == b->kind,
			   "shader token span/line not deterministic" );
	}
	Check( view.Token( -1 ) == NULL && view.Shader( 100 ) == NULL && view.Directive( -1 ) == NULL &&
			   view.FindShader( "textures/lamp", 0x7fffffff ) == -1,
		   "invalid shader index exposed data" );
	shaderSettings_t settings;
	settings.maximumTokenBytes = 2;
	Check( !view.Open( bytes, sizeof( text ), settings ) && view.Diagnostic( ).error == SHADER_TOKEN_LIMIT &&
			   view.TokenCount( ) == 0,
		   "shader token limit ignored or partial tokens exposed" );
	settings			   = shaderSettings_t( );
	settings.maximumStages = 1;
	Check( !view.Open( bytes, sizeof( text ), settings ) && view.Diagnostic( ).error == SHADER_RECORD_LIMIT,
		   "shader stage budget ignored" );
	settings					= shaderSettings_t( );
	settings.limits.memoryLimit = 64;
	Check( !view.Open( bytes, sizeof( text ), settings ) && view.Diagnostic( ).error == SHADER_MEMORY_LIMIT,
		   "shader memory budget ignored" );
	settings						  = shaderSettings_t( );
	settings.limits.maximumReferences = sizeof( text );
	Check( !view.Open( bytes, sizeof( text ), settings ) && view.Diagnostic( ).error == SHADER_WORK_LIMIT,
		   "shader multi-pass work budget ignored" );
	settings				  = shaderSettings_t( );
	int remaining			  = 0;
	settings.limits.cancelled = Cancel;
	settings.limits.context	  = &remaining;
	Check( !view.Open( bytes, sizeof( text ), settings ) && view.Diagnostic( ).error == SHADER_CANCELLED,
		   "shader cancellation ignored" );
	const char *bad[] = {
		"name", "name {", "name { { { } } }", "name { { map \"bad } }", "/* unclosed", "name { \"\" value }" };
	for ( int i = 0; i < 6; ++i ) {
		Check( !view.Open( reinterpret_cast<const unsigned char *>( bad[ i ] ), int( strlen( bad[ i ] ) ) ) &&
				   view.Diagnostic( ).error == SHADER_BAD_SYNTAX && view.Count( ) == 0,
			   "malformed shader source accepted" );
	}
	const unsigned char padding[] = "name {}\0hidden";
	Check( !view.Open( padding, sizeof( padding ) ) && view.Diagnostic( ).error == SHADER_BAD_PADDING,
		   "hidden shader data after NUL accepted" );
	Check( view.Open( NULL, 0 ) && view.Count( ) == 0, "empty shader file rejected" );
	const unsigned char quoted[] = "\"textures/quoted\" { {map \"{literal}\"} }";
	Check( view.Open( quoted, sizeof( quoted ) - 1 ) && view.Shader( 0 )->offset == 0 &&
			   view.Shader( 0 )->length == sizeof( quoted ) - 1,
		   "quoted shader source extent lost its quote" );
	const unsigned char eof[] = "textures/eof {\n{map test}\n";
	Check( !view.Open( eof, sizeof( eof ) - 1 ) && view.Diagnostic( ).offset == sizeof( eof ) - 1 &&
			   view.Diagnostic( ).line == 3,
		   "unclosed shader diagnostic did not identify EOF" );
}

static void TestIcarusYaw( ) {
	unsigned char bytes[ 256 ]	  = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char	 *fields[]		  = { "SET_LOCKYAW", "SET_LOCKYAW", "SET_LOCKYAW", "SET_DYAW", "SET_DPITCH" };
	const char	 *operands[]	  = { "210", "off", "auto", NULL, NULL };
	int			  offset		  = 8;
	int			  lockValueOffset = 0;
	for ( int i = 0; i < 5; ++i ) {
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const int fieldLength = int( strlen( fields[ i ] ) ) + 1;
		PutInt( bytes + offset, 4 );
		PutInt( bytes + offset + 4, fieldLength );
		memcpy( bytes + offset + 8, fields[ i ], fieldLength );
		offset += 8 + fieldLength;
		const char *operand = operands[ i ];
		if ( operand == NULL ) {
			PutInt( bytes + offset, 6 );
			PutInt( bytes + offset + 4, 4 );
			PutFloat( bytes + offset + 8, 180.0f );
			offset += 12;
		} else {
			const int length = int( strlen( operand ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, operand, length );
			if ( i == 0 ) {
				lockValueOffset = offset + 8;
			}
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "yaw", &output, translation ) &&
			   translation.instructions == 5,
		   "ICARUS yaw lock, unlock, capture and desired yaw did not translate" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "owner.jkxSetActor( \"SET_LOCKYAW\", 210 )" ) != NULL &&
			   strstr( text, "owner.jkxSetActor( \"SET_LOCKYAW_OFF\", 0 )" ) != NULL &&
			   strstr( text, "owner.jkxSetActor( \"SET_LOCKYAW_AUTO\", 0 )" ) != NULL &&
			   strstr( text, "owner.jkxSetActor( \"SET_DYAW\", 180 )" ) != NULL &&
			   strstr( text, "owner.jkxSetActor( \"SET_DPITCH\", 180 )" ) != NULL,
		   "ICARUS yaw mode or angle changed in generated script" );
	bytes[ lockValueOffset + 2 ] = 'x';
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "yaw", &invalid, translation ) &&
			   translation.offset == 8,
		   "ICARUS accepted a partially numeric lock angle" );
}

static void TestIcarusActorFlush( ) {
	unsigned char bytes[ 64 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	PutInt( bytes + 8, 31 );
	PutInt( bytes + 17, 26 );
	PutInt( bytes + 21, 2 );
	PutInt( bytes + 26, 4 );
	PutInt( bytes + 30, sizeof( "SET_ANGERSCRIPT" ) );
	memcpy( bytes + 34, "SET_ANGERSCRIPT", sizeof( "SET_ANGERSCRIPT" ) );
	PutInt( bytes + 50, 4 );
	PutInt( bytes + 54, sizeof( "NULL" ) );
	memcpy( bytes + 58, "NULL", sizeof( "NULL" ) );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, 63 ) && WriteIcarusScript( view, "actor_flush", &output, translation ) &&
			   translation.instructions == 2,
		   "ICARUS actor flush and callback clear did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *flush  = strstr( script, "owner.jkxFlushActor();" );
	Check( flush != NULL && strstr( flush, "owner.setKey( \"anger_function\", \"\" );" ) != NULL,
		   "ICARUS flush must precede clearing the actor callback" );

	bytes[ 16 ] = 1;
	testFile_t invalid;
	Check( view.Open( bytes, 63 ) && !WriteIcarusScript( view, "actor_flush", &invalid, translation ) &&
			   translation.offset == 8,
		   "ICARUS accepted unexpected actor flush flags" );
}

static void TestIcarusWorldSpawn( ) {
	// Artus Detention's get_warden3 uses a runtime GET, even though
	// worldspawn has no authored parm1. Don't bake a delay into the script.
	unsigned char	  bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *const fields[]	   = { "SET_ENEMY_TEAM", "SET_PARM1", "SET_ENEMY", "SET_LOCKED_ENEMY" };
	const char *const operands[]   = { "TEAM_ENEMY", NULL, "warden", "true" };
	int				  offset	   = 8;
	int				  teamOffset   = 0;
	for ( int i = 0; i < 4; ++i ) {
		const bool wait = operands[ i ] == NULL;
		PutInt( bytes + offset, wait ? ravenIcarus::ID_WAIT : ravenIcarus::ID_SET );
		PutInt( bytes + offset + 4, wait ? 3 : 2 );
		offset += 9;
		if ( wait ) {
			// ICARUS encodes GET and its requested return type as numeric members.
			PutInt( bytes + offset, ravenIcarus::ID_GET );
			PutInt( bytes + offset + 4, 4 );
			PutFloat( bytes + offset + 8, 36.0f );
			PutInt( bytes + offset + 12, ravenIcarus::TK_FLOAT );
			PutInt( bytes + offset + 16, 4 );
			PutFloat( bytes + offset + 20, 6.0f );
			offset += 24;
		}
		const char *const texts[] = { fields[ i ], operands[ i ] };
		for ( const char *text : texts ) {
			if ( text ) {
				if ( text == operands[ 0 ] ) {
					teamOffset = offset + 8;
				}
				const int length = int( strlen( text ) ) + 1;
				PutInt( bytes + offset, ravenIcarus::TK_STRING );
				PutInt( bytes + offset + 4, length );
				memcpy( bytes + offset + 8, text, length );
				offset += 8 + length;
			}
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( offset == 199 && view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "get_warden3", &output, translation ) && translation.instructions == 4,
		   "Artus worldspawn team, parameter wait, enemy and lock did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *team   = strstr( script, "owner.jkxSetActor( \"SET_ENEMY_TEAM\", 2 )" );
	const char *wait   = strstr( script, "owner.jkxWaitForParm( 1 )" );
	const char *enemy  = strstr( script, "owner.setNamedEnemy( \"warden\" )" );
	const char *lock   = strstr( script, "owner.jkxSetActor( \"SET_LOCKED_ENEMY\", 1 )" );
	Check( team && wait && enemy && lock && team < wait && wait < enemy && enemy < lock,
		   "Artus worldspawn lost the owner, authored operation order or runtime parameter slot" );
	memcpy( bytes + teamOffset, "TEAM_BOGUS", sizeof( "TEAM_BOGUS" ) );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "get_warden3", &invalid, translation ) &&
			   translation.offset == 8,
		   "Artus worldspawn accepted an unknown enemy team" );
}

static void TestClosingCredits( ) {
	unsigned char	  bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int				  offset	   = 8;
	const char *const fields[]	   = { "SET_CLOSINGCREDITS" };
	for ( const char *field : fields ) {
		PutInt( bytes + offset, ravenIcarus::ID_SET );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const char *const members[] = { field, "true" };
		for ( const char *member : members ) {
			const int length = int( strlen( member ) ) + 1;
			PutInt( bytes + offset, ravenIcarus::TK_STRING );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, member, length );
			offset += 8 + length;
		}
	}
	for ( int academy = 0; academy < 2; ++academy ) {
		icarusView_t		view;
		icarusTranslation_t result = { };
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "runner_42", &output, result ),
			   "campaign credits translation" );
		output.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
					   "sys.setcvar( \"cg_endcredits\", \"1\" )" ) != NULL,
			   "missing credits event" );
	}
}

static void TestArenaUseScript( ) {
	unsigned char	  bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int				  offset	   = 8;
	const char *const fields[]	   = { "SET_PLAYER_USABLE", "SET_FUNC_USABLE_VISIBLE" };
	for ( const char *field : fields ) {
		PutInt( bytes + offset, ravenIcarus::ID_SET );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const char *const members[] = { field, "false" };
		for ( const char *member : members ) {
			const int length = int( strlen( member ) ) + 1;
			PutInt( bytes + offset, ravenIcarus::TK_STRING );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, member, length );
			offset += 8 + length;
		}
	}
	PutInt( bytes + offset, ravenIcarus::ID_WAIT );
	PutInt( bytes + offset + 4, 1 );
	PutInt( bytes + offset + 9, ravenIcarus::TK_FLOAT );
	PutInt( bytes + offset + 13, 4 );
	PutFloat( bytes + offset + 17, 200.0f );
	offset += 21;
	const int use = offset;
	PutInt( bytes + offset, ravenIcarus::ID_USE );
	PutInt( bytes + offset + 4, 1 );
	PutInt( bytes + offset + 9, ravenIcarus::TK_STRING );
	PutInt( bytes + offset + 13, 5 );
	memcpy( bytes + offset + 17, "gate", 5 );
	offset += 22;
	icarusView_t		view;
	icarusTranslation_t result = { };
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "runner_42", &output, result ),
		   "Academy arena use callback rejected" );
	output.bytes.Append( 0 );
	const char *script	 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *gate	 = strstr( script, "owner.jkxSetActor( \"SET_PLAYER_USABLE\", 0 )" );
	const char *hide	 = strstr( script, "owner.jkxSetBrushVisible( 0 )" );
	const char *wait	 = strstr( script, "sys.jkxWaitMS(" );
	const char *activate = strstr( script, "owner.useNamedTarget( \"gate\"" );
	Check( strstr( script, "namespace jk3" ) && gate && hide && wait && activate && gate < hide && hide < wait &&
			   wait < activate,
		   "Academy use callback lost server command order" );
	PutInt( bytes + use, ravenIcarus::ID_REMOVE );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ),
		   "server remove operation rejected" );
}

static void TestIcarusActorFlags( ) {
	unsigned char bytes[ 2048 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char	 *fields[]		= { "SET_LEADER",
									"SET_LEADER",
									"SET_IGNOREENEMIES",
									"SET_IGNOREENEMIES",
									"SET_CROUCHED",
									"SET_CROUCHED",
									"SET_FIRE_WEAPON",
									"SET_FIRE_WEAPON",
									"SET_FACE_MOVEDIR",
									"SET_DONT_FLEE",
									"SET_IGNOREPAIN",
									"SET_INVINCIBLE",
									"SET_PLAYER_USABLE",
									"SET_PLAYER_USABLE",
									"SET_DONT_FLEE",
									"SET_LOCKED_ENEMY",
									"SET_NOTARGET",
									"SET_PLAYER_LOCKED",
									"SET_PLAYER_LOCKED",
									"SET_NO_MINDTRICK",
									"SET_NO_MINDTRICK",
									"SET_NO_FORCE",
									"SET_NO_FORCE",
									"SET_NO_GROUPS",
									"SET_NO_GROUPS",
									"SET_FORCED_MARCH",
									"SET_FORCED_MARCH",
									"SET_LOCK_PLAYER_WEAPONS",
									"SET_LOCK_PLAYER_WEAPONS" };
	const char *values[] = { "NULL",  "none",  "true",	"false", "true",	"false", "true",  "false", "true",	"true",
							 "true",  "false", "true",	"false", "DEFAULT", "true",	 "true",  "true",  "false", "true",
							 "false", "true",  "false", "true",	 "false",	"true",	 "false", "true",  "false" };
	const int	  fieldCount	= sizeof( fields ) / sizeof( fields[ 0 ] );
	static_assert( sizeof( fields ) == sizeof( values ), "Actor flags require matching values" );
	int			  offset			= 8;
	int			  leaderValueOffset = 0;
	for ( int i = 0; i < fieldCount; ++i ) {
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const char *members[] = { fields[ i ], values[ i ] };
		for ( int member = 0; member < 2; ++member ) {
			const int length = int( strlen( members[ member ] ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, members[ member ], length );
			if ( i == 0 && member == 1 ) {
				leaderValueOffset = offset + 8;
			}
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "actor_flags", &output, translation ) &&
			   translation.instructions == fieldCount,
		   "ICARUS leader clearing and enemy-ignore flags did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxSetActor( \"SET_NO_MINDTRICK\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_NO_MINDTRICK\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_NO_FORCE\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_NO_FORCE\", 0 )" ) != NULL,
		   "Force immunity flags lost their values" );
	Check( strstr( script, "owner.jkxSetActor( \"SET_NO_GROUPS\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_NO_GROUPS\", 0 )" ) != NULL,
		   "ICARUS must preserve disabling and reenabling squad participation" );
	Check( strstr( script, "owner.jkxSetActor( \"SET_DONT_FLEE\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_LOCKED_ENEMY\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetScriptActorValue( \"SET_NOTARGET\", 1 )" ) != NULL,
		   "ICARUS rescue combat flags lost their authored values" );
	Check( strstr( script, "owner.jkxSetActor( \"SET_PLAYER_USABLE\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_PLAYER_USABLE\", 0 )" ) != NULL,
		   "ICARUS player use flag did not retain its enable and disable values" );
	Check( strstr( script, "owner.jkxSetActor( \"SET_IGNOREPAIN\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetScriptActorValue( \"SET_INVINCIBLE\", 0 )" ) != NULL,
		   "ICARUS actor protection flags did not retain their distinct values" );
	Check( strstr( script, "$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", 1 )" ) != NULL &&
			   strstr( script, "$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", 0 )" ) != NULL,
		   "ICARUS player lock did not retain both authored values" );
	Check( strstr( script, "$player1.setKey( \"lock_player_weapons\", \"1\" )" ) != NULL &&
			   strstr( script, "$player1.setKey( \"lock_player_weapons\", \"0\" )" ) != NULL,
		   "ICARUS weapon lock must affect the player regardless of script owner" );
	const char *leader = strstr( script, "owner.jkxSetActor( \"SET_LEADER\", 0 )" );
	Check( leader != NULL && strstr( leader + 1, "owner.jkxSetActor( \"SET_LEADER\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_IGNOREENEMIES\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_IGNOREENEMIES\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_CROUCHED\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_CROUCHED\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_FIRE_WEAPON\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_FIRE_WEAPON\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_FORCED_MARCH\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_FORCED_MARCH\", 0 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_FACE_MOVEDIR\", 1 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_DONT_FLEE\", 1 )" ) != NULL,
		   "ICARUS actor flag mapping changed" );
	memcpy( bytes + leaderValueOffset, "ky\"e", 4 );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "actor_flags", &invalid, translation ) &&
			   translation.offset == 8,
		   "ICARUS accepted an invalid character in a named leader" );
}

static void TestIcarusFollowLeader( ) {
	unsigned char	  bytes[ 1024 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *const fields[]		= {
		"SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE",
		"SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE", "SET_BEHAVIOR_STATE",
		"SET_BEHAVIOR_STATE", "SET_LEADER",			"SET_FOLLOWDIST" };
	const char *const values[]			  = { "BS_ADVANCE_FIGHT", "BS_FLEE",	  "BS_SEARCH",		  "BS_WANDER",
											  "BS_JUMP",		  "BS_CINEMATIC", "BS_SLEEP",		  "BS_NOCLIP",
											  "BS_REMOVE",		  "BS_WAIT",	  "BS_FOLLOW_LEADER", "kyle" };
	int				  offset			  = 8;
	int				  distanceInstruction = 0;
	int				  distanceValue		  = 0;
	for ( int i = 0; i < 13; ++i ) {
		if ( i == 12 ) {
			distanceInstruction = offset;
		}
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const int fieldLength = int( strlen( fields[ i ] ) ) + 1;
		PutInt( bytes + offset, 4 );
		PutInt( bytes + offset + 4, fieldLength );
		memcpy( bytes + offset + 8, fields[ i ], fieldLength );
		offset += 8 + fieldLength;
		if ( i == 12 ) {
			PutInt( bytes + offset, 6 );
			PutInt( bytes + offset + 4, 4 );
			distanceValue = offset + 8;
			PutFloat( bytes + distanceValue, 200.0f );
			offset += 12;
		} else {
			const int valueLength = int( strlen( values[ i ] ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, valueLength );
			memcpy( bytes + offset + 8, values[ i ], valueLength );
			offset += 8 + valueLength;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "follow_leader", &output, translation ) &&
			   translation.instructions == 13,
		   "ICARUS authored follow leader sequence did not translate" );
	output.bytes.Append( 0 );
	const char *script	 = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *advance	   = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 12 )" );
	const char *completion = strstr( script, "owner.getFloatKey( \"advanceFightPending\" )" );
	const char *flee	  = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 11 )" );
	const char *search	  = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 9 )" );
	const char *wander	  = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 10 )" );
	const char *jump	  = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 8 )" );
	const char *cinematic = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 7 )" );
	const char *sleep	 = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 6 )" );
	const char *noClip	 = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 5 )" );
	const char *remove	 = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 4 )" );
	const char *wait	 = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 3 )" );
	const char *mode	 = strstr( script, "owner.jkxSetActor( \"SET_BEHAVIOR_STATE\", 2 )" );
	const char *leader	 = strstr( script, "owner.setNamedLeader( \"kyle\" )" );
	const char *distance = strstr( script, "owner.jkxSetActor( \"SET_FOLLOWDIST\", 200 )" );
	Check( !strstr( script, "scriptEvent " ) && mode != NULL && advance && completion && advance < completion && flee &&
			   completion < flee && search != NULL && flee < search && wander != NULL && search < wander &&
			   jump != NULL && wander < jump && cinematic != NULL && jump < cinematic && sleep != NULL &&
			   cinematic < sleep && noClip != NULL && sleep < noClip && remove != NULL && noClip < remove &&
			   wait != NULL && remove < wait && wait < mode && leader != NULL && distance != NULL && mode < leader &&
			   leader < distance,
		   "ICARUS did not preserve the follow mode, named leader and authored distance in order" );
	PutFloat( bytes + distanceValue, -1.0f );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "follow_leader", &invalid, translation ) &&
			   translation.offset == distanceInstruction && translation.opcode == 26,
		   "ICARUS negative follow distance did not report its source instruction" );
}

struct icarusVoiceFixture_t {
	icarusSoundMode_t mode;
	int				  calls;
	bool			  silent;
};

static bool TestIcarusVoiceSample( const char *sample, int, icarusSoundMode_t mode, char ( &path )[ 128 ],
								   void *context ) {
	icarusVoiceFixture_t &fixture = *static_cast<icarusVoiceFixture_t *>( context );
	++fixture.calls;
	if ( mode != fixture.mode || strcmp( sample, "sound/jan.wav" ) != 0 ) {
		return false;
	}
	idStr::snPrintf( path, sizeof( path ), "%s", fixture.silent ? "" : "sound/jk2/jan_cue" );
	return true;
}

// Receiver entry wrappers follow the ordinary script and contain a second
// dispatch site. They are never reached by falling through a local WAIT.
static bool IcarusBodyContains( const char *body, const char *needle ) {
	const char *end	  = strstr( body, "float icarus_group_" );
	const char *match = strstr( body, needle );
	return match && ( !end || match < end );
}

static void TestIcarusVoiceMode( const char *channel, icarusSoundMode_t mode, bool silent = false ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const int	  opcodes[]	   = { 41, 20, 25, 42, 23 };
	const int	  members[]	   = { 1, 2, 0, 1, 1 };
	const char	 *texts[]	   = { "shh", channel, "sound/jan.wav", "shh", "shh" };
	int			  offset	   = 8;
	int			  textIndex	   = 0;
	for ( int i = 0; i < 5; ++i ) {
		PutInt( bytes + offset, opcodes[ i ] );
		PutInt( bytes + offset + 4, members[ i ] );
		offset += 9;
		for ( int member = 0; member < members[ i ]; ++member ) {
			const char *text   = texts[ textIndex++ ];
			const int	length = int( strlen( text ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, text, length );
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	icarusVoiceFixture_t fixture = { mode, 0, silent };
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "voice_mode", &output, translation, TestIcarusVoiceSample, &fixture ) &&
			   fixture.calls == 1,
		   "ICARUS voice did not preserve the source sample and channel mode" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *cue	   = strstr( script, "owner.jkxVoice( \"sound/jk2/jan_cue\", " );
	const char *binding =
		strstr( script, "owner.setKey( \"script_voice_voice_mode_8\", owner.getKey( \"voiceTaskToken\" )" );
	const char *call = strstr( script, "icarus_voice_mode_task_8( owner, 0 )" );
	Check( ( silent ? !cue && !binding : cue && binding && cue < binding ) &&
			   strstr( script, "owner.setKey( \"script_voice_voice_mode_8\", \"\" )" ) && call &&
			   strstr( call, "owner.jkxVoicePlaying( owner.getFloatKey( \"script_voice_voice_mode_8\" ) )" ),
		   "ICARUS voice changed task startup or playback-based join" );
}

static void TestIcarusNamedNavGoal( ) {
	unsigned char	  bytes[ 256 ]	 = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const int		  opcodes[]		 = { 41, 26, 25, 42, 30, 23, 30 };
	const int		  members[]		 = { 1, 2, 0, 1, 1, 1, 1 };
	const char *const texts[]		 = { "patrol", "SET_NAVGOAL", "post", "patrol", "midway", "patrol", "arrived" };
	int				  offset		 = 8;
	int				  textIndex		 = 0;
	int				  goalTextOffset = 0;
	int				  waitTextOffset = 0;
	int				  goalInstructionOffset = 0;
	for ( int i = 0; i < int( sizeof( opcodes ) / sizeof( opcodes[ 0 ] ) ); ++i ) {
		if ( opcodes[ i ] == 26 ) {
			goalInstructionOffset = offset;
		}
		PutInt( bytes + offset, opcodes[ i ] );
		PutInt( bytes + offset + 4, members[ i ] );
		offset += 9;
		for ( int member = 0; member < members[ i ]; ++member ) {
			const char *text   = texts[ textIndex++ ];
			const int	length = int( strlen( text ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			if ( opcodes[ i ] == 26 && member == 1 ) {
				goalTextOffset = offset + 8;
			} else if ( opcodes[ i ] == 23 ) {
				waitTextOffset = offset + 8;
			}
			memcpy( bytes + offset + 8, text, length );
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "named_nav", &output, translation ),
		   "ICARUS named movement did not translate" );
	output.bytes.Append( 0 );
	const char *script	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *start	= strstr( script, "owner.jkxStartNavGoal( \"post\" )" );
	const char *call	= strstr( script, "icarus_named_nav_task_8( owner, 0 )" );
	const char *midway	= strstr( script, "owner.useNamedTarget( \"midway\"" );
	const char *join =
		strstr( script, "jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" ), 0, \"navtask_named_nav_8\" )" );
	const char *arrived = strstr( script, "owner.useNamedTarget( \"arrived\"" );
	Check( start && call && midway && join && arrived && start < call && call < midway && midway < join &&
			   join < arrived && !strstr( start + 1, "owner.jkxStartNavGoal(" ) &&
			   !IcarusBodyContains( call + 1, "icarus_named_nav_task_8( owner," ) &&
			   strstr( script, "thread " ) == NULL && strstr( start, "< 0 ) { return 0; }" ) &&
			   strstr( start, "owner.setKey( \"navtask_named_nav_8\", owner.getKey( \"navgoal_serial\" )" ) &&
			   !strstr( script, "float jkxIcarusJoinNavGoal(" ),
		   "ICARUS named movement must launch once, keep work between DO and WAIT, and gate continuation on arrival" );

	memcpy( bytes + waitTextOffset, "unseen", sizeof( "unseen" ) );
	testFile_t unknownWait;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "named_nav", &unknownWait, translation ),
		   "A WAIT on a group from an earlier callback was rejected" );
	unknownWait.bytes.Append( 0 );
	const char *lookup =
		strstr( reinterpret_cast<const char *>( unknownWait.bytes.Ptr( ) ), "jkxIcarusJoinGroup( owner, \"unseen\" )" );
	Check( lookup && strstr( lookup, "owner.useNamedTarget( \"arrived\"" ),
		   "An unresolved WAIT must consult the receiver before continuing" );
	memcpy( bytes + waitTextOffset, "patrol", sizeof( "patrol" ) );
	memcpy( bytes + goalTextOffset, "null", sizeof( "null" ) );
	testFile_t cancel;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "named_nav", &cancel, translation ),
		   "NULL navigation should cancel the current goal" );
	cancel.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( cancel.bytes.Ptr( ) ), "owner.jkxStartNavGoal( \"null\" )" ),
		   "NULL navigation dropped the cancellation" );
	memcpy( bytes + goalTextOffset, "a\"bc", sizeof( "a\"bc" ) );
	testFile_t invalidGoal;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "named_nav", &invalidGoal, translation ) &&
			   translation.offset == goalInstructionOffset && translation.opcode == 26,
		   "invalid named movement goal did not report its source instruction" );
}

static void TestIcarusMoveTagParameter( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = 8;
	PutInt( bytes + offset, 21 );
	PutInt( bytes + offset + 4, 6 );
	offset += 9;
	const int	types[]			= { 49, 36, 6, 4, 6, 6 };
	const float values[]		= { 49, 36, 4, 0, 54, 1000 };
	const char	parm[]			= "SET_PARM2";
	int			parameterOffset = 0;
	for ( int i = 0; i < 6; ++i ) {
		PutInt( bytes + offset, types[ i ] );
		PutInt( bytes + offset + 4, i == 3 ? sizeof( parm ) : 4 );
		offset += 8;
		if ( i == 3 ) {
			parameterOffset = offset;
			memcpy( bytes + offset, parm, sizeof( parm ) );
			offset += sizeof( parm );
		} else {
			PutFloat( bytes + offset, values[ i ] );
			offset += 4;
		}
	}
	PutInt( bytes + offset, 23 );
	PutInt( bytes + offset + 4, 1 );
	offset += 9;
	PutInt( bytes + offset, 6 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 1000 );
	offset += 12;
	icarusView_t		script;
	testFile_t			output;
	icarusTranslation_t result = { };
	const bool			translated =
		script.Open( bytes, offset ) && WriteIcarusScript( script, "machine_move", &output, result );
	if ( !translated ) {
		fprintf( stderr, "Parameter MOVE fixture: decode %d at %d, translate opcode %u at %d\n", script.Error( ),
				 script.ErrorOffset( ), result.opcode, result.offset );
	}
	Check( translated, "Raven parameter-selected mover tag failed to translate" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *move = strstr( text, "owner.jkxMoveToTagParameter( 2, 1.000 )" );
	Check( move != NULL && strstr( move, "sys.jkxWaitMS( 1000.000000000 )" ) != NULL &&
			   strstr( move, "sys.waitFor( owner )" ) == NULL,
		   "parameter-selected mover must use source duration and only the explicit source wait" );
	bytes[ parameterOffset + sizeof( parm ) - 2 ] = '0';
	testFile_t rejected;
	Check( script.Open( bytes, offset ) && !WriteIcarusScript( script, "machine_move", &rejected, result ) &&
			   result.opcode == 21 && result.offset == 8,
		   "invalid Raven mover parameter did not report its source instruction" );
}

static void TestIcarusMouseEvents( ) {
	unsigned char	  bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *const fields[]	   = { "SET_VIEWENTITY", "SET_VIEWENTITY", "SET_WALKSPEED", "SET_RUNSPEED" };
	const char *const targets[]	   = { "mouse", "NULL" };
	const float		  speeds[]	   = { 180, 300 };
	int				  offset	   = 8;
	for ( int i = 0; i < 4; ++i ) {
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const int length = int( strlen( fields[ i ] ) ) + 1;
		PutInt( bytes + offset, 4 );
		PutInt( bytes + offset + 4, length );
		memcpy( bytes + offset + 8, fields[ i ], length );
		offset += 8 + length;
		if ( i < 2 ) {
			const int targetLength = int( strlen( targets[ i ] ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, targetLength );
			memcpy( bytes + offset + 8, targets[ i ], targetLength );
			offset += 8 + targetLength;
		} else {
			PutInt( bytes + offset, 6 );
			PutInt( bytes + offset + 4, 4 );
			PutFloat( bytes + offset + 8, speeds[ i - 2 ] );
			offset += 12;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "mouse_events", &output, translation ) &&
			   translation.instructions == 4,
		   "ICARUS mouse control and movement setters did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( !strstr( script, "scriptEvent " ) && strstr( script, "owner.jkxSetViewEntity( \"mouse\" )" ) != NULL &&
			   strstr( script, "owner.jkxSetViewEntity( \"NULL\" )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_WALKSPEED\", 180 )" ) != NULL &&
			   strstr( script, "owner.jkxSetActor( \"SET_RUNSPEED\", 300 )" ) != NULL,
		   "ICARUS mouse events lost their owner, movement speed or clear operation" );
}

static void TestIcarusViewTarget( ) {
	unsigned char bytes[ 320 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *fields[] = { "SET_VIEWTARGET", "SET_LOOK_TARGET", "SET_CAPTURE", "SET_WATCHTARGET", "SET_WATCHTARGET" };
	const char *targets[]	   = { "st_guard2", "st_guard2", "imp_go1", "trip1", "NULL" };
	int			  offset	   = 8;
	for ( int i = 0; i < 5; ++i ) {
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const char *members[] = { fields[ i ], targets[ i ] };
		for ( int member = 0; member < 2; ++member ) {
			const int length = int( strlen( members[ member ] ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, members[ member ], length );
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "view_target", &output, translation ) &&
			   translation.instructions == 5,
		   "ICARUS authored view and look target did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( !strstr( script, "scriptEvent " ) && strstr( script, "owner.jkxViewTarget( \"st_guard2\" )" ) != NULL &&
			   strstr( script, "setActorCaptureGoal( owner, \"imp_go1\" )" ) != NULL &&
			   strstr( script, "owner.jkxLookTarget( \"st_guard2\" )" ) != NULL &&
			   strstr( script, "owner.jkxWatchTarget( \"trip1\" )" ) != NULL &&
			   strstr( script, "owner.jkxWatchTarget( \"NULL\" )" ) != NULL,
		   "ICARUS one-shot view target and persistent look target were conflated" );
}

static void TestIcarusEnemy( ) {
	unsigned char bytes[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char	 *targets[]	   = { "kyle", "NULL" };
	int			  offset	   = 8;
	for ( int i = 0; i < 2; ++i ) {
		PutInt( bytes + offset, 26 );
		PutInt( bytes + offset + 4, 2 );
		offset += 9;
		const char *members[] = { "SET_ENEMY", targets[ i ] };
		for ( int member = 0; member < 2; ++member ) {
			const int length = int( strlen( members[ member ] ) ) + 1;
			PutInt( bytes + offset, 4 );
			PutInt( bytes + offset + 4, length );
			memcpy( bytes + offset + 8, members[ member ], length );
			offset += 8 + length;
		}
	}
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "enemy", &output, translation ) &&
			   translation.instructions == 2,
		   "ICARUS authored enemy assignment and clear did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( !strstr( script, "scriptEvent " ) && strstr( script, "owner.setNamedEnemy( \"kyle\" )" ) != NULL &&
			   strstr( script, "owner.setNamedEnemy( \"NULL\" )" ) != NULL,
		   "ICARUS enemy assignment lost the authored target or clear operation" );
}

static int AddIcarusRunFixtureText( unsigned char *bytes, int offset, int opcode, const char *text ) {
	const int length = int( strlen( text ) ) + 1;
	PutInt( bytes + offset, opcode );
	PutInt( bytes + offset + 4, 1 );
	bytes[ offset + 8 ] = 0;
	PutInt( bytes + offset + 9, 4 );
	PutInt( bytes + offset + 13, length );
	memcpy( bytes + offset + 17, text, length );
	return offset + 17 + length;
}

struct icarusRunFixture_t {
	const unsigned char *bytes;
	int					 length;
	int					 loads;
};

static bool LoadIcarusRunFixture( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	icarusRunFixture_t &fixture = *static_cast<icarusRunFixture_t *>( context );
	++fixture.loads;
	if ( strcmp( path, "scripts/scenes/end.ibi" ) != 0 || fixture.bytes == NULL || fixture.length > maximumBytes ) {
		return false;
	}
	bytes.SetNum( fixture.length );
	memcpy( bytes.Ptr( ), fixture.bytes, fixture.length );
	return true;
}

static void TestIcarusRunClosure( ) {
	unsigned char root[ 256 ]  = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  rootEnd	   = AddIcarusRunFixtureText( root, 8, 29, "before" );
	const int	  firstRun	   = rootEnd;
	rootEnd					   = AddIcarusRunFixtureText( root, rootEnd, 32, "Scenes/END" );
	rootEnd					   = AddIcarusRunFixtureText( root, rootEnd, 32, "scripts/scenes/end.ibi" );
	rootEnd					   = AddIcarusRunFixtureText( root, rootEnd, 29, "after" );
	unsigned char child[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  childEnd	   = AddIcarusRunFixtureText( child, 8, 30, "cleanup" );
	PutInt( child + childEnd, 23 );
	PutInt( child + childEnd + 4, 1 );
	PutInt( child + childEnd + 9, 6 );
	PutInt( child + childEnd + 13, 4 );
	PutFloat( child + childEnd + 17, 2000.0f );
	childEnd += 21;
	icarusRunFixture_t	fixture = { child, childEnd, 0 };
	icarusView_t		view;
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 2048;
	testFile_t			output;
	Check( view.Open( root, rootEnd ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &output, result, failure, work,
										  LoadIcarusRunFixture, &fixture ) &&
			   fixture.loads == 1 && result.instructions == 6,
		   "literal RUN closure did not link and deduplicate the canonical dependency" );
	output.bytes.Append( 0 );
	const char *script		  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( !strstr( script, "JKX_NATIVE_" ) && !strstr( script, "float jkxIcarusJoinGroup(" ),
		   "RUN dependencies must use the shared startup helpers" );
	const char *childFunction = strstr( script, "void icarus_start_run_1( entity owner )" );
	const char *wait		  = strstr( script, "sys.jkxWaitMS( 2000.000000000 );" );
	const char *before		  = strstr( script, "sys.println( \"before\" )" );
	const char *call		  = strstr( script, "icarus_start_run_1( owner );" );
	const char *after		  = strstr( script, "sys.println( \"after\" )" );
	Check( childFunction != NULL && wait != NULL && before != NULL && call != NULL && after != NULL &&
			   childFunction < wait && wait < before && before < call && call < after &&
			   strstr( script, "thread" ) == NULL,
		   "RUN did not preserve same-owner, synchronous continuation" );
	testFile_t missing;
	fixture.bytes = NULL;
	work		  = 2048;
	Check( !WriteIcarusScriptWithRuns( view, "scenes/start", "start", &missing, result, failure, work,
									   LoadIcarusRunFixture, &fixture ) &&
			   missing.bytes.Num( ) == 0 && result.offset == firstRun && result.opcode == 32 &&
			   strcmp( failure, "scripts/scenes/start.ibi" ) == 0,
		   "missing RUN dependency was published or lost its source instruction" );
	fixture.bytes  = child;
	fixture.length = AddIcarusRunFixtureText( child, 8, 32, "scripts/scenes/start.ibi" );
	testFile_t cycle;
	work = 2048;
	Check( !WriteIcarusScriptWithRuns( view, "scenes/start", "start", &cycle, result, failure, work,
									   LoadIcarusRunFixture, &fixture ) &&
			   cycle.bytes.Num( ) == 0 && result.offset == 8 && result.opcode == 32 &&
			   strcmp( failure, "scripts/scenes/end.ibi" ) == 0,
		   "cyclic RUN dependency was published or lost its child source instruction" );
}

static int AddIcarusLoopFixtureNumber( unsigned char *bytes, int offset, float value ) {
	PutInt( bytes + offset, 6 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, value );
	return offset + 12;
}

static int AddIcarusLoopFixtureBlock( unsigned char *bytes, int offset, int opcode, int members ) {
	PutInt( bytes + offset, opcode );
	PutInt( bytes + offset + 4, members );
	bytes[ offset + 8 ] = 0;
	return offset + 9;
}

static void TestIcarusLiteralLoop( ) {
	unsigned char bytes[ 384 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, 19, "officer" );
	PutInt( bytes + 12, 2 );
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	const int task = offset;
	offset		   = AddIcarusRunFixtureText( bytes, offset, 41, "gesture" );
	const int set  = offset;
	offset		   = AddIcarusRunFixtureText( bytes, offset, 26, "SET_ANIM_BOTH" );
	PutInt( bytes + set + 4, 2 );
	const char clip[] = "BOTH_CONSOLE1";
	PutInt( bytes + offset, 4 );
	PutInt( bytes + offset + 4, sizeof( clip ) );
	memcpy( bytes + offset + 8, clip, sizeof( clip ) );
	offset += 8 + sizeof( clip );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 27, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset = AddIcarusRunFixtureText( bytes, offset, 42, "gesture" );
	offset = AddIcarusRunFixtureText( bytes, offset, 23, "gesture" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, 29, "main continues" );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "loop", &output, result ),
		   "ICARUS loop could not join an animation task declared in its enclosing AFFECT" );
	icarusInstruction_t request;
	Check( view.ReadInstruction( set, request ) && view.LiteralAnimation( request ) &&
			   !strcmp( view.LiteralAnimation( request ), clip ) && view.ReadInstruction( task, request ) &&
			   !view.LiteralAnimation( request ),
		   "Dependency discovery must select the literal animation, not its enclosing task name" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	char		call[ 96 ];
	idStr::snPrintf( call, sizeof( call ), "icarus_loop_task_%d( owner, 0 )", task );
	const char *receiver = strstr( script, "void icarus_loop_affect_8( entity owner ) {" );
	const char *loop	 = receiver ? strstr( receiver, "while ( !!owner ) {" ) : NULL;
	const char *yield	 = loop != NULL ? strstr( loop, "sys.waitFrame();" ) : NULL;
	const char *dispatch = yield ? strstr( yield, call ) : NULL;
	Check( dispatch && IcarusBodyContains( dispatch, "owner.getKey( \"anim_task_upper\" )" ) &&
			   IcarusBodyContains( dispatch, "owner.getKey( \"anim_task_lower\" )" ) &&
			   strstr( script, "sys.println( \"main continues\" )" ) != NULL,
		   "ICARUS infinite loop lost cooperative scheduling, join or independent parent continuation" );

	int finite = AddIcarusLoopFixtureBlock( bytes, 8, 27, 1 );
	finite	   = AddIcarusLoopFixtureNumber( bytes, finite, 2.0f );
	finite	   = AddIcarusRunFixtureText( bytes, finite, 29, "repeat" );
	finite	   = AddIcarusLoopFixtureBlock( bytes, finite, 25, 0 );
	testFile_t bounded;
	Check( view.Open( bytes, finite ) && WriteIcarusScript( view, "bounded", &bounded, result ),
		   "ICARUS finite literal loop did not translate" );
	bounded.bytes.Append( 0 );
	const char *finiteScript = reinterpret_cast<const char *>( bounded.bytes.Ptr( ) );
	const char *boundedHead	 = strstr( finiteScript, "jkxLoop8 < 2" );
	Check( boundedHead && !strstr( boundedHead, "sys.waitFrame();" ), "ICARUS literal loop count changed" );
	const float counts[] = { 2.75f, 0.0f, -0.5f };
	for ( int i = 0; i < 3; ++i ) {
		PutFloat( bytes + 25, counts[ i ] );
		testFile_t truncated;
		Check( view.Open( bytes, finite ) && WriteIcarusScript( view, "truncated", &truncated, result ),
			   "ICARUS fractional literal loop did not translate" );
		truncated.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( truncated.bytes.Ptr( ) ),
					   i == 0 ? "jkxLoop8 < 2" : "jkxLoop8 < 1" ) != NULL,
			   "ICARUS loop must truncate before testing zero" );
	}
	PutFloat( bytes + 25, -1.0f );
	testFile_t invalid;
	Check( view.Open( bytes, finite ) && !WriteIcarusScript( view, "invalid", &invalid, result ) &&
			   result.offset == 8 && result.opcode == 27,
		   "ICARUS accepted an unbounded foreground loop" );
}

static void TestIcarusTimedUseCycle( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 27, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	const int firstWait		   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 3000.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "c_on" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 3000.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "c_off" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusTimedUseCycle( view, 1563, &output, result ) &&
			   result.instructions == 4,
		   "ICARUS timed USE cycle did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *wait   = strstr( script, "sys.jkxWaitMS( 3000.000000000 );" );
	const char *guard  = wait != NULL ? strstr( wait, "if ( !owner ) { return; }" ) : NULL;
	const char *on	   = guard != NULL ? strstr( guard, "owner.useNamedTarget( \"c_on\"" ) : NULL;
	const char *next   = on != NULL ? strstr( on, "sys.jkxWaitMS( 3000.000000000 );" ) : NULL;
	Check( strstr( script, "while ( !!owner )" ) != NULL && strstr( script, "inactive" ) == NULL &&
			   !strstr( script, "scriptEvent " ) && next != NULL &&
			   strstr( next, "owner.useNamedTarget( \"c_off\"" ) != NULL,
		   "ICARUS timed USE cycle changed wait, owner lifetime or phase order" );
	PutFloat( bytes + firstWait + 8, 0.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusTimedUseCycle( view, 1563, NULL, result ),
		   "ICARUS accepted a zero-duration cycle phase" );
}

static void TestIcarusActorSignals( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, ID_SIGNAL, "Student Line" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_LOOP, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_WAITSIGNAL, "Student Line" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	testFile_t			foreground;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScript( view, "student", &foreground, result ),
		   "Foreground signal loop rejected" );
	foreground.bytes.Append( 0 );
	// The first signal is already latched. Guard the next iteration even
	// when the first WAITSIGNAL required no suspension.
	const char *signal = strstr( reinterpret_cast<const char *>( foreground.bytes.Ptr( ) ),
								 "owner.jkxScriptSignal( \"Student Line\", 1 )" );
	const char *guard  = signal ? strstr( signal, "while ( !!owner )" ) : NULL;
	guard			   = guard ? strstr( guard, " == sys.jkxScriptFrame() ) {" ) : NULL;
	guard			   = guard ? strstr( guard, "sys.waitFrame();\n\t\tif ( !owner ) { return; }" ) : NULL;
	guard			   = guard ? strstr( guard, " = sys.jkxScriptFrame();" ) : NULL;
	guard			   = guard ? strstr( guard, "!owner.jkxScriptSignal( \"Student Line\", 0 )" ) : NULL;
	Check( guard && strstr( guard, "if ( !owner ) { return; }" ), "Prelatched signal lost re-entry or owner guard" );
	Check( WriteIcarusScript( view, "student", &output, result, NULL, NULL, true ), "actor spawn loop rejected" );
	icarusRunFixture_t fixture = { bytes, offset, 0 };
	char			   failure[ 512 ];
	uint64_t		   work = 100000;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "start", NULL, result, failure, work, LoadIcarusRunFixture,
									  &fixture, NULL, NULL, true ),
		   "linked spawn rejected" );
	unsigned char root[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const int	  length	  = AddIcarusRunFixtureText( root, 8, 32, "scenes/end" );
	testFile_t	  child;
	Check( view.Open( root, length, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &child, result, failure, work,
										  LoadIcarusRunFixture, &fixture, NULL, NULL, true ) &&
			   fixture.loads == 1,
		   "Child RUN signal loop rejected" );
	child.bytes.Append( 0 );
	const char *childLoop = strstr( reinterpret_cast<const char *>( child.bytes.Ptr( ) ), "while ( !!owner )" );
	Check( childLoop && strstr( childLoop, "!owner.jkxScriptSignal( \"Student Line\", 0 )" ),
		   "child RUN inherited spawn lifetime" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( text, "owner.jkxScriptSignal( \"Student Line\", 1 )" ) &&
			   strstr( text, "while ( !!owner && owner.getHealth() > 0 )" ) &&
			   strstr( text, "!owner.jkxScriptSignal( \"Student Line\", 0 )" ),
		   "actor signal scheduling changed" );
}

static void TestIcarusUseBeforeWaitCycle( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_LOOP, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "mousebolt" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "mousebolton" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 3500.0f );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "mousebolt" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_USE, "mouseboltoff" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	idList<const char *> absentTargets;
	absentTargets.Append( "mousebolton" );
	absentTargets.Append( "mouseboltoff" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusTimedUseCycle( view, 89, &output, result, &absentTargets ) &&
			   result.instructions == 6,
		   "ICARUS USE-before-WAIT cycle did not translate" );
	output.bytes.Append( 0 );
	const char *script	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *on		= strstr( script, "owner.useNamedTarget( \"mousebolt\"" );
	const char *waitOn	= on != NULL ? strstr( on, "sys.jkxWaitMS( 3500.000000000 );" ) : NULL;
	const char *off		= waitOn != NULL ? strstr( waitOn, "owner.useNamedTarget( \"mousebolt\"" ) : NULL;
	const char *waitOff = off != NULL ? strstr( off, "sys.jkxWaitMS( 2000.000000000 );" ) : NULL;
	Check( waitOff != NULL && strstr( on, "Source target \"mousebolton\" has no receiver" ) != NULL &&
			   strstr( off, "Source target \"mouseboltoff\" has no receiver" ) != NULL &&
			   strstr( script, "owner.useNamedTarget( \"mousebolton\"" ) == NULL &&
			   strstr( script, "owner.useNamedTarget( \"mouseboltoff\"" ) == NULL,
		   "ICARUS USE-before-WAIT cycle changed phase order or bound absent targets" );
}

static void TestIcarusUpperHold( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, 26, "SET_ANIM_UPPER" );
	PutInt( bytes + 12, 2 );
	const char clip[] = "BOTH_COCKPIT_TALKR1START";
	PutInt( bytes + offset, 4 );
	PutInt( bytes + offset + 4, sizeof( clip ) );
	memcpy( bytes + offset + 8, clip, sizeof( clip ) );
	offset += 8 + sizeof( clip );
	const int hold = offset;
	offset		   = AddIcarusRunFixtureText( bytes, offset, 26, "SET_ANIM_HOLDTIME_UPPER" );
	PutInt( bytes + hold + 4, 2 );
	PutInt( bytes + offset, 6 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, -1.0f );
	offset += 12;

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "upper_hold", &output, translation ) &&
			   translation.instructions == 2,
		   "ICARUS upper animation hold could not translate the retail operand" );
	output.bytes.Append( 0 );
	const char *script	  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *play	  = strstr( script, "owner.jkxPlayUpperAnim( \"BOTH_COCKPIT_TALKR1START\" )" );
	const char *upperHold = strstr( script, "owner.jkxHoldUpperAnim()" );
	Check( play != NULL && upperHold != NULL && play < upperHold && strstr( script, "owner.jkxHoldAnim()" ) == NULL,
		   "ICARUS upper hold did not retain independent channel and order" );
	PutFloat( bytes + offset - 4, 120.0f );
	for ( int academy = 0; academy < 2; ++academy ) {
		testFile_t timed;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "upper_hold", &timed, translation ) && translation.instructions == 2,
			   "ICARUS timed upper hold did not translate" );
		timed.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( timed.bytes.Ptr( ) );
		Check( strstr( text, "owner.jkxPlayUpperAnim( \"BOTH_COCKPIT_TALKR1START\" ) || !owner.jkxSetActor( "
							 "\"SET_ANIM_HOLDTIME_UPPER\", 120 )" ) &&
				   !strstr( strstr( text, "owner.jkxSetActor( \"SET_ANIM_HOLDTIME_" ), "while ( !!owner" ),
			   "ICARUS timed upper hold must start before waiting for the actor" );
	}
}

static int AddCameraFixtureText( unsigned char *bytes, int offset, const char *text ) {
	const int length = int( strlen( text ) ) + 1;
	PutInt( bytes + offset, 4 );
	PutInt( bytes + offset + 4, length );
	memcpy( bytes + offset + 8, text, length );
	return offset + 8 + length;
}

static void TestIcarusElevatorMoves( ) {
	unsigned char bytes[ 768 ]	 = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset		 = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset						 = AddCameraFixtureText( bytes, offset, "coolant_elevator" );
	offset						 = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset						 = AddIcarusLoopFixtureBlock( bytes, offset, 41, 1 );
	offset						 = AddCameraFixtureText( bytes, offset, "move" );
	const int		  firstMove	 = offset;
	int				  firstAngle = 0;
	int				  afterMove	 = 0;
	const char *const tags[]	 = { "coolant_el_dn", "coolant_el_up" };
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 21, 8 );
		PutInt( bytes + offset, 49 );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, 49.0f );
		offset += 12;
		offset = AddCameraFixtureText( bytes, offset, tags[ i ] );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
		PutInt( bytes + offset, 14 );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, 14.0f );
		offset += 12;
		if ( i == 0 ) {
			firstAngle = offset + 8;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
		}
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
		if ( i == 0 ) {
			afterMove = offset;
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 4000.0f );
		}
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
	offset = AddCameraFixtureText( bytes, offset, "move" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset = AddCameraFixtureText( bytes, offset, "move" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result = { };
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "elevator", &file, result ),
		   "retail elevator MOVE task did not translate" );
	file.bytes.Append( 0 );
	const char *text   = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *down   = strstr( text, "jkxMoveToTagZeroAngles( \"coolant_el_dn\", 2.000 )" );
	const char *up	   = strstr( text, "jkxMoveToTagZeroAngles( \"coolant_el_up\", 2.000 )" );
	const char *pause  = down != NULL ? strstr( down, "sys.jkxWaitMS( 4000.000000000 )" ) : NULL;
	// CTaskManager::Go starts the timed WAIT immediately after MOVE.
	// Only the named WAIT after DO waits for the elevator's final arrival.
	const char *joined = up ? strstr( up, "while ( !!owner && owner.getKey( \"script_move_task\" )" ) : NULL;
	Check( pause && joined && pause < up && !strstr( down, "sys.waitFor( owner )" ),
		   "elevator MOVE serialized the timer or lost its final arrival join" );
	PutFloat( bytes + firstAngle, 1.0f );
	testFile_t rotated;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "elevator", &rotated, result ),
		   "tagged elevator rotation rejected" );
	rotated.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( rotated.bytes.Ptr( ) ), "'1000 0 0', 1, 2.000" ),
		   "tagged elevator rotation lost its literal orientation" );
	PutFloat( bytes + firstAngle, 3601.0f );
	testFile_t rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "elevator", &rejected, result ) &&
			   result.offset == firstMove && result.opcode == 21,
		   "unsupported elevator rotation did not report its source instruction" );

	// Academy can issue a single MOVE and immediately REMOVE a named target.
	// Dispatch in this tick and only wait when the source explicitly joins.
	using namespace ravenIcarus;
	PutFloat( bytes + firstAngle, 0.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, afterMove, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "move" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_REMOVE, "coolant_elevator" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	testFile_t detached;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "crate", &detached, result ),
		   "Academy detached MOVE rejected" );
	detached.bytes.Append( 0 );
	const char *body   = reinterpret_cast<const char *>( detached.bytes.Ptr( ) );
	const char *call   = strstr( body, "if ( !icarus_crate_task_" );
	const char *remove = strstr( body, "owner.removeNamedTarget( \"coolant_elevator\"" );
	Check( call && remove && call < remove && strstr( call, "( owner, 0 )" ) &&
			   strstr( body, "if ( jkxWaitVoice ) { sys.waitFor( owner ); }" ) &&
			   !strstr( call, "sys.waitFor( owner )" ),
		   "unjoined MOVE delayed REMOVE" );
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "crate", NULL, result ),
		   "Outcast could not dispatch a detached MOVE" );
}

static void TestIcarusBedDispatch( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 1024 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset		= AddIcarusRunFixtureText( bytes, 8, ID_TASK, "raise_beds" );
	int			  firstTagText	= -1;
	for ( int i = 1; i <= 4; ++i ) {
		char receiver[ 16 ];
		char tag[ 16 ];
		idStr::snPrintf( receiver, sizeof( receiver ), "bed%d_model", i );
		idStr::snPrintf( tag, sizeof( tag ), "bed%d_ref", i );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_AFFECT, 2 );
		offset = AddCameraFixtureText( bytes, offset, receiver );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_MOVE, 4 );
		PutInt( bytes + offset, ID_TAG );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, float( ID_TAG ) );
		offset += 12;
		if ( i == 1 ) {
			firstTagText = offset + 8;
		}
		offset = AddCameraFixtureText( bytes, offset, tag );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_ORIGIN ) );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_DO, "raise_beds" );
	offset = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "raise_beds" );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "examiner", &output, result ),
		   "Base examiner task did not translate" );
	output.bytes.Append( 0 );
	const char *text  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *first = strstr( text, "jkxAffect( \"bed1_model\"" );
	const char *last  = strstr( text, "jkxAffect( \"bed4_model\"" );
	Check( first != NULL && last != NULL && first < last &&
			   strstr( text, "jkxMoveToTag( \"bed1_ref\", 2.000 )" ) != NULL &&
			   strstr( text, "jkxMoveToTag( \"bed4_ref\", 2.000 )" ) != NULL,
		   "Base examiner dispatch lost the authored receivers, tags, or durations" );
	bytes[ firstTagText + 3 ] = '9';
	testFile_t retargeted;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "examiner", &retargeted, result ),
		   "Mover task rejected an independent destination tag" );
	retargeted.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( retargeted.bytes.Ptr( ) );
	Check( strstr( text, "jkxAffect( \"bed1_model\"" ) && strstr( text, "jkxMoveToTag( \"bed9_ref\", 2.000 )" ) &&
			   !strstr( text, "jkxMoveToTag( \"bed1_ref\"" ),
		   "Mover destination was inferred from the receiver name" );
}

static void TestIcarusReceiverMoveTask( ) {
	using namespace ravenIcarus;
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_AFFECT, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "press" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset					   = AddIcarusRunFixtureText( bytes, offset, ID_TASK, "raise" );
	const int motionOffset	   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, ID_MOVE, 4 );
	PutInt( bytes + offset, ID_TAG );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, float( ID_TAG ) );
	offset			   = AddCameraFixtureText( bytes, offset + 12, "top" );
	const int angleType = offset + 8;
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_ORIGIN ) );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 350.0f );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	const int secondAffect = offset;
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_AFFECT, 2 );
	const int receiver = offset + 8;
	offset			   = AddCameraFixtureText( bytes, offset, "press" );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, float( TYPE_FLUSH ) );
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_DO, "raise" );
	const int afterDo	= offset;
	offset			   = AddIcarusRunFixtureText( bytes, offset, ID_WAIT, "raise" );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "press", &output, result ),
		   "same mover could not join its earlier task" );
	output.bytes.Append( 0 );
	const char *text	  = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *prototype = strstr( text, "float jkxWaitVoice );" );
	const char *call	  = strstr( text, "if ( !icarus_press_task_" );
	const char *move	  = strstr( text, "jkxMoveToTag( \"top\", 0.350 )" );
	Check( prototype && call && move && prototype < call && call < move &&
			   strstr( call, "owner.getKey( \"script_move_task\" ) == \"press_" ),
		   "mover task lost its declaration, duration or join" );

	int delayed = AddIcarusLoopFixtureBlock( bytes, afterDo, ID_WAIT, 1 );
	delayed		= AddIcarusLoopFixtureNumber( bytes, delayed, 25.0f );
	delayed		= AddIcarusRunFixtureText( bytes, delayed, ID_WAIT, "raise" );
	delayed		= AddIcarusLoopFixtureBlock( bytes, delayed, ID_BLOCK_END, 0 );
	for ( int mode = 0; mode < 3; ++mode ) {
		char			   failure[ 512 ];
		uint64_t		   work	 = 100000;
		icarusRunFixture_t child = { };
		testFile_t		   file;
		Check( view.Open( bytes, delayed, bspSettings_t( ), mode != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "press", &file, result, failure, work,
											  LoadIcarusRunFixture, &child, NULL, NULL, false, false, mode == 2 ),
			   "Delayed receiver task join rejected" );
		file.bytes.Append( 0 );
		const char *dispatch =
			strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ), "if ( !icarus_press_task_" );
		const char *token = dispatch ? strstr( dispatch, "owner.setKey( \"script_move_task\", \"press_" ) : NULL;
		const char *pause = token ? strstr( token, "sys.jkxWaitMS( 25." ) : NULL;
		const char *join  = pause ? strstr( pause, "owner.getKey( \"script_move_task\" ) == \"press_" ) : NULL;
		Check( join && !IcarusBodyContains( join, "if ( !icarus_press_task_" ),
			   "Named join reissued MOVE or lost receiver token" );
	}
	PutInt( bytes + motionOffset, ID_ROTATE );
	PutFloat( bytes + angleType, float( TYPE_ANGLES ) );
	testFile_t turn;
	Check( view.Open( bytes, delayed, bspSettings_t( ), true ) && WriteIcarusScript( view, "turn", &turn, result ),
		   "Detached ROTATE rejected" );
	turn.bytes.Append( 0 );
	const char *turnScript = reinterpret_cast<const char *>( turn.bytes.Ptr( ) );
	Check( strstr( turnScript, "owner.setKey( \"script_rotate_task\"" ) &&
			   strstr( turnScript, "owner.getKey( \"script_rotate_task\"" ) &&
			   !strstr( turnScript, "owner.setKey( \"script_move_task\", \"turn_" ),
		   "Turn joined the translation channel" );
	bytes[ receiver ] = 'x';
	testFile_t different;
	Check( view.Open( bytes, delayed, bspSettings_t( ), true ) &&
			   WriteIcarusScript( view, "press", &different, result ),
		   "A different receiver could not resolve its own task" );
	different.bytes.Append( 0 );
	char header[ 96 ];
	idStr::snPrintf( header, sizeof( header ), "void icarus_press_affect_%d( entity owner ) {", secondAffect );
	const char *body	= strstr( reinterpret_cast<const char *>( different.bytes.Ptr( ) ), header );
	const char *end		= body ? strstr( body, "\n}" ) : NULL;
	const char *dynamic = body ? strstr( body, "if ( !owner.jkxCallTask( \"raise\", 0 ) )" ) : NULL;
	const char *wait	= dynamic ? strstr( dynamic, "jkxIcarusJoinGroup( owner, \"raise\" )" ) : NULL;
	const char *local	= body ? strstr( body, "icarus_press_task_" ) : NULL;
	Check( end && wait && wait < end && ( !local || local > end ), "task leaked to another receiver" );
}

static void TestIcarusPresentationInsert( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "jan" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
	const int set			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	const int field			   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "SET_VIEWTARGET" );
	offset					   = AddCameraFixtureText( bytes, offset, "kyle" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "insert", &output, result ),
		   "ICARUS presentation INSERT failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxInsertAffect( \"jan\", \"icarus_insert_affect_8\"" ) != NULL &&
			   strstr( script, "owner.jkxViewTarget( \"kyle\" )" ) != NULL,
		   "ICARUS presentation INSERT lost the actor or action" );
	testFile_t academy;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "insert", &academy, result ),
		   "Academy INSERT failed to translate" );
	academy.bytes.Append( 0 );
	const char *qualified = reinterpret_cast<const char *>( academy.bytes.Ptr( ) );
	Check( strstr( qualified, "namespace jk3 {" ) != NULL &&
			   strstr( qualified, "jk3::icarus_insert_affect_8" ) != NULL &&
			   strstr( qualified, "owner.jkxViewTarget( \"kyle\" )" ) != NULL,
		   "Academy callback lost namespace or shared target" );
	bytes[ field + 8 + 4 ] = 'X';
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "insert", &invalid, result ) &&
			   result.opcode == 26 && result.offset == set,
		   "ICARUS INSERT failed to diagnose the unsupported SET field" );
}

static void TestIcarusPresentationCounterInsert( ) {
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 38, 5 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset + 12, 6.0f );
	offset = AddCameraFixtureText( bytes, offset, "counter" );
	PutInt( bytes + offset, 17 );
	PutInt( bytes + offset + 4, 4 );
	offset			 = AddIcarusLoopFixtureNumber( bytes, offset + 12, 0.0f );
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
	offset			 = AddCameraFixtureText( bytes, offset, "kyle" );
	offset			 = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
	const int set	 = offset;
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset			 = AddCameraFixtureText( bytes, offset, "counter" );
	const int value	 = offset;
	offset			 = AddCameraFixtureText( bytes, offset, "+1" );
	offset			 = AddIcarusRunFixtureText( bytes, offset, 41, "cue" );
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 20, 2 );
	offset			 = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
	offset			 = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset			 = AddIcarusRunFixtureText( bytes, offset, 42, "cue" );
	offset			 = AddIcarusRunFixtureText( bytes, offset, 23, "cue" );
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset			 = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );

	icarusView_t		 view;
	icarusTranslation_t	 result;
	icarusVoiceFixture_t voice = { ICARUS_SOUND_DEFAULT, 0, false };
	testFile_t			 output;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "count_voice", &output, result, TestIcarusVoiceSample, &voice ) &&
			   voice.calls == 1,
		   "ICARUS conditional counter and voice INSERT did not translate" );
	output.bytes.Append( 0 );
	const char *script	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *counter = strstr( script, "owner.jkxTextVar( \"counter\", 3, \"+1\" )" );
	Check( counter != NULL && strstr( counter, "icarus_count_voice_task_" ) != NULL &&
			   strstr( script, "owner.jkxTestFloatVar( \"counter\", 17, 0 )" ) != NULL &&
			   strstr( script, "owner.jkxInsertAffect( \"kyle\"" ) != NULL,
		   "ICARUS INSERT lost the condition, counter mutation, or joined cue" );

	// A declared string can accept arbitrary text. Corrupt the operand
	// itself so the failure is independent of the runtime variable type.
	bytes[ value + 8 ] = '"';
	Check( view.Open( bytes, offset ) &&
			   !WriteIcarusScript( view, "count_voice", NULL, result, TestIcarusVoiceSample, &voice ) &&
			   result.opcode == 26 && result.offset == set,
		   "ICARUS presentation INSERT accepted a malformed SET operand" );
}

static void TestIcarusPresentationTailInsert( ) {
	unsigned char	  bytes[ 768 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int				  offset	   = 8;
	const char *const actors[]	   = { "guard_first", "guard_second" };
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
		offset = AddCameraFixtureText( bytes, offset, actors[ i ] );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
		offset = AddIcarusRunFixtureText( bytes, offset, 41, "line" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 20, 2 );
		offset = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
		offset = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		offset = AddIcarusRunFixtureText( bytes, offset, 42, "line" );
		offset = AddIcarusRunFixtureText( bytes, offset, 23, "line" );
	}
	const int parentEnd = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset				= AddIcarusLoopFixtureBlock( bytes, parentEnd, 25, 0 );
	icarusView_t		 view;
	icarusTranslation_t	 result;
	icarusVoiceFixture_t voice = { ICARUS_SOUND_DEFAULT, 0, false };
	testFile_t			 output;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "conversation", &output, result, TestIcarusVoiceSample, &voice ) &&
			   voice.calls == 2,
		   "ICARUS tail-nested voice INSERT did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *parent = strstr( script, "void icarus_conversation_affect_8(" );
	const char *task   = parent != NULL ? strstr( parent, "icarus_conversation_task_" ) : NULL;
	Check( task != NULL && strstr( task, "owner.jkxInsertAffect( \"guard_second\"" ) != NULL &&
			   strstr( script, "owner.jkxInsertAffect( \"guard_first\"" ) != NULL,
		   "ICARUS nested conversation lost the joined first line or its receiver handoff" );

	offset = AddIcarusRunFixtureText( bytes, parentEnd, 29, "parent continues" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	testFile_t continued;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "conversation", &continued, result, TestIcarusVoiceSample, &voice ),
		   "ICARUS rejected parent work after a nested INSERT" );
	continued.bytes.Append( 0 );
	const char *nested =
		strstr( reinterpret_cast<const char *>( continued.bytes.Ptr( ) ), "owner.jkxInsertAffect( \"guard_second\"" );
	Check( nested && strstr( nested, "sys.println( \"parent continues\" )" ),
		   "ICARUS lost the parent continuation after INSERT" );
}

static void TestIcarusWalkwaySafetyInsert( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	const int	  receiver	   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "kyle" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_INVINCIBLE" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	const int lockSet		   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_PLAYER_LOCKED" );
	const int value			   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "walkway", &output, result ),
		   "ICARUS walkway Kyle safety INSERT did not translate" );
	output.bytes.Append( 0 );
	const char *script	   = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *protection = strstr( script, "owner.jkxSetScriptActorValue( \"SET_INVINCIBLE\", 1 )" );
	const char *lock	   = strstr( script, "$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", 1 )" );
	Check( strstr( script, "owner.jkxInsertAffect( \"kyle\", \"icarus_walkway_affect_8\"" ) != NULL &&
			   protection != NULL && lock != NULL && protection < lock,
		   "ICARUS walkway safety lost insertion or changed safety-command order" );
	memcpy( bytes + receiver + 8, "test", 4 );
	testFile_t otherReceiver;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "walkway", &otherReceiver, result ),
		   "ICARUS safety INSERT rejected another receiver" );
	otherReceiver.bytes.Append( 0 );
	script = reinterpret_cast<const char *>( otherReceiver.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxInsertAffect( \"test\", \"icarus_walkway_affect_8\"" ) &&
			   strstr( script, "owner.jkxSetScriptActorValue( \"SET_INVINCIBLE\", 1 )" ) &&
			   strstr( script, "$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", 1 )" ),
		   "ICARUS changed the safety receiver or redirected the global player lock" );
	memcpy( bytes + receiver + 8, "kyle", 4 );
	// Non-true strings unlock the player. A float is not a string operand.
	offset = AddIcarusLoopFixtureNumber( bytes, value, 1.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	testFile_t wrongValue;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "walkway", &wrongValue, result ) &&
			   result.offset == lockSet && result.opcode == 26,
		   "ICARUS walkway safety INSERT accepted the wrong operand" );
}

static void TestAcademyInsertedNavigation( ) {
	unsigned char bytes[ 640 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = 8;
	for ( int i = 0; i < 3; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
		offset = AddCameraFixtureText( bytes, offset, i == 1 ? "speaker" : "npc_Companion" );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, i < 2 ? 56.0f : 55.0f );
		if ( i == 0 ) {
			offset = AddIcarusRunFixtureText( bytes, offset, 41, "go" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
			offset = AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
			offset = AddCameraFixtureText( bytes, offset, "door" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
			offset = AddIcarusRunFixtureText( bytes, offset, 42, "go" );
		}
	}
	const int wait = offset;
	offset		   = AddIcarusRunFixtureText( bytes, offset, 23, "go" );
	for ( int i = 0; i < 3; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScript( view, "insertnav", &output, result ),
		   "Academy nested receiver could not join prior movement" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *start  = strstr( script, "owner.jkxStartNavGoal( \"door\" )" );
	Check( start && !strstr( start + 1, "owner.jkxStartNavGoal( \"door\" )" ) &&
			   strstr( script, "jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" ), 0, "
							   "\"navtask_insertnav_" ) &&
			   strstr( script, "owner.jkxInsertAffect( \"npc_Companion\"" ),
		   "INSERT must reuse its receiver's active goal" );
	AddIcarusRunFixtureText( bytes, wait, 23, "no" );
	testFile_t unrelated;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScript( view, "badwait", &unrelated, result ),
		   "Nested receiver could not wait for an external group" );
	unrelated.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( unrelated.bytes.Ptr( ) ), "jkxIcarusJoinGroup( owner, \"no\" )" ),
		   "Nested WAIT claimed an unrelated navigation task" );
}

static void TestIcarusActorStats( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_AGGRESSION" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 4 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_UNDYING" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_NO_KNOCKBACK" );
	offset					   = AddCameraFixtureText( bytes, offset, "false" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_NO_FALLTODEATH" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "stats", &output, result ),
		   "ICARUS actor statistics" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxSetActor( \"SET_AGGRESSION\", 4 )" ) &&
			   strstr( script, "owner.jkxSetActor( \"SET_UNDYING\", 1 )" ) &&
			   strstr( script, "owner.jkxSetScriptActorValue( \"SET_NO_KNOCKBACK\", 0 )" ) &&
			   strstr( script, "owner.jkxSetActor( \"SET_NO_FALLTODEATH\", 1 )" ),
		   "ICARUS actor stat values" );
}

static void TestIcarusAngles( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ANGLES" );
	const int			end	   = AddCameraFixtureText( bytes, offset, "0 21 0" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, end ) && WriteIcarusScript( view, "facing", &output, result ), "ICARUS player facing" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "jkxIcarusSetAngles( owner, '0.000000 21.000000 0.000000'" ) != NULL,
		   "ICARUS orientation order" );
	const int  invalid = AddCameraFixtureText( bytes, offset, "0 21 0 x" );
	testFile_t rejected;
	Check( view.Open( bytes, invalid ) && !WriteIcarusScript( view, "bad_facing", &rejected, result ),
		   "ICARUS malformed facing accepted" );
}

static void TestIcarusLiteralOrigin( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ORIGIN" );
	offset					   = AddCameraFixtureText( bytes, offset, "-4900 21 24" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "position", &output, result ),
		   "literal Academy position" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "owner.jkxSetScriptOrigin( '-4900.000000 21.000000 24.000000' )" ),
		   "literal coordinates must reach receiver unchanged" );
	offset = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_SABER_ORIGIN" );
	offset = AddCameraFixtureText( bytes, offset, "1 2 3" );
	testFile_t drop;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "hilt", &drop, result ),
		   "literal Academy saber origin" );
	drop.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( drop.bytes.Ptr( ) ),
				   "owner.jkxSetSaberOrigin( '1.000000 2.000000 3.000000' )" ),
		   "saber pivot must not move its owner" );
}

static void TestIcarusTeleport( ) {
	for ( int academy = 0; academy <= 1; ++academy ) {
		unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
		offset					   = AddCameraFixtureText( bytes, offset, "SET_TELEPORT_DEST" );
		offset					   = AddCameraFixtureText( bytes, offset, "-4900 21 24" );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "teleport", &output, result ),
			   "deferred script placement" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( strstr( script, "jkxIcarusTeleport( owner, '-4900.000000 21.000000 24.000000' )" ) &&
				   !strstr( script, "float jkxIcarusTeleport(" ),
			   "MoveOwner must use the shared teleport retry" );
	}
}

static void TestIcarusTaggedOrigin( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 4 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ORIGIN" );
	PutInt( bytes + offset, 49 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 49.0f );
	offset			   = AddCameraFixtureText( bytes, offset + 12, "jan_in_trouble" );
	const int selector = offset;
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "tagged_origin", &output, result ),
		   "ICARUS tagged actor placement failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "jkxIcarusSetTaggedOrigin( owner, \"jan_in_trouble\" )" ) != NULL &&
			   !strstr( script, "float jkxIcarusSetTaggedOrigin(" ),
		   "tagged actor placement must call the startup helper without redefining it" );
	PutFloat( bytes + selector + 8, 55.0f );
	testFile_t rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "tagged_origin", &rejected, result ) &&
			   result.offset == 8 && result.opcode == 26,
		   "tagged actor placement accepted a non-position selector" );
	offset = AddCameraFixtureText( bytes, 17, "SET_SABER_ORIGIN" );
	PutInt( bytes + offset, 49 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 49.0f );
	offset = AddCameraFixtureText( bytes, offset + 12, "saber_pos" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
	testFile_t blade;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "blade", &blade, result ),
		   "Academy saber tag translation" );
	blade.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( blade.bytes.Ptr( ) ),
				   "jkxIcarusSetTaggedSaberOrigin( owner, \"saber_pos\" )" ) != NULL,
		   "tag placement should move the blade instead of the actor" );
}

static void TestIcarusMissionFailure( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 23, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
	const int failureOffset	   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_MISSIONFAILED" );
	const int reason		   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "MISSIONFAILED_JAN" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "jan_death", &output, result ),
		   "ICARUS Jan mission failure failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *wait   = strstr( script, "sys.jkxWaitMS( 2000.000000000 )" );
	Check( wait != NULL && strstr( wait, "owner.jkxObjective( \"MISSIONFAILED_JAN\", 3 )" ) != NULL,
		   "ICARUS Jan mission failure lost its authored delay or reason" );
	bytes[ reason + 8 ] = 'X';
	testFile_t rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "jan_death", &rejected, result ) &&
			   result.offset == failureOffset && result.opcode == 26,
		   "ICARUS mission failure accepted an unknown reason" );
	for ( int index = 0; index < OUTCAST_FAILURE_COUNT; ++index ) {
		testFile_t named;
		offset = AddCameraFixtureText( bytes, reason, CampaignFailureKey( index ) );
		Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "failed", &named, result ),
			   "Outcast failure key rejected" );
	}
#include "X6FailureTest.inl"
	for ( int academy = 0; academy <= 1; ++academy ) {
		int start = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
		start	  = AddCameraFixtureText( bytes, start, "SET_MISSIONSTATUSTEXT" );
		offset	  = AddCameraFixtureText( bytes, start, "STAT_WATCHYOURSTEP" );
		testFile_t status;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "status", &status, result ),
			   "Campaign status assignment rejected" );
		status.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( status.bytes.Ptr( ) ),
					   "owner.jkxObjective( \"MISSIONFAILED_EMPLACEDGUNS\", 7 )" ),
			   "Status ordinal must select future text without issuing failure" );
		offset = AddCameraFixtureText( bytes, start, "STAT_BAD" );
		testFile_t invalid;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   !WriteIcarusScript( view, "status", &invalid, result ) && result.offset == 8,
			   "Invalid status accepted" );
	}
}

static void TestIcarusKill( ) {
	unsigned char bytes[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 33, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "jan" );
	const int enemyOffset	   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 33, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "enemy" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "kill", &output, result ),
		   "ICARUS KILL failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	char		enemyCall[ 96 ];
	idStr::snPrintf( enemyCall, sizeof( enemyCall ), "owner.jkxKill( \"enemy\", \"kill:%d\" )", enemyOffset );
	Check( strstr( script, "owner.jkxKill( \"jan\", \"kill:8\" )" ) != NULL && strstr( script, enemyCall ) != NULL,
		   "ICARUS KILL lost the source target or instruction location" );
}

static void TestIcarusClearAnimationHold( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ANIM_HOLDTIME_BOTH" );
	const int operand		   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "clear_hold", &output, result ),
		   "ICARUS animation hold reset failed to translate" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "owner.jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 0 )" ) != NULL,
		   "ICARUS animation hold reset did not dispatch the actor event" );
	PutFloat( bytes + operand + 8, -2.0f );
	testFile_t rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "clear_hold", &rejected, result ) &&
			   result.offset == 8 && result.opcode == 26,
		   "ICARUS animation hold reset accepted a negative duration" );
	for ( int academy = 0; academy < 2; ++academy ) {
		offset = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_ANIM_LOWER" );
		offset = AddCameraFixtureText( bytes, offset, "BOTH_WALK1" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_ANIM_HOLDTIME_LOWER" );
		offset = AddCameraFixtureText( bytes, offset, "350" );
		testFile_t lower;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "lower_hold", &lower, result ),
			   "ICARUS lower hold failed to translate" );
		lower.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( lower.bytes.Ptr( ) ),
					   "owner.jkxPlayLowerAnim( \"BOTH_WALK1\" ) || !owner.jkxSetActor( \"SET_ANIM_HOLDTIME_LOWER\", "
					   "350 )" ) != NULL,
			   "ICARUS lower hold changed channel or duration" );
	}
}

static void TestIcarusCombatPointCondition( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_USE_CP_NEAREST" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	const int condition		   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 38, 5 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	const int type		 = offset + 20;
	offset				 = AddIcarusLoopFixtureNumber( bytes, offset + 12, 6.0f );
	offset				 = AddCameraFixtureText( bytes, offset, "SET_USE_CP_NEAREST" );
	const int comparison = offset;
	PutInt( bytes + offset, 17 );
	PutInt( bytes + offset + 4, 4 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset + 12, 1.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	for ( int i = 0; i < 4; ++i ) {
		PutInt( bytes + comparison, 15 + i );
		testFile_t output;
		Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "combat_point_query", &output, result ),
			   "typed combat-point policy GET failed to translate" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		char		expression[ 96 ];
		snprintf( expression, sizeof( expression ), "owner.jkxTestFloatVar( \"SET_USE_CP_NEAREST\", %d, 1 )", 15 + i );
		Check( strstr( script, "owner.jkxSetActor( \"SET_USE_CP_NEAREST\", 1 )" ) != NULL &&
				   strstr( script, expression ) != NULL && strstr( script, "cover_nearest" ) == NULL,
			   "combat-point GET must preserve the NPC-only SCF mask and failed reads" );
		testFile_t repeat;
		Check( WriteIcarusScript( view, "combat_point_query", &repeat, result ) &&
				   repeat.bytes.Num( ) + 1 == output.bytes.Num( ) &&
				   memcmp( repeat.bytes.Ptr( ), output.bytes.Ptr( ), repeat.bytes.Num( ) ) == 0,
			   "actor policy condition translation changed between identical inputs" );
	}
	PutFloat( bytes + type, 4.0f );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "combat_point_query", &invalid, result ) &&
			   result.opcode == 38 && result.offset == condition,
		   "actor Boolean policy accepted an unsupported string GET" );
}

static void TestIcarusAnimationCondition( ) {
	for ( int reversed = 0; reversed < 2; ++reversed ) {
		unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 38, 5 );
		int			  comparison   = offset;
		if ( reversed ) {
			offset	   = AddCameraFixtureText( bytes, offset, "both_Stand1TO2" );
			comparison = offset;
			offset += 12;
		}
		PutInt( bytes + offset, 36 );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, 36.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset + 12, 4.0f );
		offset = AddCameraFixtureText( bytes, offset, "set_anim_BOTH" );
		if ( !reversed ) {
			comparison = offset;
			offset	   = AddCameraFixtureText( bytes, offset + 12, "both_Stand1TO2" );
		}
		PutInt( bytes + comparison + 4, 4 );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		for ( int academy = 0; academy < 2; ++academy ) {
			icarusView_t		view;
			icarusTranslation_t result;
			for ( int equal = 0; equal < 2; ++equal ) {
				PutInt( bytes + comparison, equal ? 17 : 18 );
				testFile_t output;
				Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
						   WriteIcarusScript( view, "query_animation", &output, result ),
					   "ICARUS animation equality failed to translate" );
				output.bytes.Append( 0 );
				const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
				Check( strstr( script, equal ? "owner.jkxMatchAnimBoth( \"both_Stand1TO2\" ) == 1"
											 : "owner.jkxMatchAnimBoth( \"both_Stand1TO2\" ) == 0" ),
					   "Animation comparison lost its literal or accepted a failed query" );
			}
			PutInt( bytes + comparison, 15 );
			testFile_t invalid;
			Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
					   !WriteIcarusScript( view, "query_animation", &invalid, result ) && result.opcode == 38,
				   "Animation ordering accepted" );
		}
	}
}

static void TestIcarusLocationCondition( ) {
	Check( jkx::MatchLocation( NULL, "here" ) == -1 && jkx::MatchLocation( "", "here" ) == -1 &&
			   jkx::MatchLocation( "HERE", "here" ) == 1 && jkx::MatchLocation( "here", "there" ) == 0,
		   "location GET must distinguish failure from case-insensitive mismatch" );
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 38, 5 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset				 = AddIcarusLoopFixtureNumber( bytes, offset + 12, 4.0f );
	offset				 = AddCameraFixtureText( bytes, offset, "SET_LOCATION" );
	const int comparison = offset;
	PutInt( bytes + offset, 17 );
	PutInt( bytes + offset + 4, 4 );
	offset = AddCameraFixtureText( bytes, offset + 12, "bottom_ele" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "location", &output, result ),
		   "ICARUS location equality failed to translate" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "owner.jkxMatchLocation( \"bottom_ele\" ) == 1" ) != NULL,
		   "ICARUS location equality lost the source label" );
	PutInt( bytes + comparison, 18 );
	for ( int i = 0; i < 2; ++i ) {
		testFile_t different;
		Check( view.Open( bytes, offset, bspSettings_t( ), i != 0 ) &&
				   WriteIcarusScript( view, "outside", &different, result ),
			   "ICARUS location inequality failed to translate" );
		different.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( different.bytes.Ptr( ) ),
					   "owner.jkxMatchLocation( \"bottom_ele\" ) == 0" ),
			   "ICARUS location inequality must exclude failed queries" );
	}
	PutInt( bytes + comparison, 15 );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "location", &invalid, result ) &&
			   result.opcode == 38,
		   "ICARUS location ordering was accepted" );
}

static void TestIcarusMusicState( ) {
	unsigned char	  bytes[ 1024 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *const policies[]	= { "DM_AUTO", "DM_EXPLORE", "DM_ACTION", "DM_SILENCE", "DM_BOSS", "DM_DEATH" };
	int				  offset		= 8;
	int				  lastPolicy	= 0;
	for ( int i = 0; i < int( sizeof( policies ) / sizeof( policies[ 0 ] ) ); ++i ) {
		offset	   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset	   = AddCameraFixtureText( bytes, offset, "SET_MUSIC_STATE" );
		lastPolicy = offset;
		offset	   = AddCameraFixtureText( bytes, offset, policies[ i ] );
	}
	const int beginCondition = offset;
	offset					 = AddIcarusLoopFixtureBlock( bytes, offset, 38, 5 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset				 = AddIcarusLoopFixtureNumber( bytes, offset + 12, 4.0f );
	offset				 = AddCameraFixtureText( bytes, offset, "SET_MUSIC_STATE" );
	const int comparison = offset;
	PutInt( bytes + offset, 18 );
	PutInt( bytes + offset + 4, 4 );
	offset = AddCameraFixtureText( bytes, offset + 12, "dm_action" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "music_state", &output, result ),
		   "ICARUS score policies and typed string GET failed" );
	output.bytes.Append( 0 );
	const char *translated = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	for ( int i = 0; i < int( sizeof( policies ) / sizeof( policies[ 0 ] ) ); ++i ) {
		char field[ 96 ];
		snprintf( field, sizeof( field ), ".setKey( \"music_request\", \"%s\" )", policies[ i ] );
		Check( strstr( translated, field ) != NULL, "ICARUS score lost a native policy" );
	}
	Check( strstr( translated, "jkxIcarusMusicState( jkxMusic" ) != NULL &&
			   strstr( translated, "!= \"DM_ACTION\"" ) != NULL &&
			   strstr( translated, "JKX_MUSIC_CONTROLLER_MISSING" ) != NULL,
		   "ICARUS score GET lost canonical comparison or controller check" );
	PutInt( bytes + comparison, 15 );
	testFile_t ordered;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "music_state", &ordered, result ) &&
			   result.opcode == 38 && result.offset == beginCondition,
		   "ICARUS score GET accepted numeric ordering" );
	PutInt( bytes + comparison, 18 );
	memcpy( bytes + lastPolicy + 8, "DM_FAIL!", 8 );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "music_state", &invalid, result ) &&
			   result.opcode == 26,
		   "ICARUS score SET accepted an unknown policy" );
}

static void TestIcarusFace( ) {
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char	 *fields[]	   = { "SET_FACEEYESCLOSED", "SET_FACEEYESOPENED", "SET_FACEAUX",	"SET_FACEBLINK",
								   "SET_FACEBLINKFROWN", "SET_FACEFROWN",	   "SET_FACENORMAL" };
	int			  offset	   = 8;
	for ( int i = 0; i < 7; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
		if ( i < 2 ) {
			offset = AddCameraFixtureText( bytes, offset, i ? "DEFAULT" : "NULL" );
		} else {
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 2.5f );
		}
	}
	for ( int title = 0; title < 2; ++title ) {
		icarusView_t		view;
		icarusTranslation_t result = { };
		testFile_t			output;
		const bool			translated = view.Open( bytes, offset, bspSettings_t( ), title != 0 ) &&
										 WriteIcarusScript( view, "face", &output, result ) && result.instructions == 7;
		if ( !translated ) {
			fprintf( stderr, "JK%d face offset %d opcode %u count %d error %d\n", title + 2, result.offset,
					 result.opcode, result.instructions, int( view.Error( ) ) );
		}
		Check( translated, "ICARUS face requests did not translate for both SP titles" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( strstr( script, "owner.jkxSetActor( \"SET_FACEEYESCLOSED\", 0 )" ) &&
				   strstr( script, "owner.jkxSetActor( \"SET_FACEEYESOPENED\", 0 )" ) &&
				   strstr( script, "owner.jkxSetActor( \"SET_FACENORMAL\", 2.5 )" ),
			   "ICARUS face sentinels or fractional seconds changed" );
	}
}

static void TestIcarusSourceParmSets( ) {
	unsigned char	  bytes[ 384 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int				  offset	   = 8;
	const char *const fields[]	   = { "dangerset", "SET_Z_OFFSET", "SET_AIM" };
	int				  parameter	   = 0;
	for ( int i = 0; i < 3; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 4 );
		offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
		PutInt( bytes + offset, 36 );
		PutInt( bytes + offset + 4, 4 );
		PutFloat( bytes + offset + 8, 36.0f );
		offset += 12;
		offset	  = AddIcarusLoopFixtureNumber( bytes, offset, 6.0f );
		parameter = offset + 8;
		offset	  = AddCameraFixtureText( bytes, offset, i == 1 ? "SET_PARM3" : "SET_PARM1" );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_ALT_FIRE" );
	offset = AddCameraFixtureText( bytes, offset, "true" );
	icarusView_t		view;
	icarusTranslation_t result = { };
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "source_parms", &output, result ),
		   "retail scalar parameter GET failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.getKey( \"source_parm3\" )" ) != NULL &&
			   strstr( script, "owner.jkxTextVar( \"dangerset\", 4, \"SET_PARM1\" )" ) != NULL &&
			   strstr( script, "owner.jkxSetMoverZOffset(" ) != NULL &&
			   strstr( script, "owner.jkxSetScriptField( \"VALUE:F:SET_AIM\", \"SET_PARM1\" )" ) != NULL &&
			   !strstr( script, "owner.jkxSetActor( \"SET_AIM\"" ) &&
			   strstr( script, "owner.jkxSetActor( \"SET_ALT_FIRE\", 1 )" ) != NULL,
		   "source parameter GET lost owner binding or set operation" );
	bytes[ parameter + 8 ] = '0';
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "source_parms", &invalid, result ) &&
			   result.opcode == 26,
		   "unbound scalar parameter slot was silently accepted" );
}

static void TestIcarusSourceParmWait( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 23, 3 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset += 12;
	const int type = offset + 8;
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 6.0f );
	const int name = offset + 8;
	offset		   = AddCameraFixtureText( bytes, offset, "SET_PARM16" );
	icarusView_t		view;
	icarusTranslation_t result = { };
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "wait_parm", &output, result ),
		   "literal FLOAT parameter WAIT failed to translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( !strstr( script, "scriptEvent " ) &&
			   strstr( script, "if ( !owner.jkxWaitForParm( 16 ) ) { return; }" ) != NULL &&
			   strstr( script, "sys.wait( jkxWait" ) == NULL,
		   "parameter WAIT needs the live slot, failure handling and native polling" );
	bytes[ name + 9 ] = '7';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "wait_parm", NULL, result ) && result.offset == 8,
		   "out-of-range WAIT parameter slot was accepted" );
	bytes[ name + 9 ] = '6';
	PutFloat( bytes + type, 4.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "wait_parm", NULL, result ) && result.offset == 8,
		   "non-FLOAT WAIT parameter was accepted" );
	PutInt( bytes + 8, 30 );
	for ( int academy = 0; academy < 2; ++academy ) {
		testFile_t use;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "use_parm", &use, result ),
			   "GET STRING parameter USE rejected" );
		use.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( use.bytes.Ptr( ) ),
					   "owner.useNamedTarget( owner.getKey( \"source_parm16\" ), \"use_parm:8\" )" ) != NULL,
			   "USE lost its live receiver or source" );
	}
	PutInt( bytes + 8, ravenIcarus::ID_REMOVE );
	testFile_t remove;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScript( view, "remove_parm", &remove, result ),
		   "Academy GET STRING parameter REMOVE rejected" );
	remove.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( remove.bytes.Ptr( ) ),
				   "owner.removeNamedTarget( owner.getKey( \"source_parm16\" ), \"remove_parm:8\" )" ) != NULL,
		   "REMOVE lost the live parameter lookup" );
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "remove_parm", NULL, result ),
		   "Outcast GET STRING parameter REMOVE rejected" );
	PutInt( bytes + 8, ravenIcarus::ID_USE );
	bytes[ name + 9 ] = '7';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "use_parm", NULL, result ),
		   "out-of-range USE parameter accepted" );
	bytes[ name + 9 ] = '6';
	PutFloat( bytes + type, 6.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "use_parm", NULL, result ),
		   "non-STRING USE parameter accepted" );
}

static void TestIcarusNamedParameterNavGoal( char slot ) {
	unsigned char bytes[ 320 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 41, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "go1" );
	const int movementOffset   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 4 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset += 12;
	const int typeOffset = offset + 8;
	offset				 = AddIcarusLoopFixtureNumber( bytes, offset, 4.0f );
	char parameter[]	  = "SET_PARM1";
	parameter[ 8 ]		  = slot;
	offset				  = AddCameraFixtureText( bytes, offset, parameter );
	const int movementEnd = offset;
	offset				  = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset				 = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
	offset				 = AddCameraFixtureText( bytes, offset, "go1" );
	offset				 = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset				 = AddIcarusLoopFixtureNumber( bytes, offset, 750.0f );
	offset				 = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset				 = AddCameraFixtureText( bytes, offset, "go1" );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "named_parm_nav", &output, translation ),
		   "named GET(STRING, SET_PARM1) movement did not translate" );
	output.bytes.Append( 0 );
	const char *script	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	char		keyRead[ 48 ];
	idStr::snPrintf( keyRead, sizeof( keyRead ), "owner.getKey( \"source_parm%c\" )", slot );
	const char *capture = strstr( script, keyRead );
	const char *start	= strstr( script, "owner.jkxStartNavGoal( owner.getKey( \"source_parm" );
	const char *call	= strstr( script, "icarus_named_parm_nav_task_8( owner, 0 )" );
	const char *delay	= strstr( script, "sys.jkxWaitMS( 750.000000000 );" );
	const char *join	= strstr(
		script, "jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" ), 0, \"navtask_named_parm_nav_8\" )" );
	Check( capture && start && call && delay && join && start < capture && capture < call && call < delay &&
			   delay < join && strstr( capture + 1, keyRead ) == NULL &&
			   strstr( start, "owner.setKey( \"navtask_named_parm_nav_8\", owner.getKey( \"navgoal_serial\" )" ) &&
			   !strstr( start + 1, "owner.jkxStartNavGoal(" ) &&
			   !IcarusBodyContains( call + 1, "icarus_named_parm_nav_task_8( owner," ),
		   "named movement must resolve once at DO, preserve the intervening delay and join the same movement" );

	unsigned char direct[ 128 ];
	memcpy( direct, bytes, 8 );
	memcpy( direct + 8, bytes + movementOffset, movementEnd - movementOffset );
	testFile_t directOutput;
	Check( view.Open( direct, 8 + movementEnd - movementOffset ) &&
			   WriteIcarusScript( view, "direct_parm_nav", &directOutput, translation ),
		   "synchronous string NAVGOAL did not translate" );
	directOutput.bytes.Append( 0 );
	const char *directScript = reinterpret_cast<const char *>( directOutput.bytes.Ptr( ) );
	Check( strstr( directScript, keyRead ) != NULL &&
			   strstr( directScript, "jkxIcarusWaitForNavGoal( owner, jkxNavGoal8 )" ) != NULL,
		   "synchronous NAVGOAL did not use the selected slot and wait for arrival" );

	bytes[ movementEnd - 2 ] = '0';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "named_parm_nav", NULL, translation ) &&
			   translation.offset == movementOffset && translation.opcode == 26,
		   "named NAVGOAL accepted an out-of-range parameter slot" );
	bytes[ movementEnd - 2 ] = slot;
	PutFloat( bytes + typeOffset, 6.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "named_parm_nav", NULL, translation ) &&
			   translation.offset == movementOffset && translation.opcode == 26,
		   "named NAVGOAL with an unsupported parameter type did not report its source instruction" );
}

static void TestIcarusCameraShake( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 35, 3 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 64.0f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 3.0f );
	const int duration		   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 400.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 29, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "door_corner_after_shake" );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "shakey", &output, translation ) &&
			   translation.instructions == 2,
		   "ICARUS rejected the authored door-corner camera shake" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *shake  = strstr( script, "sys.jkxCameraShake( 3.000, 400 )" );
	const char *after  = strstr( script, "sys.println( \"door_corner_after_shake\" )" );
	Check( shake != NULL && after != NULL && shake < after && strstr( shake, "sys.wait" ) == NULL &&
			   strstr( shake, "sys.jkxCameraBegin(" ) == NULL && strstr( shake, "sys.firstPerson(" ) == NULL,
		   "ICARUS shake changed the duration, blocked progression or switched cameras" );

	PutFloat( bytes + duration + 8, -1.0f );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "shakey", &invalid, translation ) &&
			   translation.offset == 8 && translation.opcode == 35,
		   "ICARUS accepted a negative camera shake duration" );
}

static void TestIcarusShootDistance( ) {
	unsigned char bytes[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_SHOOTDIST" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 180.5f );
	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "distance", &output, translation ),
		   "ICARUS rejected shooting distance" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "owner.jkxSetActor( \"SET_SHOOTDIST\", 180.5 )" ) != NULL,
		   "ICARUS lost the fractional shooting distance" );
}

static void TestIcarusCinematicActorDimensions( ) {
	unsigned char bytes[ 384 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_WALKSPEED" );
	const int walkOperand	   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "40" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_RUNSPEED" );
	offset					   = AddCameraFixtureText( bytes, offset, "55" );
	const int width			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_WIDTH" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 16.0f );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "cinematic_dimensions", &output, translation ) &&
			   translation.instructions == 3,
		   "ICARUS rejected cinematic actor dimensions or string speeds" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *walk   = strstr( script, "owner.jkxSetActor( \"SET_WALKSPEED\", 40 )" );
	const char *run	   = strstr( script, "owner.jkxSetActor( \"SET_RUNSPEED\", 55 )" );
	const char *box	   = strstr( script, "owner.jkxSetActor( \"SET_WIDTH\", 16 )" );
	Check( walk != NULL && run != NULL && box != NULL && walk < run && run < box,
		   "ICARUS lost authored actor values or ordering" );
	PutFloat( bytes + offset - 4, 16.5f );
	testFile_t fractional;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "cinematic_dimensions", &fractional, translation ),
		   "ICARUS rejected fractional width before integer conversion" );
	fractional.bytes.Append( 0 );
	Check(
		strstr( reinterpret_cast<const char *>( fractional.bytes.Ptr( ) ), "owner.jkxSetActor( \"SET_WIDTH\", 16 )" ),
		"ICARUS did not truncate the actor half-width" );
	PutFloat( bytes + offset - 4, 0.5f );
	testFile_t badWidth;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "cinematic_dimensions", &badWidth, translation ) &&
			   translation.offset == width && translation.opcode == 26,
		   "ICARUS accepted a zero actor half-width" );
	PutFloat( bytes + offset - 4, 16.0f );
	bytes[ walkOperand + 9 ] = 'x';
	testFile_t badSpeed;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "cinematic_dimensions", &badSpeed, translation ) &&
			   translation.offset == 8 && translation.opcode == 26,
		   "ICARUS accepted a partially numeric actor speed" );
}

static void TestIcarusCameraFollow( ) {
	unsigned char bytes[ 320 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_CAMERA_GROUP" );
	offset					   = AddCameraFixtureText( bytes, offset, "cinematic_galak" );
	const int follow		   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 35, 4 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 68.0f );
	offset					   = AddCameraFixtureText( bytes, offset, "cinematic_galak" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 6.0f );
	const int lerp			   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 1.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 35, 4 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 68.0f );
	offset					   = AddCameraFixtureText( bytes, offset, "cinematic_galak" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_CAMERA_GROUP_Z_OFS" );
	offset					   = AddCameraFixtureText( bytes, offset, "-6" );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "follow", &output, translation ) &&
			   translation.instructions == 4,
		   "ICARUS camera follow could not translate the retail operands" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *group  = strstr( script, "sys.jkxCameraGroup( owner, \"cinematic_galak\" )" );
	const char *smooth = strstr( script, "sys.jkxCameraFollow( \"cinematic_galak\", 6.000, 1 )" );
	const char *snap   = strstr( script, "sys.jkxCameraFollow( \"cinematic_galak\", 0.000, 0 )" );
	const char *z	   = strstr( script, "sys.jkxCameraFollowOffset( -6.000 )" );
	Check( group != NULL && smooth != NULL && snap != NULL && z != NULL && group < smooth && smooth < snap && snap < z,
		   "ICARUS follow changed group ownership, speed, initial snap or Z offset" );
	PutFloat( bytes + lerp + 8, 2.0f );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "follow", &invalid, translation ) &&
			   translation.offset == follow && translation.opcode == 35,
		   "ICARUS accepted an unsupported follow lerp flag" );
}

static int AddCameraFixtureTypedFloat( unsigned char *bytes, int offset, int type, float value ) {
	PutInt( bytes + offset, type );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, value );
	return offset + 12;
}

#include "IcarusKeyTest.inl"
#include "IcarusWaveTest.inl"

static void TestIcarusInactive( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_INACTIVE" );
	const int value			   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "set_inactive" );
	offset					   = AddCameraFixtureText( bytes, offset, "FALSE" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "direct_set", &file, result ),
		   "direct SET_INACTIVE failed to translate" );
	file.bytes.Append( 0 );
	const char *output = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *off	   = strstr( output, "owner.jkxSetTriggerInactive( 1 )" );
	Check( off && strstr( off, "owner.jkxSetTriggerInactive( 0 )" ),
		   "SET_INACTIVE must address the script owner in source order" );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ),
		   "Academy arena rejected mixed-case activation booleans" );
	unsigned char root[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  end		  = AddIcarusRunFixtureText( root, 8, ravenIcarus::ID_RUN, "scenes/end" );
	end						  = AddIcarusRunFixtureText( root, end, ravenIcarus::ID_RUN, "scenes/end" );
	icarusView_t	   parent;
	icarusRunFixture_t child = { bytes, offset, 0 };
	char			   failure[ 512 ];
	uint64_t		   work = 100000;
	testFile_t		   linked;
	Check( parent.Open( root, end, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( parent, "scenes/start", "start", &linked, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ) &&
			   child.loads == 1 && linked.bytes.Num( ) > 0,
		   "Arena RUN failed to register the shared child once" );
	child.length = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_CAMERA, "campaign only" );
	testFile_t rejected;
	Check( !WriteIcarusScriptWithRuns( parent, "scenes/start", "start", &rejected, result, failure, work,
									   LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ) &&
			   !strcmp( failure, "scripts/scenes/end.ibi" ) && result.offset == offset &&
			   result.opcode == ravenIcarus::ID_CAMERA && rejected.bytes.Num( ) == 0,
		   "Arena RUN published an invalid child or lost its source location" );
	bytes[ value + 8 ] = 'x';
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !ArenaUseScript( view, result ) &&
			   result.offset == 8 && result.opcode == ravenIcarus::ID_SET,
		   "Arena incorrectly admitted malformed activation" );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "direct_set", NULL, result ),
		   "invalid SET_INACTIVE value was treated as a boolean" );
	offset = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_INACTIVE" );
	offset = AddCameraFixtureText( bytes, offset, "locked" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_INACTIVE" );
	offset = AddCameraFixtureText( bytes, offset, "UNLOCKED" );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !ArenaUseScript( view, result ),
		   "Non-door arena receiver accepted a mover team lock" );
	for ( int title = 0; title < 2; ++title ) {
		testFile_t locks;
		Check( view.Open( bytes, offset, bspSettings_t( ), title != 0 ) &&
				   WriteIcarusScript( view, "locks", &locks, result ),
			   "SET_INACTIVE door team translation" );
		locks.bytes.Append( 0 );
		const char *commands = reinterpret_cast<const char *>( locks.bytes.Ptr( ) );
		Check( strstr( commands, "owner.lock( 2 );" ) && strstr( commands, "owner.lock( 0 );" ),
			   "SET_INACTIVE lock changed ordinary activation" );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_RAILCENTERTRACKLOCKED" );
	offset = AddCameraFixtureText( bytes, offset, "route" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_RAILCENTERTRACKUNLOCKED" );
	offset = AddCameraFixtureText( bytes, offset, "route" );
	testFile_t rail;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "rail", &rail, result ),
		   "Academy rail commands failed to translate" );
	rail.bytes.Append( 0 );
	const char *commands = reinterpret_cast<const char *>( rail.bytes.Ptr( ) );
	Check( strstr( commands, "owner.jkxRailCenter( \"route\", 1 );" ) &&
			   strstr( commands, "owner.jkxRailCenter( \"route\", 0 );" ),
		   "rail lock order" );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "rail", NULL, result ),
		   "Outcast accepted Academy rail commands" );
}

#include "IcarusExpressionTest.inl"
#include "IcarusTaskTest.inl"
#include "X5SequenceTest.inl"
#include "X5WaitTest.inl"
#include "X5CameraTest.inl"

static void TestArenaBehaviorOrders( ) {
	unsigned char	  bytes[ 1024 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int				  offset		= 8;
	const char *const fields[][ 2 ] = { { "SET_DEFAULT_BSTATE", "BS_FOLLOW_LEADER" },
										{ "SET_CAPTURE", "rally" },
										{ "SET_TEMP_BSTATE", "BS_ADVANCE_FIGHT" },
										{ "SET_NAVGOAL", "post" },
										{ "SET_LEADER", "ally" },
										{ "SET_FOLLOWDIST", "250" },
										{ "SET_BEHAVIOR_STATE", "BS_JUMP" },
										{ "SET_BEHAVIOR_STATE", "BS_NOCLIP" },
										{ "SET_BEHAVIOR_STATE", "BS_ADVANCE_FIGHT" } };
	for ( const char *const( &pair )[ 2 ] : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, pair[ 0 ] );
		offset = AddCameraFixtureText( bytes, offset, pair[ 1 ] );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 100000;
	testFile_t			output;
	icarusRunFixture_t	child = { bytes, offset, 0 };
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/orders", "orders", &output, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Academy server behavior setters rejected" );
	output.bytes.Append( 0 );
	const char *text	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *advance = strstr( text, "jkxSetScriptField( \"SET_BEHAVIOR_STATE\", \"BS_ADVANCE_FIGHT\" )" );
	const char *pending = strstr( text, "advanceFightPending" );
	Check( strstr( text, "jkxSetScriptField( \"SET_DEFAULT_BSTATE\", \"BS_FOLLOW_LEADER\" )" ) &&
			   strstr( text, "jkxSetScriptField( \"SET_TEMP_BSTATE\", \"BS_ADVANCE_FIGHT\" )" ) &&
			   strstr( text, "jkxSetScriptField( \"SET_BEHAVIOR_STATE\", \"BS_JUMP\" )" ) &&
			   strstr( text, "jkxSetScriptField( \"SET_BEHAVIOR_STATE\", \"BS_NOCLIP\" )" ) &&
			   strstr( text, "setActorCaptureGoal( owner, \"rally\" )" ) &&
			   strstr( text, "SERVER_UNSUPPORTED SET_NAVGOAL" ) && strstr( text, "SERVER_UNSUPPORTED SET_LEADER" ) &&
			   strstr( text, "SERVER_UNSUPPORTED SET_FOLLOWDIST" ) &&
			   !strstr( text, "owner.jkxStartNavGoal( \"post\"" ) &&
			   !strstr( text, "owner.jkxSetActor( \"SET_FOLLOWDIST\"" ) && advance && pending && pending > advance,
		   "Server task ownership or warning-only setters diverged" );
}

static void TestIcarusNestedDoorInsert( ) {
	unsigned char bytes[ 768 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "jan" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "kyle" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
	const char *const tasks[]  = { "find_another", "wait_here" };
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusRunFixtureText( bytes, offset, 41, tasks[ i ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 20, 2 );
		offset = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
		offset = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	}
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusRunFixtureText( bytes, offset, 42, tasks[ i ] );
		offset = AddIcarusRunFixtureText( bytes, offset, 23, tasks[ i ] );
	}
	offset			   = AddIcarusRunFixtureText( bytes, offset, 34, "finish_check" );
	offset			   = AddIcarusRunFixtureText( bytes, offset, 30, "tower_door" );
	const int wave	   = offset;
	offset			   = AddIcarusRunFixtureText( bytes, offset, 30, "spawn_tower_troops1" );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
	offset			   = AddCameraFixtureText( bytes, offset, "jan" );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset			   = AddCameraFixtureText( bytes, offset, "SET_DONTSHOOT" );
	offset			   = AddCameraFixtureText( bytes, offset, "false" );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 1000.0f );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
	const int receiver = offset;
	offset			   = AddCameraFixtureText( bytes, offset, "inactive_trig" );
	offset			   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset			   = AddCameraFixtureText( bytes, offset, "SET_INACTIVE" );
	offset			   = AddCameraFixtureText( bytes, offset, "false" );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset			   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		 view;
	icarusTranslation_t	 result;
	testFile_t			 file;
	icarusVoiceFixture_t voice = { ICARUS_SOUND_DEFAULT, 0, false };
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "door_insert", &file, result, TestIcarusVoiceSample, &voice ),
		   "nested door INSERT and trigger inactive failed to translate" );
	file.bytes.Append( 0 );
	const char *output	= reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *remove	= strstr( output, "owner.removeNamedTarget( \"finish_check\"" );
	const char *door	= strstr( output, "owner.useNamedTarget( \"tower_door\"" );
	const char *spawn	= strstr( output, "owner.useNamedTarget( \"spawn_tower_troops1\"" );
	const char *jan		= strstr( output, "owner.jkxInsertAffect( \"jan\"" );
	const char *trigger = strstr( output, "owner.jkxAffect( \"inactive_trig\"" );
	Check( remove != NULL && door != NULL && spawn != NULL && jan != NULL && trigger != NULL && remove < door &&
			   door < spawn && spawn < jan && jan < trigger &&
			   strstr( output, "owner.jkxInsertAffect( \"kyle\"" ) != NULL &&
			   strstr( output, "owner.jkxSetTriggerInactive( 0 )" ) != NULL &&
			   strstr( output, "owner.jkxSetActor( \"SET_DONTSHOOT\", 0 )" ) != NULL && voice.calls == 2,
		   "nested door INSERT lost Kyle continuation order, Jan INSERT, or trigger state" );
	bytes[ receiver + 8 ] = 'x';
	testFile_t differentTrigger;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "door_insert", &differentTrigger, result, TestIcarusVoiceSample, &voice ),
		   "Door continuation rejected another trigger receiver" );
	differentTrigger.bytes.Append( 0 );
	output = reinterpret_cast<const char *>( differentTrigger.bytes.Ptr( ) );
	Check( strstr( output, "owner.jkxAffect( \"xnactive_trig\"" ) &&
			   strstr( output, "owner.jkxSetTriggerInactive( 0 )" ) &&
			   !strstr( output, "owner.jkxAffect( \"inactive_trig\"" ),
		   "Door continuation changed its trigger receiver or state" );
	bytes[ receiver + 8 ] = 'i';
	bytes[ wave + 17 ]	  = 'x';
	testFile_t differentWave;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "door_insert", &differentWave, result, TestIcarusVoiceSample, &voice ),
		   "Nested door INSERT rejected another wave target" );
	differentWave.bytes.Append( 0 );
	output = reinterpret_cast<const char *>( differentWave.bytes.Ptr( ) );
	Check( strstr( output, "owner.useNamedTarget( \"xpawn_tower_troops1\"" ) &&
			   !strstr( output, "owner.useNamedTarget( \"spawn_tower_troops1\"" ),
		   "Nested door INSERT lost the authored wave target" );
}

static void TestIcarusActorPatrol( ) {
	unsigned char bytes[ 512 ]	   = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset		   = AddIcarusLoopFixtureBlock( bytes, 8, 27, 1 );
	offset						   = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	const char *const tasks[]	   = { "nav_patrol1", "nav_patrol2" };
	const char *const parameters[] = { "SET_PARM1", "SET_PARM2" };
	for ( int leg = 0; leg < 2; ++leg ) {
		offset = AddIcarusRunFixtureText( bytes, offset, 41, tasks[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 4 );
		offset = AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 36, 36.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 4.0f );
		offset = AddCameraFixtureText( bytes, offset, parameters[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		offset = AddIcarusRunFixtureText( bytes, offset, 42, tasks[ leg ] );
		offset = AddIcarusRunFixtureText( bytes, offset, 23, tasks[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 23, 3 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 36, 36.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 6.0f );
		offset = AddCameraFixtureText( bytes, offset, "SET_PARM3" );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "patrol", NULL, result ) && result.offset == 8 &&
			   result.opcode == 27,
		   "generic ICARUS translation accepted a root infinite patrol" );
	Check( WriteIcarusActorPatrolScript( view, "patrol", &output, result ),
		   "actor patrol entry rejected two authored movement tasks" );
	output.bytes.Append( 0 );
	const char *native = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *loop   = strstr( native, "while ( !!owner && owner.getHealth() > 0 )" );
	const char *yield  = loop != NULL ? strstr( loop, "sys.waitFrame();" ) : NULL;
	const char *guard  = yield != NULL ? strstr( yield, "if ( !owner || owner.getHealth() <= 0 )" ) : NULL;
	Check( guard && strstr( native, "owner.jkxStartNavGoal( owner.getKey( \"source_parm1\" ) )" ) &&
			   strstr( guard, "icarus_patrol_task_" ) && strstr( guard, "jkxIcarusJoinNavGoal(" ) &&
			   strstr( guard, "jkxWaitForParm( 3 )" ) != NULL,
		   "actor patrol lost cooperative yield, owner lifetime, navigation, or authored delay" );
	const int extra = AddIcarusLoopFixtureBlock( bytes, offset, 31, 0 );
	Check( view.Open( bytes, extra ) && !WriteIcarusActorPatrolScript( view, "patrol", NULL, result ),
		   "actor patrol accepted trailing root instructions" );
}

static void TestIcarusThreePointPatrol( ) {
	unsigned char	  bytes[ 800 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const char *const tasks[]	   = { "nav_patrol1", "nav_patrol2", "nav_patrol3" };
	const char *const parameters[] = { "SET_PARM1", "SET_PARM2", "SET_PARM3" };
	int				  offset	   = 8;
	int				  third		   = 0;
	for ( int leg = 0; leg < 3; ++leg ) {
		if ( leg == 2 ) {
			third = offset;
		}
		offset = AddIcarusRunFixtureText( bytes, offset, 41, tasks[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 4 );
		offset = AddCameraFixtureText( bytes, offset, "SET_NAVGOAL" );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 36, 36.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 4.0f );
		offset = AddCameraFixtureText( bytes, offset, parameters[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 27, 1 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, -1.0f );
	for ( int leg = 0; leg < 3; ++leg ) {
		offset = AddIcarusRunFixtureText( bytes, offset, 42, tasks[ leg ] );
		offset = AddIcarusRunFixtureText( bytes, offset, 23, tasks[ leg ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 23, 3 );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 36, 36.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 6.0f );
		offset = AddCameraFixtureText( bytes, offset, "SET_PARM4" );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "gonk", NULL, result ),
		   "general ICARUS translation accepted the Gonk root loop" );
	Check( WriteIcarusActorPatrolScript( view, "gonk", &output, result ),
		   "actor patrol entry rejected three authored movement tasks" );
	output.bytes.Append( 0 );
	const char *native = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *loop   = strstr( native, "while ( !!owner && owner.getHealth() > 0 )" );
	char		call[ 80 ];
	idStr::snPrintf( call, sizeof( call ), "icarus_gonk_task_%d( owner, 0 )", third );
	const char *move = loop ? strstr( loop, call ) : NULL;
	const char *join = move ? strstr( move, "jkxIcarusJoinNavGoal(" ) : NULL;
	Check( join && strstr( native, "owner.jkxStartNavGoal( owner.getKey( \"source_parm3\" ) )" ) &&
			   strstr( join, "jkxWaitForParm( 4 )" ),
		   "Gonk patrol lost its third authored leg or delay" );
}

static int AddCameraFixtureZoom( unsigned char *bytes, int offset ) {
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 35, 3 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 58.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 60.0f );
	return AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
}

static void TestIcarusCameraBeginOrdering( ) {
	const float fadeFields[] = { 14.0f, 0.0f, 0.0f, 0.0f, 1.0f, 14.0f, 0.0f, 0.0f, 0.0f, 0.0f, 99999.0f };
	for ( int variant = 0; variant < 4; ++variant ) {
		unsigned char bytes[ 768 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 35, 1 );
		offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 62.0f );
		if ( variant != 2 ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 35, 12 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 60.0f );
			for ( int field = 0; field < 11; ++field ) {
				offset =
					AddCameraFixtureTypedFloat( bytes, offset, field == 0 || field == 5 ? 14 : 6, fadeFields[ field ] );
			}
		}
		int zoomDuration = 0;
		if ( variant == 0 ) {
			offset		 = AddCameraFixtureZoom( bytes, offset );
			zoomDuration = offset - 4;
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 35, 5 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 59.0f );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 49, 49.0f );
		offset = AddCameraFixtureText( bytes, offset, "kyle_floor_cam" );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 35, 9 );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 57.0f );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 49, 49.0f );
		offset = AddCameraFixtureText( bytes, offset, "kyle_floor_cam" );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 53.0f );
		offset = AddCameraFixtureTypedFloat( bytes, offset, 14, 14.0f );
		for ( int field = 0; field < 4; ++field ) {
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
		}
		if ( variant == 1 ) {
			offset		 = AddCameraFixtureZoom( bytes, offset );
			zoomDuration = offset - 4;
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 29, 1 );
		offset = AddCameraFixtureText( bytes, offset, "camera_after_setup" );

		icarusView_t		view;
		icarusTranslation_t translation;
		testFile_t			output;
		Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "camera_begin", &output, translation ),
			   "ICARUS rejected an authored instant camera opener order" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *fade   = strstr( script, "sys.fadeTo(" );
		if ( variant == 2 ) {
			const char *begin = strstr( script, "sys.jkxCameraBegin( \"kyle_floor_cam\", 90.000 )" );
			Check( fade == NULL && begin != NULL && strstr( begin, "sys.println( \"camera_after_setup\" )" ) != NULL &&
					   strstr( begin, "sys.waitFrame(" ) == NULL,
				   "ICARUS instant camera opener did not preserve the default FOV or same-tic setup" );
			continue;
		}
		if ( variant == 3 ) {
			const char *begin = strstr( script, "sys.jkxCameraBegin( \"kyle_floor_cam\", 90.000 )" );
			const char *after = strstr( script, "sys.println( \"camera_after_setup\" )" );
			Check( fade != NULL && begin != NULL && after != NULL && fade < begin && begin < after &&
					   strstr( fade, "sys.waitFrame(" ) == NULL,
				   "ICARUS faded camera opener lost its default FOV or same-tic setup" );
			continue;
		}
		const char *begin  = strstr( script, "sys.jkxCameraBegin( \"kyle_floor_cam\", 60.000 )" );
		const char *after  = strstr( script, "sys.println( \"camera_after_setup\" )" );
		Check( fade != NULL && begin != NULL && after != NULL && fade < begin && begin < after &&
				   strstr( script, "sys.jkxCameraZoom(" ) == NULL && strstr( fade, "sys.waitFrame(" ) == NULL,
			   "ICARUS opener changed fade order, initial FOV or same-tic semantics" );
		PutFloat( bytes + zoomDuration, 100.0f );
		testFile_t timed;
		Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "camera_begin", &timed, translation ),
			   "ICARUS rejected timed zoom after camera enable" );
		timed.bytes.Append( 0 );
		const char *start =
			strstr( reinterpret_cast<const char *>( timed.bytes.Ptr( ) ), "sys.jkxCameraBegin( \"\", 90.000 )" );
		const char *zoom = start ? strstr( start, "sys.jkxCameraZoom( 60.000, 0.100 )" ) : NULL;
		Check( zoom && strstr( zoom, "camera_after_setup" ) && !strstr( start, "sys.waitFrame(" ),
			   "ICARUS camera opener silently discarded or delayed timed zoom" );
	}
}

static void TestIcarusCameraTrack( ) {
	unsigned char bytes[ 320 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 35, 5 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 59.0f );
	PutInt( bytes + offset, 49 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 49.0f );
	offset += 12;
	offset			= AddCameraFixtureText( bytes, offset, "fyyar_pan_cam" );
	offset			= AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
	offset			= AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	const int track = offset;
	offset			= AddIcarusLoopFixtureBlock( bytes, offset, 35, 4 );
	offset			= AddIcarusLoopFixtureNumber( bytes, offset, 66.0f );
	offset			= AddCameraFixtureText( bytes, offset, "fyyar_pan_track1" );
	offset			= AddIcarusLoopFixtureNumber( bytes, offset, 0.4f );
	const int lerp	= offset;
	offset			= AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "track", &output, translation ) &&
			   translation.instructions == 2,
		   "ICARUS rejected an instant MOVE followed by a retail TRACK" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *move   = strstr( script, "sys.jkxCameraMove( \"fyyar_pan_cam\", 0.000 )" );
	const char *path   = strstr( script, "sys.jkxCameraTrack( \"fyyar_pan_track1\", 0.400, 0 )" );
	Check( move != NULL && path != NULL && move < path && strstr( script, "sys.jkxCameraCut(" ) == NULL,
		   "ICARUS TRACK changed instruction order, speed or initial snap" );
	PutFloat( bytes + lerp + 8, 2.0f );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "track", &invalid, translation ) &&
			   translation.offset == track && translation.opcode == 35,
		   "ICARUS accepted an invalid TRACK lerp flag" );
}

static int AddTimedPanFixtureFloat( unsigned char *bytes, int offset, int type, float value ) {
	PutInt( bytes + offset, type );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, value );
	return offset + 12;
}

static void TestIcarusCameraControls( ) {
	using namespace ravenIcarus;
	unsigned char	  bytes[ 640 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int				  offset	   = 8;
	const char *const fields[]	   = { "SET_ICARUS_FREEZE", "SET_ICARUS_UNFREEZE", "SET_TIMESCALE", "SET_PLAYER_LOCKED",
									   "SET_LOCK_PLAYER_WEAPONS" };
	for ( const char *field : fields ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
		offset = AddCameraFixtureText( bytes, offset, field );
		offset = AddCameraFixtureText( bytes, offset,
									   strstr( field, "ICARUS" ) ? "guard"
									   : strstr( field, "TIME" ) ? "0.5"
																 : "true" );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	char				failure[ 512 ];
	uint64_t			work  = 100000;
	icarusRunFixture_t	child = { };
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && ArenaUseScript( view, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "arena_controls", &file, result, failure, work,
										  LoadIcarusRunFixture, &child, NULL, NULL, false, false, true ),
		   "Arena rejected clock and freeze controls" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxFreeze( \"guard\", 1 )" ) && strstr( script, "owner.jkxFreeze( \"guard\", 0 )" ) &&
			   strstr( script, "sys.jkxTimeScale( 0.500000000 )" ) &&
			   strstr( script, "SERVER_UNSUPPORTED SET_PLAYER_LOCKED" ) &&
			   strstr( script, "SERVER_UNSUPPORTED SET_LOCK_PLAYER_WEAPONS" ) && !strstr( script, "$player1." ),
		   "Arena lock or freeze policy mismatch" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_SET, 2 );
	offset = AddCameraFixtureText( bytes, offset, "SET_CAMERA_GROUP_TAG" );
	offset = AddCameraFixtureText( bytes, offset, "*head" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_CAMERA, 3 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 65.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, -20.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 750.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_CAMERA, 3 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 67.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 144.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 1.0f );
	for ( int academy = 0; academy <= 1; ++academy ) {
		testFile_t campaign;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "controls", &campaign, result ),
			   "Campaign camera controls failed" );
		campaign.bytes.Append( 0 );
		const char *body = reinterpret_cast<const char *>( campaign.bytes.Ptr( ) );
		Check( strstr( body, "sys.jkxCameraDistance( 144.000000, 1 )" ) &&
				   strstr( body, "sys.jkxCameraRoll( -20.000000, 0.750 )" ) &&
				   strstr( body, "sys.jkxCameraFollowTag( \"*head\" )" ) &&
				   strstr( body, "$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", 1 )" ) &&
				   strstr( body, "$player1.setKey( \"lock_player_weapons\"" ),
			   "Campaign camera or global player lock was lost" );
	}
}

static void TestIcarusTimedCameraPan( ) {
	const char	  tag[]		   = "kyle3_end_closeup_cam1";
	unsigned char bytes[ 384 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 35, 5 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 59.0f );
	offset					   = AddTimedPanFixtureFloat( bytes, offset, 49, 49.0f );
	offset					   = AddCameraFixtureText( bytes, offset, tag );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
	const int pan			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 35, 9 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 57.0f );
	offset					   = AddTimedPanFixtureFloat( bytes, offset, 49, 49.0f );
	offset					   = AddCameraFixtureText( bytes, offset, tag );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 53.0f );
	offset					   = AddTimedPanFixtureFloat( bytes, offset, 14, 14.0f );
	const int direction		   = offset;
	for ( int i = 0; i < 3; ++i ) {
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	}
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 35, 3 );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 58.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 50.0f );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 2000.0f );

	icarusView_t		view;
	icarusTranslation_t translation;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "timed_pan", &output, translation ) &&
			   translation.instructions == 3,
		   "ICARUS rejected the authored timed move, pan and zoom" );
	output.bytes.Append( 0 );
	const char *script	   = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *move	   = strstr( script, "sys.jkxCameraMove( \"kyle3_end_closeup_cam1\", 2.000 )" );
	const char *panCommand = strstr( script, "sys.jkxCameraPan( \"kyle3_end_closeup_cam1\", 2.000 )" );
	const char *zoom	   = strstr( script, "sys.jkxCameraZoom( 50.000, 2.000 )" );
	Check( move != NULL && panCommand != NULL && zoom != NULL && move < panCommand && panCommand < zoom &&
			   strstr( move, "sys.wait" ) == NULL && strstr( move, "sys.jkxCameraCut(" ) == NULL,
		   "ICARUS changed independent same-tic camera motion" );

	PutFloat( bytes + direction + 8, 1.0f );
	testFile_t directed;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "timed_pan", &directed, translation ),
		   "ICARUS rejected an explicit camera pan direction" );
	directed.bytes.Append( 0 );
	Check(
		strstr( reinterpret_cast<const char *>( directed.bytes.Ptr( ) ),
				"sys.jkxCameraPanTagDirection( \"kyle3_end_closeup_cam1\", '1.000000 0.000000 0.000000', 2.000 )" ) !=
			NULL,
		"Authored pan direction lost" );
	PutInt( bytes + direction + 8, 0x7fc00000u );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "timed_pan", &invalid, translation ) &&
			   translation.offset == pan && translation.opcode == 35,
		   "ICARUS accepted a nonfinite camera pan direction" );
}

static void TestIcarusCrystalProperties( ) {
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "cinematic3_crystal" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_SCALE" );
	const int scale			   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.25f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_INVISIBLE" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "cin3_deskcrystal" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_INVISIBLE" );
	offset					   = AddCameraFixtureText( bytes, offset, "false" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "crystals", &file, result ),
		   "ICARUS rejected the retail crystal properties" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxCrystalProperty( 0, 0 )" ) != NULL &&
			   strstr( script, "owner.jkxCrystalProperty( 1, 1 )" ) != NULL &&
			   strstr( script, "owner.jkxCrystalProperty( 1, 0 )" ) != NULL,
		   "ICARUS lost the retail crystal scale write or hide/show commands" );
	PutInt( bytes + scale + 8, 0x7f800000 );
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "crystals", &invalid, result ) &&
			   result.opcode == 26,
		   "ICARUS accepted an unsupported scale" );
}

static void TestSolidRetry( ) {
	unsigned char bytes[ 128 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_SOLID" );
	offset					   = AddCameraFixtureText( bytes, offset, "true" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "solid", &file, result ), "SET_SOLID failed" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *first  = strstr( script, "owner.jkxTrySolid();" );
	const char *wait   = first ? strstr( first, "sys.wait( 0.1 ); if ( !owner )" ) : NULL;
	Check( wait && strstr( wait, "owner.jkxRetrySolid();" ), "Solidification retry lost the delayed mask rule" );
}

static void TestRoffClip( ) {
	unsigned char data[ 84 ] = { 'R', 'O', 'F', 'F' };
	PutInt( data + 4, 2 );
	PutInt( data + 8, 2 );
	PutInt( data + 12, 50 );
	PutFloat( data + 28, -4.0f );
	PutFloat( data + 40, 30.0f );
	PutInt( data + 44, -1 );
	PutFloat( data + 60, -99.0f );
	PutInt( data + 76, -1 );
	roffClip_t clip;
	Check( ReadRoffClip( data, sizeof( data ), clip ) && clip.frameCount == 2 && clip.milliseconds == 50 &&
			   clip.samples[ 0 ][ 2 ] == 0.0f && clip.samples[ 1 ][ 2 ] == -4.0f && clip.samples[ 1 ][ 5 ] == 30.0f,
		   "ROFF lost authored timing, axes, or Raven's terminal hold" );
	PutFloat( data + 20, 9157.32421875f );
	Check( !ReadRoffClip( data, sizeof( data ), clip ) && ReadRoffClip( data, sizeof( data ), clip, false, true ) &&
			   clip.samples[ 1 ][ 0 ] == 9157.32421875f,
		   "Academy flight displacement lost or enabled for all tracks" );
	PutFloat( data + 20, 65536.0f );
	Check( !ReadRoffClip( data, sizeof( data ), clip, false, true ), "unbounded flight displacement" );
	PutFloat( data + 20, 0.0f );
	unsigned char noted[ 96 ] = { };
	memcpy( noted, data, sizeof( data ) );
	PutInt( noted + 16, 1 );
	PutInt( noted + 44, 0 );
	PutInt( noted + 48, 1 );
	memcpy( noted + 84, "loop\nloop 1", 12 );
	Check( ReadRoffClip( noted, sizeof( noted ), clip, true ) && clip.notes.Num( ) == 2 && clip.notes[ 1 ].frame == 0 &&
			   !strcmp( clip.notes[ 1 ].text, "loop 1" ) && clip.samples[ 2 ][ 2 ] == -103.0f,
		   "Arena ROFF dropped a note or final delta" );
	noted[ 88 ] = '\t';
	Check( ReadRoffClip( noted, sizeof( noted ), clip, true ) && clip.notes.Num( ) == 2 &&
			   !strcmp( clip.notes[ 0 ].text, "loop" ) && !strcmp( clip.notes[ 1 ].text, "loop 1" ),
		   "Arena ROFF joined control-separated notetrack commands" );
	PutInt( data + 8, 1 );
	Check( !ReadRoffClip( data, 52, clip ) && ReadRoffClip( data, 52, clip, true ) && clip.frameCount == 1 &&
			   clip.samples[ 1 ][ 2 ] == -4.0f,
		   "One-frame arena ROFF did not apply its sole delta" );
	PutInt( data + 8, 2 );
	Check( !ReadRoffClip( noted, sizeof( noted ) - 1, clip, true ), "Unterminated ROFF note accepted" );
	PutInt( noted + 48, 2 );
	Check( !ReadRoffClip( noted, sizeof( noted ), clip, true ), "ROFF note range exceeded table" );
	Check( !ReadRoffClip( data, sizeof( data ) - 1, clip ), "ROFF accepted truncation" );
	PutInt( data + 12, 49 );
	Check( !ReadRoffClip( data, sizeof( data ), clip ), "ROFF accepted a too-short interval" );
	PutInt( data + 12, 50 );
	PutInt( data + 80, 1 );
	Check( !ReadRoffClip( data, sizeof( data ), clip ), "ROFF silently discarded a note track" );
	PutInt( data + 80, 0 );
	PutInt( data + 60, 0x7f800000 );
	Check( !ReadRoffClip( data, sizeof( data ), clip ), "ROFF accepted an infinite final delta" );
}

static void TestFirstWalkwayRoffLength( ) {
	unsigned char data[ 20 + 161 * 32 ] = { 'R', 'O', 'F', 'F' };
	PutInt( data + 4, 2 );
	PutInt( data + 8, 160 );
	PutInt( data + 12, 50 );
	for ( int i = 0; i < 161; ++i ) {
		PutFloat( data + 20 + i * 32, 1.0f );
		PutInt( data + 44 + i * 32, -1 );
	}
	roffClip_t clip;
	Check( ReadRoffClip( data, 20 + 160 * 32, clip ) && clip.frameCount == 160 && clip.milliseconds == 50 &&
			   clip.samples[ 159 ][ 0 ] == 159.0f,
		   "ROFF rejected the first walkway duration or lost its final sample" );
	PutInt( data + 8, 161 );
	Check( !ReadRoffClip( data, sizeof( data ), clip ), "ROFF accepted a clip beyond the hallway frame bound" );
}

static void TestIcarusCinematicHandProps( ) {
	unsigned char	  bytes[ 1024 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	const char *const actors[]		= { "cinematic2_kyle", "cinematic3_kyle", "cinematic3_mon_mothma",
										"cinematic3_mon_mothma" };
	const char *const fields[]		= { "SET_ADDLHANDBOLT_MODEL", "SET_ADDRHANDBOLT_MODEL", "SET_ADDRHANDBOLT_MODEL",
										"SET_REMOVERHANDBOLT_MODEL" };
	const char *const operands[]	= { "models/map_objects/cinematics/comlink.glm",
										"models/map_objects/cinematics/crystal.glm",
										"models/map_objects/cinematics/crystal.glm", "NULL" };
	int				  offset		= 8;
	int				  fieldOffset	= 0;
	int				  firstActor	= 0;
	for ( int i = 0; i < 4; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
		if ( i == 0 ) {
			firstActor = offset;
		}
		offset = AddCameraFixtureText( bytes, offset, actors[ i ] );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
		if ( i == 0 ) {
			fieldOffset = offset;
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, fields[ i ] );
		offset = AddCameraFixtureText( bytes, offset, operands[ i ] );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "props", &file, result ),
		   "ICARUS rejected authored cinematic hand props" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "jkxCinematicHandProp( 0, \"comlink\" )" ) != NULL &&
			   strstr( script, "jkxCinematicHandProp( 1, \"crystal\" )" ) != NULL &&
			   strstr( script, "jkxCinematicHandProp( 1, \"none\" )" ) != NULL,
		   "ICARUS lost prop, hand or removal semantics" );
	bytes[ firstActor + 8 ] = 'x';
	testFile_t renamed;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "props", &renamed, result ),
		   "hand binding depended on the actor alias" );
	bytes[ fieldOffset + 9 + 8 + sizeof( "SET_ADDLHANDBOLT_MODEL" ) + 8 ] = 'x';
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "props", &invalid, result ) &&
			   result.offset == fieldOffset && result.opcode == 26,
		   "ICARUS accepted a hand prop without a converted model" );

	const struct cinematicProp_t {
		bool		academy;
		const char *field;
		const char *path;
		const char *call;
	} additions[] = {
		{ false, "SET_ADDRHANDBOLT_MODEL", "models/map_objects/nar_shaddar/beerglass.glm",
		  "jkxCinematicHandProp( 1, \"beerglass\" )" },
		{ true, "SET_ADDLHANDBOLT_MODEL", "models/weapons2/sith_scepter/sith_scepter_only.glm",
		  "jkxCinematicHandProp( 0, \"scepter_only\" )" },
		{ true, "SET_ADDLHANDBOLT_MODEL", "models/weapons2/sith_scepter/sith_scepter_w.glm",
		  "jkxCinematicHandProp( 0, \"scepter\" )" },
	};

	for ( const cinematicProp_t &prop : additions ) {
		offset = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, prop.field );
		offset = AddCameraFixtureText( bytes, offset, prop.path );
		testFile_t translated;
		Check( view.Open( bytes, offset, bspSettings_t( ), prop.academy ) &&
				   WriteIcarusScript( view, "prop", &translated, result ),
			   "Authored SP hand model rejected" );
		translated.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( translated.bytes.Ptr( ) ), prop.call ) != NULL,
			   "Hand model lost its hand or equipped and detached props collapsed" );
		testFile_t otherTitle;
		Check( view.Open( bytes, offset, bspSettings_t( ), !prop.academy ) &&
				   !WriteIcarusScript( view, "prop", &otherTitle, result ),
			   "Wrong campaign hand model accepted" );
	}
}

static void TestIcarusHallRoff( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	const int	  receiver	   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "bhall6" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	const int play			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	offset					   = AddCameraFixtureText( bytes, offset, "kejim_post/roff/tom_bhall6" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "hall", &file, result ),
		   "ICARUS rejected the authored hallway ROFF" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxStartRoff( 0 )" ) != NULL &&
			   strstr( script, "owner.jkxAffect( \"bhall6\"" ) != NULL,
		   "hallway ROFF lost receiver ownership or clip index" );
	bytes[ receiver + 13 ] = '5';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "hall", NULL, result ) && result.offset == play &&
			   result.opcode == 48,
		   "ICARUS accepted a mismatched hallway ROFF owner" );
}

static void TestFirstWalkwayIcarusRoff( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	const int	  receiver	   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "hall1a" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	const int play			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	offset					   = AddCameraFixtureText( bytes, offset, "kejim_post/roff/tom_hall1a" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "first_walkway", &file, result ),
		   "ICARUS rejected the first walkway static clip" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxStartRoff( 0 )" ) != NULL &&
			   strstr( script, "owner.jkxAffect( \"hall1a\"" ) != NULL,
		   "first walkway clip lost receiver ownership or clip index" );
	bytes[ receiver + 13 ] = 'b';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "first_walkway", NULL, result ) &&
			   result.offset == play && result.opcode == 48,
		   "ICARUS accepted a mismatched first walkway owner" );
}

static void TestFirstWalkwayJoinedRoff( ) {
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "hall2b" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	const int task			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 41, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "hall2b" );
	const int play			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	offset					   = AddCameraFixtureText( bytes, offset, "kejim_post/roff/tom_hall2b" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "hall2b" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	const int waitTarget	   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "hall2b" );
	const char *const uses[]   = { "hall2b", "hall2_exp1", "hall2_chunk1", "sound1" };
	for ( const char *name : uses ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 30, 1 );
		offset = AddCameraFixtureText( bytes, offset, name );
	}
	offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "walkway_join", &file, result ),
		   "ICARUS rejected the authored hall2b named ROFF join" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxAffect( \"hall2b\", \"icarus_walkway_join_affect_8\"" ) != NULL,
		   "FLUSH must dispatch through the receiver's ICARUS queue" );
	char		expected[ 96 ];
	snprintf( expected, sizeof( expected ), "icarus_walkway_join_task_%d( owner, 0 )", task );
	const char *join   = strstr( script, expected );
	const char *action = strstr( script, "owner.useNamedTarget( \"hall2b\"" );
	Check( join != NULL && action != NULL && join < action && strstr( script, "owner.jkxStartRoff( 0 )" ) != NULL &&
			   strstr( join, "\"roff_complete\"" ) && strstr( join, "\"roff_complete\"" ) < action &&
			   strstr( join, "\"roff_active\"" ) && strstr( join, "\"roff_active\"" ) < action,
		   "hall2b activation was emitted before the guarded ROFF completion" );
	for ( int i = 1; i < 4 && action != NULL; ++i ) {
		snprintf( expected, sizeof( expected ), "owner.useNamedTarget( \"%s\"", uses[ i ] );
		action = strstr( action + 1, expected );
		Check( action != NULL, "hall2b lost authored post-join effects order" );
	}
	bytes[ waitTarget + 13 ] = 'c';
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "walkway_join", NULL, result ) &&
			   result.offset == play && result.opcode == 48,
		   "ICARUS accepted hall2b breakage without joining its own motion" );
}

static void TestCampaignNamedRoff( ) {
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "bridge" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	const int path			   = offset + 8;
	offset					   = AddCameraFixtureText( bytes, offset, "test/roffs/slide" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t				view;
	icarusTranslation_t			result;
	testFile_t					output;
	icarusRunFixture_t			fixture = { };
	char						failure[ 512 ];
	uint64_t					work = 4096;
	idList<icarusRoffRequest_t> motions;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !WriteIcarusScript( view, "prop", NULL, result ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "prop", &output, result, failure, work,
										  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, false, &motions ) &&
			   motions.Num( ) == 1 && !strcmp( motions[ 0 ].receiver, "bridge" ) &&
			   !strcmp( motions[ 0 ].path, "test/roffs/slide" ),
		   "Academy SP must retain the literal ROFF receiver and dependency" );
	output.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ),
				   "owner.jkxStartNamedRoff( \"test/roffs/slide\" )" ) != NULL,
		   "named ROFF did not run on the affected entity" );
	testFile_t replay;
	work = 4096;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "replay", &replay, result, failure, work,
									  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, false, &motions ) &&
			   motions.Num( ) == 1 && replay.bytes.Num( ) > 0,
		   "Repeated playback should reuse the named receiver clip" );
	testFile_t outcast;
	motions.Clear( );
	work = 4096;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "prop", &outcast, result, failure, work,
										  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, false, &motions ) &&
			   motions.Num( ) == 1 && !strcmp( motions[ 0 ].receiver, "bridge" ) &&
			   !strcmp( motions[ 0 ].path, "test/roffs/slide" ),
		   "Outcast SP must bind named ROFFs outside crystal, hall and flight sequences" );
	bytes[ path ] = bytes[ path + 1 ] = '.';
	work							  = 4096;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   !WriteIcarusScriptWithRuns( view, "scenes/start", "prop", NULL, result, failure, work,
										   LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, false,
										   &motions ) &&
			   motions.Num( ) == 1,
		   "invalid named ROFF entered the scene" );

	// Breakable receivers share BeginRoff, but have no idMover status event.
	offset = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset = AddCameraFixtureText( bytes, offset, "bridge" );
	offset = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_TASK, "open" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_PLAY, 2 );
	offset = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	offset = AddCameraFixtureText( bytes, offset, "test/roffs/open" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_BLOCK_END, 0 );
	offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_DO, "open" );
	offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_WAIT, "open" );
	offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_USE, "opened" );
	offset = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_BLOCK_END, 0 );
	testFile_t					grouped;
	idList<icarusRoffRequest_t> groupedMotions;
	work = 100000;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "prop", &grouped, result, failure, work,
										  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, false,
										  &groupedMotions ) &&
			   groupedMotions.Num( ) == 1 && !strcmp( groupedMotions[ 0 ].receiver, "bridge" ) &&
			   !strcmp( groupedMotions[ 0 ].path, "test/roffs/open" ),
		   "Grouped PLAY lost the literal prop and track dependency" );
	grouped.bytes.Append( 0 );
	const char *body = reinterpret_cast<const char *>( grouped.bytes.Ptr( ) );
	const char *done = strstr( body, "\"roff_complete\"" );
	Check( done && strstr( done, "owner.useNamedTarget( \"opened\"" ) && !strstr( body, "owner.jkxRoffStatus(" ),
		   "Grouped prop activation must follow track completion without a mover-only event" );

	offset = AddIcarusLoopFixtureBlock( bytes, 8, 19, 4 );
	PutInt( bytes + offset, 36 );
	PutInt( bytes + offset + 4, 4 );
	PutFloat( bytes + offset + 8, 36.0f );
	offset += 12;
	const int type = offset + 8;
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 4.0f );
	offset		   = AddCameraFixtureText( bytes, offset, "SET_PARM1" );
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset		   = AddIcarusRunFixtureText( bytes, offset, 29, "button" );
	offset		   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	testFile_t parameter;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "lift", &parameter, result ),
		   "Academy parameter AFFECT rejected" );
	parameter.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( parameter.bytes.Ptr( ) ),
				   "owner.jkxAffect( owner.getKey( \"source_parm1\" )" ) != NULL,
		   "AFFECT lost its live receiver" );
	PutFloat( bytes + type, 6.0f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !WriteIcarusScript( view, "lift", NULL, result ),
		   "non-string AFFECT target accepted" );
}

static void TestFlightRoffs( ) {
	for ( const flightBinding_t &binding : FLIGHT_BINDINGS ) {
		unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
		const int	  receiver	   = offset;
		offset					   = AddCameraFixtureText( bytes, offset, binding.alias );
		offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
		if ( binding.academy ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 41, 1 );
			offset = AddCameraFixtureText( bytes, offset, "fly" );
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
		offset = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
		offset = AddCameraFixtureText( bytes, offset, binding.literal );
		if ( binding.academy ) {
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
			offset = AddCameraFixtureText( bytes, offset, "fly" );
		}
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			file;
		Check( view.Open( bytes, offset, bspSettings_t( ), binding.academy ) &&
				   WriteIcarusScript( view, "flyby", &file, result ),
			   "bound aircraft motion was rejected" );
		file.bytes.Append( 0 );
		char call[ 64 ];
		snprintf( call, sizeof( call ), "owner.jkxStartRoff( %d )", binding.slot );
		Check( strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ), call ) != NULL,
			   "wrong aircraft motion slot" );
		Check( view.Open( bytes, offset, bspSettings_t( ), !binding.academy ) &&
				   !WriteIcarusScript( view, "flyby", NULL, result ),
			   "aircraft motion crossed campaign boundary" );
		bytes[ receiver + 8 ] = binding.alias[ 0 ] == 'x' ? 'z' : 'x';
		Check( view.Open( bytes, offset, bspSettings_t( ), binding.academy ) &&
				   !WriteIcarusScript( view, "flyby", NULL, result ),
			   "unrelated actor accepted aircraft motion" );
	}
}

static void TestIcarusRoff( ) {
	unsigned char bytes[ 512 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 41, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "LOWERCRYSTAL" );
	const int play			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 48, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "PLAY_ROFF" );
	const int path			   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "roff/cinematic3_crystal_lower" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
	offset					   = AddCameraFixtureText( bytes, offset, "LOWERCRYSTAL" );

	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "roff", &file, result ),
		   "ICARUS rejected the retail detached ROFF task" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxStartRoff( 1 )" ) != NULL &&
			   strstr( script, "icarus_roff_task_8( owner, 0 )" ) != NULL &&
			   strstr( script, "\"script_roff_roff_8\", owner.getKey( \"roff_token\" )" ) != NULL &&
			   !IcarusBodyContains( script, "\"roff_active\"" ) &&
			   strstr( script, "float icarus_group_roff_8_wait( entity owner )" ) &&
			   strstr( script, "\"roff_active\"" ),
		   "ICARUS lost ROFF playback token or detached task semantics" );
	bytes[ path + 8 ] = 'x';
	testFile_t invalid;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "roff", &invalid, result ) &&
			   result.offset == play && result.opcode == 48,
		   "ICARUS accepted an unsupported ROFF dependency" );
}

static void TestIcarusAnnouncer( ) {
	unsigned char bytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 20, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "CHAN_ANNOUNCER" );
	offset					   = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
	icarusView_t		 view;
	icarusTranslation_t	 result;
	testFile_t			 output;
	icarusVoiceFixture_t fixture = { ICARUS_SOUND_GLOBAL, 0, false };
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScript( view, "announcer", &output, result, TestIcarusVoiceSample, &fixture ) &&
			   fixture.calls == 1,
		   "ICARUS announcer cue did not use the global sound mode" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	// The common prologue also contains the blocked teleport retry loop.
	const char *cue = strstr( script, "void icarus_announcer( entity owner )" );
	Check( cue && strstr( cue, "owner.startSoundShader( \"sound/jk2/jan_cue\", 0 );" ) != NULL &&
			   strstr( cue, "sys.wait(" ) == NULL && strstr( cue, "sys.jkxWaitMS(" ) == NULL,
		   "ICARUS announcer cue blocked script execution or used the voice channel" );
}

static void TestIcarusRandomWait( ) {
	unsigned char bytes[ 64 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	  = AddIcarusLoopFixtureBlock( bytes, 8, 23, 3 );
	const int	  cache		  = offset;
	offset					  = AddCameraFixtureTypedFloat( bytes, offset, 37, 16777216.0f );
	offset					  = AddIcarusLoopFixtureNumber( bytes, offset, 500.0f );
	offset					  = AddIcarusLoopFixtureNumber( bytes, offset, 1250.0f );
	for ( int academy = 0; academy <= 1; ++academy ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "random_wait", &output, result ),
			   "ICARUS random WAIT did not translate" );
		output.bytes.Append( 0 );
		const char *script		= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *declaration = strstr( script, "scriptEvent void jkxWait( float seconds );" );
		const char *scope		= strstr( script, "namespace jk3 {" );
		const char *wait		= strstr( script, "sys.jkxWaitMS( 500.000000000 + sys.random( 750.000000000 ) );" );
		Check( !declaration && wait && ( !academy || ( scope && scope < wait ) ) &&
				   !strstr( wait + 1, "sys.jkxWaitMS(" ),
			   "ICARUS random WAIT redeclared an event or lost its interval or single sample" );
	}
	// A stale size or cache must not shift the bounds or the next instruction.
	const int end = AddIcarusLoopFixtureBlock( bytes, offset, ravenIcarus::ID_BLOCK_END, 0 );
	PutFloat( bytes + cache + 8, -123.0f );
	for ( int academy = 0; academy <= 1; ++academy ) {
		PutInt( bytes + cache + 4, academy ? -1 : 0 );
		icarusView_t		view;
		icarusInstruction_t block;
		icarusMember_t		op;
		Check( view.Open( bytes, end, bspSettings_t( ), academy != 0 ) && view.Count( ) == 2 &&
				   view.ReadInstruction( 8, block ) && block.nextOffset == offset && view.ReadMember( block, 0, op ) &&
				   op.type == ravenIcarus::ID_RANDOM && op.length == 4 && view.ReadInstruction( offset, block ) &&
				   block.opcode == ravenIcarus::ID_BLOCK_END,
			   "ICARUS random cache changed instruction boundaries" );
	}
	PutInt( bytes + 12, 1 );
	PutInt( bytes + cache + 4, 0 );
	icarusView_t truncated;
	Check( !truncated.Open( bytes, cache + 11 ) && truncated.Error( ) == ICARUS_BAD_MEMBER &&
			   truncated.ErrorOffset( ) == cache && !truncated.Count( ),
		   "ICARUS random member accepted a short cache" );
}

static void TestIcarusRandomUseScript( ) {
	unsigned char bytes[ 192 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 38, 5 );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 37, 16777216.0f );
	const int minimum		   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 1.0f );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 15, 0.0f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.5f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_USESCRIPT" );
	offset					   = AddCameraFixtureText( bytes, offset, "scenes/end" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	unsigned char		child[ 64 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	icarusRunFixture_t	fixture		= { child, AddIcarusRunFixtureText( child, 8, 29, "busy" ), 0 };
	uint64_t			work		= 4096;
	char				failure[ 512 ];
	Check( view.Open( bytes, offset ) && WriteIcarusScriptWithRuns( view, "scenes/start", "random_use", &output, result,
																	failure, work, LoadIcarusRunFixture, &fixture ),
		   "ICARUS random condition and use assignment did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "if ( sys.jkxIcarusFloat( 0 + sys.random( 1 ) ) > 0.5 )" ) != NULL &&
			   strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"icarus_random_use_run_1\" )" ) != NULL,
		   "ICARUS random use did not preserve the comparison or callback selection" );
	PutFloat( bytes + minimum + 8, 2.0f );
	testFile_t reversed;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "random_use", &reversed, result, failure, work,
										  LoadIcarusRunFixture, &fixture ),
		   "ICARUS descending random range did not translate" );
	reversed.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( reversed.bytes.Ptr( ) ),
				   "sys.jkxIcarusFloat( 2 + sys.random( -1 ) ) > 0.5" ) != NULL,
		   "ICARUS inverted the direction of a descending sample" );
	PutInt( bytes + minimum + 8, 0x7fc00000 );
	Check( view.Open( bytes, offset ) &&
			   !WriteIcarusScriptWithRuns( view, "scenes/start", "random_use", NULL, result, failure, work,
										   LoadIcarusRunFixture, &fixture ) &&
			   result.offset == 8,
		   "ICARUS accepted a nonfinite random bound" );
}

static void TestIcarusTaskRouting( ) {
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusRunFixtureText( bytes, 8, 23, "notify" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 42, "notify" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "middle" );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 23, "notify" );
	const int task			   = offset;
	offset					   = AddIcarusRunFixtureText( bytes, offset, 41, "notify" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 27, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "repeat" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 250 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	for ( int academy = 0; academy <= 1; ++academy ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "groups", &output, result ),
			   "ICARUS forward task with bounded loop failed to translate" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		char		call[ 96 ];
		idStr::snPrintf( call, sizeof( call ), "icarus_groups_task_%d( owner, 0 )", task );
		const char *dispatch = strstr( script, call );
		const char *midway	 = strstr( script, "owner.useNamedTarget( \"middle\"" );
		Check( dispatch && midway && dispatch < midway && !IcarusBodyContains( dispatch + 1, call ) &&
				   strstr( script, "owner.useNamedTarget( \"repeat\"" ) &&
				   strstr( script, "while ( !!owner && jkxLoop" ),
			   "ICARUS WAIT restarted the task or blocked a forward DO" );
	}
}

static void TestIcarusRunRouteDraws( ) {
	scriptRegistry_t	  programs;
	idList<unsigned char> input;
	input.Append( 42 );
	programs.Register( 0, 3, 5, input );
	input[ 0 ] = 7;
	programs.Register( 0, 3, 9, input );
	programs.Register( 1, 3, 6, input );
	const scriptRegistry_t::program_t *first  = programs.Find( 0, 3 );
	const scriptRegistry_t::program_t *second = programs.Find( 1, 3 );
	Check( first && second && first->bytes[ 0 ] == 42 && first->work == 5 && second->bytes[ 0 ] == 7 &&
			   !programs.Find( 0, 4 ) && !scriptRegistry_t( ).Find( 0, 3 ),
		   "ICARUS program buffers must follow archive precedence and stay local to one conversion" );
	unsigned char root[ 128 ]  = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  rootEnd	   = AddIcarusRunFixtureText( root, 8, 29, "before" );
	rootEnd					   = AddIcarusRunFixtureText( root, rootEnd, 32, "scenes/end" );
	rootEnd					   = AddIcarusRunFixtureText( root, rootEnd, 32, "scenes/end.txt" );
	unsigned char child[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = AddIcarusLoopFixtureBlock( child, 8, 27, 3 );
	end						   = AddCameraFixtureTypedFloat( child, end, 37, 0 );
	end						   = AddIcarusLoopFixtureNumber( child, end, 1 );
	end						   = AddIcarusLoopFixtureNumber( child, end, 3 );
	end						   = AddIcarusRunFixtureText( child, end, 30, "ping" );
	end						   = AddIcarusLoopFixtureBlock( child, end, 25, 0 );
	for ( int academy = 0; academy <= 1; ++academy ) {
		icarusRunFixture_t	fixture = { child, end, 0 };
		icarusView_t		view;
		icarusTranslation_t result;
		char				failure[ 512 ];
		uint64_t			work = 2048;
		testFile_t			output;
		Check( view.Open( root, rootEnd, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "start", &output, result, failure, work,
											  LoadIcarusRunFixture, &fixture ) &&
				   fixture.loads == 1,
			   "ICARUS repeated RUN lost dependency reuse" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *before = strstr( script, "sys.println( \"before\" )" );
		const char *call   = before ? strstr( before, "icarus_routed_start_run_1( owner );" ) : NULL;
		Check( call && strstr( call + 1, "icarus_routed_start_run_1( owner );" ) &&
				   strstr( script, "void icarus_start( entity owner ) {\n\tsys.random( 1 );\n\tsys.random( 1 );\n"
								   "\ticarus_routed_start( owner );" ),
			   "ICARUS repeated RUN must route twice before the first instruction and execute without rerouting" );
	}
}

static void TestIcarusLoopConditions( ) {
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 27, 3 );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 37, 0 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2.75f );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 2.75f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 38, 5 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.5004f );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 16, 0 );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 37, 0 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 1 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 38, 5 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 1.2346f );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 15, 0 );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 36, 36 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 6 );
	offset					   = AddCameraFixtureText( bytes, offset, "counter" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 39, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 38, 3 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -0.5004f );
	offset					   = AddCameraFixtureTypedFloat( bytes, offset, 17, 0 );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -0.5f );
	for ( int i = 0; i < 3; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	}
	for ( int academy = 0; academy <= 1; ++academy ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "branches", &output, result ),
			   "ICARUS nested loop condition conversion failed" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( strstr( script, "void icarus_branches( entity owner ) {\n\tsys.random( 1 );\n"
							   "\tfloat jkxLoop8 = sys.floor( 2.75 + sys.random( 0 ) )" ) &&
				   strstr( script, "if ( sys.jkxIcarusFloat( 0 + sys.random( 1 ) ) > 0.5 )" ) &&
				   strstr( script, "if ( owner.jkxTestFloatVar( \"counter\", 16, 1.235 ) > 0 )" ) &&
				   strstr( script, "else {" ) && strstr( script, "if ( -0.5 == -0.5 )" ),
			   "ICARUS lost the draw, operand order, three-decimal comparison or failed-GET branch" );
	}
}

static void TestIcarusNegativeLoops( ) {
	using namespace ravenIcarus;
	// CheckLoop truncates toward zero before testing the count at the
	// back edge. A draw between -1 and zero therefore runs exactly once.
	for ( int mode = 0; mode < 3; ++mode ) {
		for ( int scenario = 0; scenario < 4; ++scenario ) {
			const bool	  randomCount  = ( scenario & 1 ) != 0;
			const bool	  timed		   = scenario < 2;
			unsigned char bytes[ 160 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, ID_LOOP, randomCount ? 3 : 1 );
			if ( randomCount ) {
				offset = AddCameraFixtureTypedFloat( bytes, offset, ID_RANDOM, 0 );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, -2.5f );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, -0.5f );
			} else {
				offset = AddIcarusLoopFixtureNumber( bytes, offset, -2 );
			}
			if ( timed ) {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, ID_WAIT, 1 );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, randomCount ? 0 : 250 );
			}
			offset						= AddIcarusRunFixtureText( bytes, offset, ID_USE, "gate" );
			offset						= AddIcarusLoopFixtureBlock( bytes, offset, ID_BLOCK_END, 0 );
			icarusRunFixture_t	fixture = { };
			icarusView_t		view;
			icarusTranslation_t result;
			testFile_t			output;
			char				failure[ 512 ];
			uint64_t			work = 2048;
			Check( view.Open( bytes, offset, bspSettings_t( ), mode != 0 ), "Negative LOOP fixture rejected" );
			if ( mode == 2 ) {
				Check( ArenaUseScript( view, result ) == timed, "Arena negative LOOP sleep admission" );
			}
			Check( WriteIcarusScriptWithRuns( view, "scenes/start", "negative", &output, result, failure, work,
											  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false,
											  mode == 2 ) == timed,
				   "Negative LOOP conversion must require a yield" );
			if ( !timed ) {
				continue;
			}
			output.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
			const char *body   = strstr( script, "while ( !!owner )" );
			if ( randomCount ) {
				const char *draw	 = strstr( script, "float jkxLoop8 = -2.5 + sys.random( 2 );" );
				const char *negative = draw ? strstr( draw, "if ( jkxLoop8 <= -1 ) { jkxLoop8 = -1; }" ) : NULL;
				const char *once   = negative ? strstr( negative, "else if ( jkxLoop8 < 1 ) { jkxLoop8 = 1; }" ) : NULL;
				const char *finite = once ? strstr( once, "else { jkxLoop8 = sys.floor( jkxLoop8 ); }" ) : NULL;
				body			   = finite ? strstr( finite, "while ( !!owner && jkxLoop8 != 0 )" ) : NULL;
				Check( body && strstr( body, "if ( jkxLoop8 > 0 ) { jkxLoop8 = jkxLoop8 - 1; }" ) &&
						   strstr( script, "sys.random( 1 );" ),
					   "Negative random LOOP lost routing draw, truncation or infinite sentinel" );
			}
			const char *wait = body ? strstr( body, randomCount ? "sys.jkxWaitMS( 0" : "sys.jkxWaitMS( 250" ) : NULL;
			Check( wait && strstr( wait, "owner.useNamedTarget(" ), "Negative LOOP lost WAIT before USE" );
		}
	}
}

static void TestAcademyDisplayHilt( ) {
	unsigned char bytes[ 256 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "actor" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_WEAPON" );
	offset					   = AddCameraFixtureText( bytes, offset, "WP_SABER" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_SABERACTIVE" );
	offset					   = AddCameraFixtureText( bytes, offset, "false" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_SABER1BLADEOFF" );
	const int blade			   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "hilt", &output, result ),
		   "cinematic display hilt translation" );
	output.bytes.Append( 0 );
	Check(
		strstr( reinterpret_cast<const char *>( output.bytes.Ptr( ) ), "owner.jkxCinematicHandProp( 1, \"saber\" )" ),
		"cinematic unlit hilt missing" );
	PutFloat( bytes + blade + 8, 1.0f );
	testFile_t individual;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "hilt", &individual, result ),
		   "blade-specific change rejected" );
	individual.bytes.Append( 0 );
	const char *commands = reinterpret_cast<const char *>( individual.bytes.Ptr( ) );
	Check( strstr( commands, "jkxSetActor( \"SET_SABER1BLADEOFF\", 1 )" ) &&
			   !strstr( commands, "owner.jkxCinematicHandProp" ),
		   "blade-specific change was treated as a display hilt" );
	PutFloat( bytes + blade + 8, 8.0f );
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && !WriteIcarusScript( view, "hilt", NULL, result ),
		   "out-of-range saber blade accepted" );
}

static void TestScriptedIgnition( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = 8;
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_SABERACTIVE" );
		offset = AddCameraFixtureText( bytes, offset, i ? "false" : "true" );
	}
	for ( int title = 0; title < 2; ++title ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), title != 0 ) &&
				   WriteIcarusScript( view, "ignite", &output, result ),
			   "SP scripted saber" );
		output.bytes.Append( 0 );
		const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *start  = strstr( script, "owner.jkxSetActor( \"SET_SABERACTIVE\", 1 )" );
		Check( start && strstr( start, "owner.jkxSetActor( \"SET_SABERACTIVE\", 0 )" ), "SP explicit blade state" );
	}
}

#include "CampaignForceRanksTest.inl"
#include "AcademyForceThrowTest.inl"

static void TestAcademyForcePull( ) {
	unsigned char bytes[ 192 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
	int			  offset	   = 8;
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_FORCE_PULL" );
		offset = AddCameraFixtureText( bytes, offset, i ? "false" : "true" );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "pull", &output, result ),
		   "Academy scripted pull" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *start  = strstr( script, "owner.jkxSetActor( \"SET_FORCE_PULL\", 1 )" );
	Check( start && strstr( start, "owner.jkxSetActor( \"SET_FORCE_PULL\", 0 )" ), "scripted pull cancellation" );
	testFile_t rejected;
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "pull", &rejected, result ),
		   "Academy forced pull leaked into Outcast" );
}

static void TestImmediateModelTask( ) {
	for ( int i = 0; i < 3; ++i ) {
		unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset	   = AddIcarusRunFixtureText( bytes, 8, 41, "belt" );
		offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "noise" );
		offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, i == 2 ? "SET_SOLID" : "SET_DISABLE_SHADER_ANIM" );
		offset = AddCameraFixtureText( bytes, offset, "true" );
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		offset = AddIcarusRunFixtureText( bytes, offset, 42, "belt" );
		offset = AddIcarusRunFixtureText( bytes, offset, 30, "push" );
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, offset, bspSettings_t( ), i != 1 ), "open immediate task" );
		Check( WriteIcarusScript( view, "belt", &output, result ), "brush task eligibility" );
		if ( i != 2 ) {
			output.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
			const char *noise  = strstr( script, "owner.useNamedTarget( \"noise\"" );
			const char *clock  = noise ? strstr( noise, "owner.jkxSetBrushFrame( 4, 1 )" ) : NULL;
			const char *call   = clock ? strstr( clock, "if ( !icarus_belt_task_8( owner, 0 )" ) : NULL;
			Check( call && strstr( call, "owner.useNamedTarget( \"push\"" ), "receiver task source order" );
		} else {
			output.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
			const char *order  = strstr( script, "jkxIcarusPlace( owner, \"script_solid_belt_8\", 1" );
			const char *call   = order ? strstr( order, "if ( !icarus_belt_task_8( owner, 0 )" ) : NULL;
			Check( call && strstr( call, "owner.useNamedTarget( \"push\"" ), "solid task waited before USE" );
		}
	}
}

static void TestModelPlayback( ) {
	for ( int academy = 0; academy <= 1; ++academy ) {
		for ( int mode = 4; mode <= 5; ++mode ) {
			unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
			int			  offset	   = 8;
			for ( int i = 0; i < 2; ++i ) {
				offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
				offset = AddCameraFixtureText( bytes, offset, mode == 4 ? "SET_DISABLE_SHADER_ANIM" : "SET_LOOP_ANIM" );
				offset = AddCameraFixtureText( bytes, offset, i ? "false" : "true" );
			}
			icarusView_t		view;
			icarusTranslation_t result;
			testFile_t			output;
			Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
					   WriteIcarusScript( view, "playback", &output, result ) &&
					   ArenaUseScript( view, result ) == ( academy && mode == 5 ),
				   "Only Academy loop orders may reach the arena warning callback" );
			output.bytes.Append( 0 );
			const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
			const char *on =
				strstr( script, mode == 4 ? "owner.jkxSetBrushFrame( 4, 1 )" : "owner.jkxSetBrushFrame( 5, 1 )" );
			Check( on && strstr( on, mode == 4 ? "owner.jkxSetBrushFrame( 4, 0 )" : "owner.jkxSetBrushFrame( 5, 0 )" ),
				   "model toggle order" );
		}
	}
}

static void TestAcademyFrameRange( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = 8;
	for ( int i = 0; i < 2; ++i ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, i ? "SET_ENDFRAME" : "SET_STARTFRAME" );
		offset = AddIcarusLoopFixtureNumber( bytes, offset, i ? 4.0f : 0.0f );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "frames", &output, result ),
		   "Academy scripted frame range" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *start  = strstr( script, "owner.jkxSetBrushFrame( 3, 0 )" );
	Check( start && strstr( start, "owner.jkxSetBrushFrame( 2, 4 )" ), "incorrect scripted frame order" );
}

static void TestCampaignSkipReplacement( ) {
	unsigned char bytes[ 512 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  end		   = 8;
	for ( const char *path : { "cinematics/leave", "NoNe", "cinematics/leave", "null" } ) {
		end = AddIcarusLoopFixtureBlock( bytes, end, ravenIcarus::ID_SET, 2 );
		end = AddCameraFixtureText( bytes, end, "SET_CINEMATIC_SKIPSCRIPT" );
		end = AddCameraFixtureText( bytes, end, path );
	}
	for ( bool academy : { false, true } ) {
		icarusView_t		view;
		icarusTranslation_t result;
		testFile_t			output;
		Check( view.Open( bytes, end, bspSettings_t( ), academy ) &&
				   WriteIcarusScript( view, "replace_skip", &output, result ),
			   "campaign skip replacement" );
		output.bytes.Append( 0 );
		const char *script	= reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		const char *install = "sys.jkxRegisterCinematicSkip( \"scripts/cinematics/leave.ibi\" )";
		const char *clear	= "sys.jkxRegisterCinematicSkip( \"\" )";
		const char *first	= strstr( script, install );
		const char *none	= first ? strstr( first, clear ) : NULL;
		const char *second	= none ? strstr( none, install ) : NULL;
		Check( second && strstr( second, clear ) && !strstr( script, "scripts/none.ibi" ),
			   "NONE and NULL must both clear an installed skip callback" );
	}
}

static void TestAcademySkipFlush( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "actor" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 20, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
	offset					   = AddCameraFixtureText( bytes, offset, "sound/null.wav" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 31, 0 );
	offset					   = AddIcarusRunFixtureText( bytes, offset, 30, "next" );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "skip", &output, result ),
		   "Academy skip dialogue cancellation" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *stop   = strstr( script, "owner.stopSound( 1, 0 )" );
	const char *flush  = stop ? strstr( stop, "owner.jkxFlushActor()" ) : NULL;
	Check( flush && strstr( flush, "\"next\"" ), "Academy FLUSH must retain the continuing sequence" );
}

static void TestIcarusAffectEntryFlush( ) {
	unsigned char bytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 19, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "booth_officer" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 31, 0 );
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "affect_entry", &output, result ),
		   "ICARUS affected actor could not flush its previous callbacks on entry" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	const char *affect = strstr( script, "void icarus_affect_entry_affect_8" );
	Check( affect != NULL && strstr( affect, "owner.jkxFlushActor();" ) != NULL,
		   "ICARUS affect did not emit the flush in the affected actor function" );
}

static void TestIcarusTimedBodyHold( ) {
	unsigned char bytes[ 192 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ANIM_BOTH" );
	offset					   = AddCameraFixtureText( bytes, offset, "BOTH_CONSOLE1" );
	const int hold			   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_ANIM_HOLDTIME_BOTH" );
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, 6000.0f );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			output;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "timed_body", &output, result ) &&
			   result.instructions == 2,
		   "ICARUS timed body animation pair did not translate" );
	output.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( script, "owner.playBodyAnim( \"BOTH_CONSOLE1\" ) || !owner.jkxSetActor( "
						   "\"SET_ANIM_HOLDTIME_BOTH\", 6000 )" ) != NULL &&
			   strstr( strstr( script, "owner.jkxSetActor( \"SET_ANIM_HOLDTIME_" ), "while ( !!owner" ) == NULL,
		   "ICARUS timed body animation must set its duration without blocking subsequent commands" );
	// Both campaign sequencers advance after SET. Only a task barrier waits.
	for ( int academy = 0; academy <= 1; ++academy ) {
		testFile_t single;
		Check( view.Open( bytes, hold, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScript( view, "body_wait", &single, result ) && result.instructions == 1,
			   "ICARUS standalone body animation did not translate" );
		single.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( single.bytes.Ptr( ) );
		const char *play = strstr( text, "owner.playBodyAnim( \"BOTH_CONSOLE1\" )" );
		Check( play && !strstr( play, "sys.waitFrame()" ) && !strstr( play, "owner.scriptedDone()" ),
			   "ICARUS animation wait inherited movement ownership or blocked asynchronous SET" );
	}
	PutFloat( bytes + offset - 4, 600001.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "timed_body", NULL, result ) &&
			   result.offset == hold,
		   "ICARUS accepted an out-of-bounds animation hold" );
}

static void TestIcarusLiteralRotation( ) {
	unsigned char bytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	const int	  marker	   = AddIcarusLoopFixtureBlock( bytes, 8, 22, 5 );
	int			  offset	   = AddIcarusLoopFixtureNumber( bytes, marker, 14.0f );
	PutInt( bytes + marker, 14 );
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
	const int roll = offset;
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, -90.0f );
	offset		   = AddIcarusLoopFixtureNumber( bytes, offset, 500.0f );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "literal_rotation", &file, result ),
		   "literal rotation translates" );
	file.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ),
				   "owner.jkxRotateMover( '0 0 -90000', 0.500 )" ) != NULL,
		   "literal rotation preserves source axis, sign and duration" );
	AddIcarusLoopFixtureNumber( bytes, roll, -3601.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "literal_rotation", NULL, result ) &&
			   result.offset == 8 && result.opcode == 22,
		   "out-of-bounds rotation is rejected with its source offset" );
}

static void TestIcarusArmMoverDispatchTasks( ) {
	for ( int mode = 0; mode < 2; ++mode ) {
		const bool	  rotate		= mode == 0;
		const char	 *task			= rotate ? "rotate" : "extend";
		unsigned char bytes[ 1024 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
		int			  offset		= AddIcarusLoopFixtureBlock( bytes, 8, 41, 1 );
		offset						= AddCameraFixtureText( bytes, offset, task );
		for ( int index = 0; index < ( rotate ? 2 : 1 ); ++index ) {
			offset			= AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
			offset			= AddCameraFixtureText( bytes, offset, rotate && index == 0 ? "arm" : "claw" );
			offset			= AddIcarusLoopFixtureNumber( bytes, offset, 56.0f );
			offset			= AddIcarusLoopFixtureBlock( bytes, offset, rotate ? 22 : 21, rotate ? 5 : 4 );
			const int token = offset;
			offset			= AddIcarusLoopFixtureNumber( bytes, offset, rotate ? 14.0f : 49.0f );
			PutInt( bytes + token, rotate ? 14 : 49 );
			if ( rotate ) {
				offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, 180.0f );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, 0.0f );
			} else {
				offset = AddCameraFixtureText( bytes, offset, "pod2_grab" );
				offset = AddIcarusLoopFixtureNumber( bytes, offset, 54.0f );
			}
			offset = AddIcarusLoopFixtureNumber( bytes, offset, rotate ? 4000.0f : 2000.0f );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		}
		offset	 = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		offset	 = AddIcarusLoopFixtureBlock( bytes, offset, 42, 1 );
		const int doName   = offset + 8;
		offset	 = AddCameraFixtureText( bytes, offset, task );
		offset	 = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
		const int waitName = offset + 8;
		offset	 = AddCameraFixtureText( bytes, offset, task );
		int tail = 0;
		if ( rotate ) {
			offset			  = AddIcarusLoopFixtureBlock( bytes, offset, 19, 2 );
			offset			  = AddCameraFixtureText( bytes, offset, "kyle" );
			offset			  = AddIcarusLoopFixtureNumber( bytes, offset, 55.0f );
			offset			  = AddIcarusRunFixtureText( bytes, offset, 41, "cold" );
			offset			  = AddIcarusLoopFixtureBlock( bytes, offset, 20, 2 );
			const int channel = offset;
			offset			  = AddCameraFixtureText( bytes, offset, "CHAN_VOICE" );
			PutInt( bytes + channel, 7 );
			offset = AddCameraFixtureText( bytes, offset, "sound/jan.wav" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
			offset = AddIcarusRunFixtureText( bytes, offset, 42, "cold" );
			offset = AddIcarusRunFixtureText( bytes, offset, 23, "cold" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 23, 1 );
			offset = AddIcarusLoopFixtureNumber( bytes, offset, 200.0f );
			tail   = offset + 17;
			offset = AddIcarusRunFixtureText( bytes, offset, 30, "trigger_extend" );
			offset = AddIcarusLoopFixtureBlock( bytes, offset, 25, 0 );
		}
		icarusView_t		 view;
		icarusTranslation_t	 result;
		testFile_t			 file;
		icarusVoiceFixture_t voice = { ICARUS_SOUND_DEFAULT, 0, false };
		Check( view.Open( bytes, offset ) &&
				   WriteIcarusScript( view, "arm_test", &file, result, TestIcarusVoiceSample, &voice ),
			   "authored arm mover dispatch task translates" );
		file.bytes.Append( 0 );
		const char *generated = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *claw	  = strstr( generated, "owner.jkxAffect( \"claw\"" );
		const char *arm		  = strstr( generated, "owner.jkxAffect( \"arm\"" );
		Check( claw != NULL && ( !rotate || ( arm != NULL && arm < claw ) ) &&
				   strstr( generated, "icarus_arm_test_task_8( owner, 1 )" ) != NULL &&
				   strstr( generated, rotate ? "jkxRotateMover( '0 180000 0', 4.000 )"
											 : "jkxMoveToTag( \"pod2_grab\", 2.000 )" ) != NULL,
			   "arm task preserves mover command and authored dispatch order" );
		if ( rotate ) {
			const char *wait	   = strstr( generated, "sys.jkxWaitMS( 200.000000000 );" );
			const char *activation = strstr( generated, "owner.useNamedTarget( \"trigger_extend\"" );
			Check( strstr( generated, "owner.jkxInsertAffect( \"kyle\"" ) != NULL && wait != NULL &&
					   activation != NULL && wait < activation && voice.calls == 1,
				   "Kyle continuation preserves the wait before enabling the extension trigger" );
			bytes[ tail ] = 'X';
			testFile_t differentActivation;
			Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "arm_test", &differentActivation, result,
																	TestIcarusVoiceSample, &voice ),
				   "Arm continuation rejected another activation target" );
			differentActivation.bytes.Append( 0 );
			generated = reinterpret_cast<const char *>( differentActivation.bytes.Ptr( ) );
			Check( strstr( generated, "owner.useNamedTarget( \"Xrigger_extend\"" ) &&
					   !strstr( generated, "owner.useNamedTarget( \"trigger_extend\"" ),
				   "Arm continuation changed the authored activation target" );
			bytes[ tail ] = 't';
		}
		bytes[ 25 ] = bytes[ doName ] = bytes[ waitName ] = 'X';
		testFile_t renamed;
		Check( view.Open( bytes, offset ) &&
				   WriteIcarusScript( view, "arm_test", &renamed, result, TestIcarusVoiceSample, &voice ),
			   "Renamed task could not dispatch nested mover affects" );
		renamed.bytes.Append( 0 );
		generated = reinterpret_cast<const char *>( renamed.bytes.Ptr( ) );
		Check( strstr( generated, rotate ? "owner.jkxBindTask( \"Xotate\", \"icarus_group_arm_test_8\" )"
										 : "owner.jkxBindTask( \"Xxtend\", \"icarus_group_arm_test_8\" )" ) &&
				   strstr( generated, "owner.jkxAffect( \"claw\"" ) &&
				   strstr( generated, "icarus_arm_test_task_8( owner, 1 )" ),
			   "Renamed task lost the exact binding, nested receiver or joined dispatch" );
	}
}

static void TestIcarusLiteralMoverZOffset( ) {
	unsigned char bytes[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_Z_OFFSET" );
	const int valueOffset	   = offset;
	offset					   = AddIcarusLoopFixtureNumber( bytes, offset, -128.0f );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset ) && WriteIcarusScript( view, "literal_z", &file, result ),
		   "literal SET_Z_OFFSET translates" );
	icarusInstruction_t op	   = { };
	bool				motion = false;
	Check( view.ReadInstruction( 8, op ) && view.BrushOwnerOperation( op, motion ) && motion,
		   "brush callback rejected SET_Z_OFFSET motion" );
	file.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ), "owner.jkxSetMoverZOffset( -128." ) != NULL,
		   "literal SET_Z_OFFSET lowers to the native mover event" );
	AddIcarusLoopFixtureNumber( bytes, valueOffset, -4097.0f );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "literal_z", NULL, result ) && result.offset == 8 &&
			   result.opcode == 26,
		   "out-of-bounds literal Z offset is rejected" );
}

static void TestIcarusView( ) {
	{
		// Bespin Platform runs USE before assigning the skip in cinematic22.
		unsigned char sequence[ 384 ] = { 73, 66, 73, 0, 195, 245, 200, 63 };
		int			  end			  = AddIcarusRunFixtureText( sequence, 8, ravenIcarus::ID_USE, "remove_npc" );
		for ( const char *path : { "cinematics/cinematic22_skip", "NULL", "scenes/other" } ) {
			end = AddIcarusLoopFixtureBlock( sequence, end, ravenIcarus::ID_SET, 2 );
			end = AddCameraFixtureText( sequence, end, "SET_CINEMATIC_SKIPSCRIPT" );
			end = AddCameraFixtureText( sequence, end, path );
		}
		icarusView_t		cinematic;
		icarusInstruction_t op;
		const char		   *skip = NULL;
		Check( cinematic.Open( sequence, end ) && cinematic.ReadInstruction( 8, op ) &&
				   CollectSkipJK2( cinematic, op, skip ) && !skip && cinematic.ReadInstruction( 36, op ) &&
				   CollectSkipJK2( cinematic, op, skip ) && cinematic.ReadInstruction( op.nextOffset, op ) &&
				   CollectSkipJK2( cinematic, op, skip ) && skip && !strcmp( skip, "cinematics/cinematic22_skip" ) &&
				   cinematic.ReadInstruction( op.nextOffset, op ) && !CollectSkipJK2( cinematic, op, skip ),
			   "Late Outcast skip was lost, cleared from the registry or overwritten" );
	}
	const unsigned char bytes[] = {
		73, 66, 73, 0,	 195, 245, 200, 63, 32,	 0,	  0,   0,  1,	0,	 0,	  0,   0, 4, 0, 0, 0, 9,
		0,	0,	0,	112, 97,  116, 104, 47, 111, 110, 101, 0,  26,	0,	 0,	  0,   2, 0, 0, 0, 0, 4,
		0,	0,	0,	10,	 0,	  0,   0,	85, 115, 101, 115, 99, 114, 105, 112, 116, 0, 7, 0, 0, 0, 9,
		0,	0,	0,	112, 97,  116, 104, 47, 116, 119, 111, 0,  50,	0,	 0,	  0,   0, 0, 0, 0, 0 };
	icarusView_t view;
	Check( view.Open( bytes, sizeof( bytes ) ) && view.Count( ) == 3, "valid ICARUS did not open" );
	icarusInstruction_t block;
	if ( !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, block ) ) {
		Check( false, "missing first ICARUS instruction" );
		return;
	}
	const char *reference = view.LiteralDependency( block );
	Check( block.opcode == 32 && reference != NULL && strcmp( reference, "path/one" ) == 0,
		   "ICARUS literal run dependency lost" );
	Check( view.ReadInstruction( block.nextOffset, block ) && block.opcode == 26, "ICARUS SET not retained" );
	reference = view.LiteralDependency( block );
	Check( reference != NULL && strcmp( reference, "path/two" ) == 0, "ICARUS callback dependency lost" );
	Check( !view.Open( bytes, sizeof( bytes ) - 1 ) && view.Error( ) == ICARUS_BAD_BLOCK && view.Count( ) == 0 &&
			   !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, block ),
		   "truncated ICARUS exposed validated data" );
	unsigned char malformed[ sizeof( bytes ) ];
	memcpy( malformed, bytes, sizeof( bytes ) );
	malformed[ 25 ] = 0;
	Check( !view.Open( malformed, sizeof( malformed ) ) && view.Error( ) == ICARUS_BAD_MEMBER &&
			   view.ErrorOffset( ) == 17,
		   "ICARUS embedded string terminator or offset was missed" );
	bspSettings_t limits;
	limits.maximumReferences = 8;
	Check( !view.Open( bytes, sizeof( bytes ), limits ) && view.Error( ) == ICARUS_LIMIT,
		   "ICARUS work budget ignored" );
	limits			 = bspSettings_t( );
	int remaining	 = 1;
	limits.cancelled = Cancel;
	limits.context	 = &remaining;
	Check( !view.Open( bytes, sizeof( bytes ), limits ) && view.Error( ) == ICARUS_CANCELLED,
		   "ICARUS cancellation ignored" );

	const unsigned char simple[] = {
		73,	 66, 73,  0,   195, 245, 200, 63, 30, 0, 0, 0, 1, 0, 0, 0, 0, 4, 0, 0, 0, 11, 0, 0, 0, 109, 111, 117, 115,
		101, 95, 100, 111, 111, 114, 0,	  23, 0,  0, 0, 1, 0, 0, 0, 0, 6, 0, 0, 0, 4, 0,  0, 0, 0, 64,	156, 68 };
	icarusTranslation_t translation;
	testFile_t			nativeScript;
	Check( view.Open( simple, sizeof( simple ) ) && WriteIcarusScript( view, "simple", &nativeScript, translation ) &&
			   translation.instructions == 2,
		   "supported ICARUS script could not translate" );
	nativeScript.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( nativeScript.bytes.Ptr( ) );
	Check( strstr( text, "owner.useNamedTarget( \"mouse_door\", \"simple:8\" );" ) != NULL &&
			   !strstr( text, "scriptEvent " ) && strstr( text, "sys.jkxWaitMS( 1250.000000000 );" ) != NULL,
		   "translated USE target, source offset or WAIT units changed" );
	testFile_t unsupported;
	Check( view.Open( bytes, sizeof( bytes ) ) &&
			   !WriteIcarusScript( view, "unsupported", &unsupported, translation ) && translation.offset == 8 &&
			   translation.opcode == 32,
		   "unsupported ICARUS instruction did not fail with its source offset" );
}

static void TestIcarusUseScriptSwitch( ) {
	unsigned char bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int			  offset	   = AddIcarusLoopFixtureBlock( bytes, 8, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_USESCRIPT" );
	offset					   = AddCameraFixtureText( bytes, offset, "NULL" );
	const int alternate		   = offset;
	offset					   = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
	offset					   = AddCameraFixtureText( bytes, offset, "SET_USESCRIPT" );
	const int path			   = offset;
	offset					   = AddCameraFixtureText( bytes, offset, "scenes/end" );
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	unsigned char		child[ 128 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int					end			 = AddIcarusLoopFixtureBlock( child, 8, 26, 2 );
	end								 = AddCameraFixtureText( child, end, "SET_USESCRIPT" );
	end								 = AddCameraFixtureText( child, end, "scenes/start" );
	icarusRunFixture_t fixture		 = { child, end, 0 };
	char			   failure[ 512 ];
	uint64_t		   work = 4096;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "usescript", &file, result, failure, work,
										  LoadIcarusRunFixture, &fixture ) &&
			   fixture.loads == 1,
		   "Outcast deferred use pair did not link" );
	file.bytes.Append( 0 );
	const char *script = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"\" )" ) &&
			   strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"icarus_usescript_run_1\" )" ) &&
			   strstr( script, "owner.jkxSetScriptField( \"SET_USESCRIPT\", \"icarus_usescript\" )" ),
		   "SET_USESCRIPT did not clear or replace the receiver's future use" );
	bytes[ path + 8 ] = 'x';
	Check( view.Open( bytes, offset ) &&
			   !WriteIcarusScriptWithRuns( view, "scenes/start", "usescript", NULL, result, failure, work,
										   LoadIcarusRunFixture, &fixture ) &&
			   result.offset == alternate && result.opcode == 26,
		   "unbound SET_USESCRIPT path is rejected" );
	bytes[ path + 8 ] = 's';
	fixture.loads	  = 0;
	work			  = 4096;
	testFile_t		   pair;
	testFile_t		   runner;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) &&
			   WriteIcarusScriptWithRuns( view, "scenes/start", "toggle", &runner, result, failure, work,
										  LoadIcarusRunFixture, &fixture, NULL, NULL, false, false, true ),
		   "arena runner could not bind a deferred handler" );
	runner.bytes.Append( 0 );
	const char *commands = reinterpret_cast<const char *>( runner.bytes.Ptr( ) );
	Check( strstr( commands, "jkxSetScriptField( \"SET_USESCRIPT\", \"jk3::icarus_toggle_run_1\" )" ) &&
			   strstr( commands, "jkxSetScriptField( \"SET_USESCRIPT\", \"jk3::icarus_toggle\" )" ) &&
			   !strstr( commands, "icarus_toggle( owner );" ),
		   "runner switch invoked the callback immediately" );
	fixture.loads = 0;
	work		  = 4096;
	Check( WriteIcarusScriptWithRuns( view, "scenes/start", "toggle", &pair, result, failure, work,
									  LoadIcarusRunFixture, &fixture, NULL, NULL, false, true ) &&
			   fixture.loads == 1,
		   "deferred switch pair treated as recursive RUN" );
	pair.bytes.Append( 0 );
	script = reinterpret_cast<const char *>( pair.bytes.Ptr( ) );
	Check( strstr( script, "owner.setKey( \"function\", \"jk3::icarus_toggle_run_1\" )" ) &&
			   strstr( script, "owner.setKey( \"function\", \"jk3::icarus_toggle\" )" ) &&
			   !strstr( script, "icarus_toggle( owner );" ),
		   "model switch should rebind the next use without calling it" );

	// SET and RUN share a canonical callee, but only RUN executes it inline.
	offset		   = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
	offset		   = AddCameraFixtureText( bytes, offset, "SET_AWAKESCRIPT" );
	offset		   = AddCameraFixtureText( bytes, offset, "scenes/end" );
	offset		   = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_RUN, "scripts/scenes/end.ibi" );
	end			   = AddIcarusLoopFixtureBlock( child, 8, ravenIcarus::ID_SET, 2 );
	end			   = AddCameraFixtureText( child, end, "SET_ANGERSCRIPT" );
	fixture.length = AddCameraFixtureText( child, end, "scenes/start" );
	for ( int academy = 0; academy <= 1; ++academy ) {
		fixture.loads = 0;
		work		  = 4096;
		testFile_t nested;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "nested", &nested, result, failure, work,
											  LoadIcarusRunFixture, &fixture ) &&
				   fixture.loads == 1,
			   "Mixed SET/RUN dependency closure failed to deduplicate a callback" );
		nested.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( nested.bytes.Ptr( ) );
		Check( strstr( text, academy ? "owner.setKey( \"awakescript\", \"jk3::icarus_nested_run_1\" )"
									 : "owner.setKey( \"awakescript\", \"icarus_nested_run_1\" )" ) &&
				   strstr( text, academy ? "owner.setKey( \"anger_function\", \"jk3::icarus_nested\" )"
										 : "owner.setKey( \"anger_function\", \"icarus_nested\" )" ) &&
				   strstr( text, "icarus_nested_run_1( owner );" ) && !strstr( text, "icarus_nested( owner );" ),
			   "Mixed SET/RUN changed title namespace or invoked the deferred parent" );
	}
	// Installing a deferred FLUSH leaves the caller intact. Reaching the
	// same command through RUN discards the caller's remaining commands.
	offset		   = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
	offset		   = AddCameraFixtureText( bytes, offset, "SET_ANGERSCRIPT" );
	offset		   = AddCameraFixtureText( bytes, offset, "scenes/end" );
	offset		   = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_USE, "caller_tail" );
	end			   = AddIcarusLoopFixtureBlock( child, 8, ravenIcarus::ID_FLUSH, 0 );
	fixture.length = AddIcarusRunFixtureText( child, end, ravenIcarus::ID_USE, "child_tail" );
	fixture.loads  = 0;
	work		   = 4096;
	testFile_t fresh;
	Check( view.Open( bytes, offset ) &&
			   WriteIcarusScriptWithRuns( view, "scripts/scenes/start.ibi", "fresh", &fresh, result, failure, work,
										  LoadIcarusRunFixture, &fixture ),
		   "A deferred FLUSH must start as a fresh callback" );
	fresh.bytes.Append( 0 );
	script = reinterpret_cast<const char *>( fresh.bytes.Ptr( ) );
	Check( strstr( script, "owner.useNamedTarget( \"caller_tail\"" ), "Installing FLUSH ended its caller" );

	offset = AddIcarusRunFixtureText( bytes, 8, ravenIcarus::ID_RUN, "scenes/end" );
	offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_USE, "caller_tail" );
	for ( int academy = 0; academy <= 1; ++academy ) {
		work = 4096;
		testFile_t immediate;
		Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
				   WriteIcarusScriptWithRuns( view, "scenes/start", "immediate", &immediate, result, failure, work,
											  LoadIcarusRunFixture, &fixture ),
			   "Campaign RUN rejected a child FLUSH" );
		immediate.bytes.Append( 0 );
		script			  = reinterpret_cast<const char *>( immediate.bytes.Ptr( ) );
		const char *flush = strstr( script, "owner.jkxFlushActor()" );
		Check( flush && strstr( flush, "owner.useNamedTarget( \"child_tail\"" ) && !strstr( script, "\"caller_tail\"" ),
			   "Campaign FLUSH discarded the reached sequence or resumed its caller" );
	}

	// A stored behavior is not executed by the assigning entity. An
	// immediate RUN of the same program inherits that entity as owner.
	end			   = AddIcarusLoopFixtureBlock( child, 8, ravenIcarus::ID_SET, 2 );
	end			   = AddCameraFixtureText( child, end, "SET_Z_OFFSET" );
	fixture.length = AddIcarusLoopFixtureNumber( child, end, -128.0f );
	for ( int academy = 0; academy <= 1; ++academy ) {
		for ( int run = 0; run <= 1; ++run ) {
			offset = AddIcarusLoopFixtureBlock( bytes, 8, ravenIcarus::ID_SET, 2 );
			offset = AddCameraFixtureText( bytes, offset, "SET_AWAKESCRIPT" );
			offset = AddCameraFixtureText( bytes, offset, "scenes/end" );
			if ( run ) {
				offset = AddIcarusRunFixtureText( bytes, offset, ravenIcarus::ID_RUN, "scenes/end" );
			}
			work = 4096;
			testFile_t linked;
			Check( view.Open( bytes, offset, bspSettings_t( ), academy != 0 ) &&
					   WriteIcarusScriptWithRuns( view, "scenes/start", "moving", &linked, result, failure, work,
												  LoadIcarusRunFixture, &fixture ) &&
					   result.ownerMotion == ( run != 0 ),
				   "Inherited RUN motion must be distinct from deferred behavior motion" );
		}
	}
}

// Resolve a safe shader name for translation probes without requiring a staged sound bank.
static bool InspectIcarusSound( const char *sample, int offset, icarusSoundMode_t, char ( &path )[ 128 ],
								void *context ) {
	if ( !sample || !sample[ 0 ] ) {
		return false;
	}
	const bool academy = !context || *static_cast<const bool *>( context );
	idStr::snPrintf( path, sizeof( path ), "sound/%s/fixture_cue_%d", academy ? "jk3" : "jk2", offset );
	return true;
}

static bool LoadModelProgram( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	char	  name[ 1024 ];
	const int length = idStr::snPrintf( name, sizeof( name ), "%s/%s", static_cast<const char *>( context ), path );
	if ( length < 0 || length >= int( sizeof( name ) ) ) {
		return false;
	}
	FILE *file = fopen( name, "rb" );
	if ( !file ) {
		return false;
	}
	bytes.SetNum( maximumBytes + 1 );
	const int  count = int( fread( bytes.Ptr( ), 1, bytes.Num( ), file ) );
	const bool ok	 = count <= maximumBytes && !ferror( file );
	fclose( file );
	bytes.SetNum( count );
	return ok;
}

static int InspectModelCallback( char *base, const char *path ) {
	char				  source[ 512 ];
	idList<unsigned char> bytes;
	icarusView_t		  view;
	if ( !CanonicalIcarusPath( path, source ) || !LoadModelProgram( source, bytes, icarusView_t::MAX_BYTES, base ) ||
		 !view.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), true ) ) {
		return 2;
	}
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 16 * 1024 * 1024;
	testFile_t			output;
	if ( !WriteIcarusScriptWithRuns( view, source, "prop_use", &output, result, failure, work, LoadModelProgram, base,
									 InspectIcarusSound, NULL, false, true ) ) {
		fprintf( stderr, "%s: opcode %u at byte %d\n", failure, result.opcode, result.offset );
		return 1;
	}
	printf( "%s: %d linked instructions\n", source, result.instructions );
	return 0;
}

static int InspectIcarus( const char *name, bool translate = false, bool academy = false, bool withSounds = false,
						  bool emit = false ) {
	FILE *file = fopen( name, "rb" );
	if ( file == NULL ) {
		return 2;
	}
	idList<unsigned char> bytes;
	bytes.SetNum( icarusView_t::MAX_BYTES + 1 );
	const int  length	 = int( fread( bytes.Ptr( ), 1, size_t( bytes.Num( ) ), file ) );
	const bool readError = ferror( file ) != 0;
	fclose( file );
	icarusView_t view;
	if ( readError || !view.Open( bytes.Ptr( ), length, bspSettings_t( ), academy ) ) {
		fprintf( stderr, "ICARUS error %d at byte %d\n", int( view.Error( ) ), view.ErrorOffset( ) );
		return 1;
	}
	if ( translate ) {
		icarusTranslation_t result;
		testFile_t			output;
		if ( !WriteIcarusScript( view, "probe", emit ? &output : NULL, result, withSounds ? InspectIcarusSound : NULL,
								 &academy ) ) {
			fprintf( stderr, "%s: translation stopped at byte %d\n", name, result.offset );
			return 1;
		}
		if ( emit ) {
			return fwrite( output.bytes.Ptr( ), 1, output.bytes.Num( ), stdout ) == size_t( output.bytes.Num( ) ) ? 0
																												  : 1;
		}
	}
	printf( "%d\n", view.Count( ) );
	return 0;
}

static void TestGlmView( const glaView_t &skeleton, const glaView_t &rotatedSkeleton,
						 const glaView_t &scaledSkeleton ) {
	unsigned char data[ 496 ] = { };
	PutInt( data, 0x4d474c32 );
	PutInt( data + 4, 6 );
	memcpy( data + 72, "models/root", 12 );
	PutInt( data + 140, 1 );
	PutInt( data + 144, 1 );
	PutInt( data + 148, 312 );
	PutInt( data + 152, 1 );
	PutInt( data + 156, 168 );
	PutInt( data + 160, sizeof( data ) );
	PutInt( data + 164, 4 );
	memcpy( data + 168, "body", 5 );
	memcpy( data + 236, "models/body", 12 );
	PutInt( data + 304, -1 );
	PutInt( data + 312, 184 );
	PutInt( data + 316, 4 );
	unsigned char *surface = data + 320;
	PutInt( surface + 8, -320 );
	PutInt( surface + 12, 3 );
	PutInt( surface + 16, 40 );
	PutInt( surface + 20, 1 );
	PutInt( surface + 24, 160 );
	PutInt( surface + 28, 1 );
	PutInt( surface + 32, 172 );
	PutInt( surface + 36, 176 );
	PutInt( surface + 164, 1 );
	PutInt( surface + 168, 2 );
	PutFloat( surface + 52, 3.0f );
	glmView_t	 view;
	glmSurface_t mesh;
	glmVertex_t	 vertex;
	uint32_t	 triangle[ 3 ];
	Check( view.Open( data, sizeof( data ), skeleton ) && view.LodCount( ) == 1 && view.ReadSurface( 0, mesh ) &&
			   strcmp( mesh.name, "body" ) == 0 && mesh.vertices == 3 && view.ReadVertex( 0, 0, vertex ) &&
			   vertex.position[ 0 ] == 3.0f && vertex.weightCount == 1 && vertex.bones[ 0 ] == 0 &&
			   vertex.weights[ 0 ] == 1.0f && view.ReadTriangle( 0, 0, triangle ) && triangle[ 1 ] == 1 &&
			   triangle[ 2 ] == 2,
		   "valid GLM geometry or bone weights were rejected" );
	glmView_t scaled;
	Check( scaled.Open( data, sizeof( data ), scaledSkeleton ) && scaled.ReadVertex( 0, 0, vertex ) &&
			   vertex.position[ 0 ] == 6.0f && vertex.weights[ 0 ] == 1.0f,
		   "mesh did not inherit uniform skeleton scale" );
	unsigned char levels[ sizeof( data ) + 184 ];
	memcpy( levels, data, sizeof( data ) );
	memcpy( levels + sizeof( data ), data + 312, 184 );
	PutInt( levels + 144, 2 );
	PutInt( levels + 160, sizeof( levels ) );
	PutInt( levels + sizeof( data ) + 16, -int( sizeof( data ) + 8 ) );
	PutFloat( levels + sizeof( data ) + 60, 7.0f );
	glmView_t alternate;
	Check( alternate.Open( levels, sizeof( levels ), skeleton ) && alternate.SelectLod( 10 ) &&
			   alternate.ReadVertex( 0, 0, vertex ) && vertex.position[ 0 ] == 7.0f && !alternate.SelectLod( -1 ) &&
			   alternate.ReadVertex( 0, 0, vertex ) && vertex.position[ 0 ] == 7.0f && alternate.SelectLod( 0 ) &&
			   alternate.ReadVertex( 0, 0, vertex ) && vertex.position[ 0 ] == 3.0f,
		   "GLM trace LOD selection or display LOD restoration failed" );
	testFile_t md5;
	Check( WriteMd5Mesh( md5, view, skeleton ), "validated GLM failed MD5 mesh export" );
	md5.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( md5.bytes.Ptr( ) );
	Check( strstr( text, "numJoints 2\nnumMeshes 1" ) != NULL && strstr( text, "\"root\" 0" ) != NULL &&
			   strstr( text, "tri 0 0 1 2" ) != NULL && strstr( text, "weight 0 1 1 ( 3 0 0 )" ) != NULL,
		   "MD5 mesh lost the native joint order, weight offset or winding" );
	idList<ravenSkinEntry_t> skin;
	skin.Append( { "BODY", "models/body_red.tga" } );
	Check( RavenSurfaceShader( mesh, skin ) != NULL &&
			   strcmp( RavenSurfaceShader( mesh, skin ), "models/body_red.tga" ) == 0,
		   "Raven skin override lost case-insensitive surface binding" );
	const char *bound[] = { "textures/jk2/body_red/material" };
	testFile_t	skinned;
	Check( WriteMd5Mesh( skinned, view, skeleton, bspSettings_t( ), bound ), "material-bound MD5 export failed" );
	skinned.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( skinned.bytes.Ptr( ) ),
				   "name \"body\"\nshader \"textures/jk2/body_red/material\"" ) != NULL,
		   "MD5 lost the original hit surface name or its independently bound skin" );
	skin.Append( { "body", "*off" } );
	bool hidden = false;
	Check( RavenSurfaceShader( mesh, skin, &hidden ) == NULL && hidden, "Raven skin *off did not hide the surface" );
	glmSurface_t cap = mesh;
	cap.shader[ 0 ]	 = 0;
	skin.Clear( );
	Check( RavenSurfaceShader( cap, skin, &hidden ) == NULL && !hidden, "Missing cap shader treated as explicit *off" );
	skin.Append( { "other", "models/other.tga" } );
	const char *unlisted = RavenSurfaceShader( cap, skin, &hidden, "_default" );
	Check( unlisted && !strcmp( unlisted, "_default" ) && !hidden, "Unlisted Academy surface lost default shader" );
	skin.Append( { "body", "*off" } );
	Check( !RavenSurfaceShader( cap, skin, &hidden, "_default" ) && hidden, "Disabled cap became visible" );
	testFile_t anim;
	Check( WriteMd5Anim( anim, view, skeleton, 0, 1, 20 ), "valid GLA frame failed MD5 animation export" );
	anim.bytes.Append( 0 );
	const char *animation = reinterpret_cast<const char *>( anim.bytes.Ptr( ) );
	Check( strstr( animation, "numFrames 1\nnumJoints 2\nframeRate 20" ) != NULL &&
			   strstr( animation, "\"root\" 0 63 0" ) != NULL && strstr( animation, "frame 0 {\n0 1 0 " ) != NULL,
		   "MD5 animation lost hierarchy or transformed translation" );
	testFile_t locomotion;
	Check( WriteMd5Anim( locomotion, view, skeleton, 0, 1, 20, bspSettings_t( ), 55.0f ),
		   "MD5 root motion clip failed export" );
	locomotion.bytes.Append( 0 );
	const char *moving = reinterpret_cast<const char *>( locomotion.bytes.Ptr( ) );
	Check( strstr( moving, "numAnimatedComponents 7" ) != NULL && strstr( moving, "\"origin\" -1 1 0" ) != NULL &&
			   strstr( moving, "\"root\" 0 63 1" ) != NULL,
		   "MD5 root translation overlapped the source joint components" );
	testFile_t cycle;
	Check( WriteMd5Anim( cycle, view, skeleton, 0, 1, 20, bspSettings_t( ), 55.0f, false, 0, true ),
		   "MD5 cycle export failed" );
	cycle.bytes.Append( 0 );
	const char *closed = reinterpret_cast<const char *>( cycle.bytes.Ptr( ) );
	Check( strstr( closed, "numFrames 2\n" ) && strstr( closed, "frame 1 {\n2.75\n0 1 0 " ),
		   "MD5 cycle must repeat the opening pose one root step beyond the last key" );
	testFile_t invalidClip;
	Check( !WriteMd5Anim( invalidClip, view, skeleton, 1, 1, 20 ) && invalidClip.bytes.Num( ) == 0,
		   "MD5 animation accepted a clip beyond the GLA bank" );
	ravenRigidTag_t tag;
	Check( !ReadRavenRigidTag( view, skeleton, 0, tag ) && tag.bone == -1, "A GLM draw surface was accepted as a tag" );
	unsigned char originalMesh[ sizeof( data ) ];
	memcpy( originalMesh, data, sizeof( data ) );
	PutInt( data + 232, 1 );
	PutFloat( surface + 52, 4.0f );
	PutFloat( surface + 84, 5.0f );
	PutFloat( surface + 88, 4.0f );
	PutFloat( surface + 116, 1.0f );
	Check( view.Open( data, sizeof( data ), rotatedSkeleton ) && ReadRavenRigidTag( view, rotatedSkeleton, 0, tag ) &&
			   tag.bone == 0 && tag.origin[ 0 ] == 0.0 && tag.origin[ 1 ] == 1.0 && tag.origin[ 2 ] == 0.0 &&
			   tag.axis[ 0 ][ 1 ] == -1.0 && tag.axis[ 1 ][ 0 ] == 1.0 && tag.axis[ 2 ][ 2 ] == 1.0,
		   "GLM tag lost its authored frame or native joint-local transform" );
	PutInt( data + 232, 0 );
	Check( view.Open( data, sizeof( data ), rotatedSkeleton ) &&
			   ReadRavenRigidSurfaceBolt( view, rotatedSkeleton, 0, tag ) && tag.bone == 0 && tag.origin[ 1 ] == 1.0 &&
			   tag.axis[ 0 ][ 1 ] == -1.0 && tag.axis[ 1 ][ 0 ] == 1.0 &&
			   !ReadRavenRigidTag( view, rotatedSkeleton, 0, tag ),
		   "A rigid visible pod must support an explicit surface bolt without becoming a tag" );
	PutInt( data + 232, 1 );
	PutInt( surface + 168, 1 );
	Check( view.Open( data, sizeof( data ), rotatedSkeleton ) && !ReadRavenRigidTag( view, rotatedSkeleton, 0, tag ) &&
			   tag.bone == -1,
		   "GLM tag accepted repeated triangle indices or exposed stale output" );
	PutInt( surface + 168, 2 );
	PutFloat( surface + 88, 0.0f );
	Check( view.Open( data, sizeof( data ), rotatedSkeleton ) && !ReadRavenRigidTag( view, rotatedSkeleton, 0, tag ),
		   "GLM tag accepted collinear vertices" );
	memcpy( data, originalMesh, sizeof( data ) );
	PutInt( surface + 172, 1 );
	Check( !view.Open( data, sizeof( data ), skeleton ) && view.SurfaceCount( ) == 0,
		   "GLM invalid bone reference exposed geometry" );
	PutInt( surface + 172, 0 );
	PutInt( surface + 40 + 24, 1 );
	Check( !view.Open( data, sizeof( data ), skeleton ), "GLM packed weight accepted an absent reference" );
	PutInt( surface + 40 + 24, 0 );
	glaView_t rigidSkeleton;
	glaBone_t root;
	glaPose_t pose;
	Check( rigidSkeleton.OpenDefault( ) && rigidSkeleton.BoneCount( ) == 1 && rigidSkeleton.FrameCount( ) == 1 &&
			   rigidSkeleton.ReadBone( 0, root ) && root.parent == -1 && root.bind[ 0 ][ 0 ] == 1.0f &&
			   root.inverseBind[ 2 ][ 2 ] == 1.0f && rigidSkeleton.ReadLocalPose( 0, 0, pose ) &&
			   pose.rotation[ 0 ] == 1.0f && pose.translation[ 2 ] == 0.0f &&
			   !rigidSkeleton.ReadLocalPose( 1, 0, pose ),
		   "built-in GLA did not expose one identity root and frame" );
	Check( !view.Open( data, sizeof( data ), rigidSkeleton ), "built-in GLA paired with an external-bank GLM" );
	memset( data + 72, 0, 64 );
	memcpy( data + 72, "*default", sizeof( "*default" ) );
	Check( !view.Open( data, sizeof( data ), skeleton ), "external GLA paired with a built-in-bank GLM" );
	testFile_t rigid;
	Check( view.Open( data, sizeof( data ), rigidSkeleton ) && WriteMd5Mesh( rigid, view, rigidSkeleton ),
		   "built-in-bank GLM failed MD5 mesh export" );
	rigid.bytes.Append( 0 );
	const char *rigidMesh = reinterpret_cast<const char *>( rigid.bytes.Ptr( ) );
	Check( strstr( rigidMesh, "numJoints 2" ) != NULL &&
			   strstr( rigidMesh, "\"ModView internal default\" 0" ) != NULL &&
			   strstr( rigidMesh, "numtris 1" ) != NULL,
		   "built-in-bank GLM mesh lost the root or visible triangle" );
	const char *sourceAnimation = glmView_t::SourceAnimation( data, sizeof( data ) );
	Check( !glmView_t::SourceAnimation( data, 100 ) && sourceAnimation && !strcmp( sourceAnimation, "*default" ),
		   "GLM dependency lookup did not validate the header before returning the skeleton" );
	PutFloat( surface + 56, 4.0f );
	PutFloat( surface + 60, 5.0f );
	const float ghoulScale[] = { 2, 3, 4 };
	testFile_t	scaledProp;
	Check( WriteMd5Mesh( scaledProp, view, rigidSkeleton, bspSettings_t( ), NULL, false, ghoulScale ),
		   "nonuniform Ghoul2 prop conversion failed" );
	scaledProp.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( scaledProp.bytes.Ptr( ) ), "weight 0 1 1 ( 9 8 20 )" ) != NULL &&
			   view.ReadVertex( 0, 0, vertex ) && vertex.position[ 0 ] == 3 && vertex.position[ 1 ] == 4 &&
			   vertex.position[ 2 ] == 5,
		   "Ghoul2 prop did not scale along the final model axes or modified the source pose" );
	bspSettings_t noWork;
	noWork.maximumReferences = 0;
	Check( !rigidSkeleton.OpenDefault( noWork ) && rigidSkeleton.BoneCount( ) == 0,
		   "rejected built-in GLA exposed stale skeleton state" );
}

static void TestGlaView( ) {
	unsigned char data[ 293 ] = { };
	PutInt( data, 0x41474c32 );
	PutInt( data + 4, 6 );
	PutFloat( data + 72, 1.0f );
	PutInt( data + 76, 1 );
	PutInt( data + 80, 276 );
	PutInt( data + 84, 1 );
	PutInt( data + 88, 279 );
	PutInt( data + 92, 104 );
	PutInt( data + 96, sizeof( data ) );
	PutInt( data + 100, 4 );
	memcpy( data + 104, "root", 5 );
	PutInt( data + 172, -1 );
	for ( int row = 0; row < 3; ++row ) {
		PutFloat( data + 176 + row * 20, 1.0f );
		PutFloat( data + 224 + row * 20, 1.0f );
	}
	const unsigned int values[] = { 49149, 32766, 32766, 32766, 32832, 32768, 32768 };
	for ( int i = 0; i < 7; ++i ) {
		data[ 279 + i * 2 ] = static_cast<unsigned char>( values[ i ] );
		data[ 280 + i * 2 ] = static_cast<unsigned char>( values[ i ] >> 8 );
	}
	glaView_t view;
	glaBone_t bone;
	glaPose_t pose;
	Check( view.Open( data, sizeof( data ) ) && view.BoneCount( ) == 1 && view.FrameCount( ) == 1 &&
			   view.ReadBone( 0, bone ) && strcmp( bone.name, "root" ) == 0 && bone.parent == -1 &&
			   view.ReadLocalPose( 0, 0, pose ) && pose.rotation[ 0 ] == 1.0f && pose.translation[ 0 ] == 1.0f,
		   "valid GLA skeleton or compressed pose was rejected" );
	glaView_t scaled;
	Check( !scaled.Open( data, sizeof( data ), bspSettings_t( ), 0.0f ) &&
			   scaled.Open( data, sizeof( data ), bspSettings_t( ), 2.0f ) && scaled.ReadLocalPose( 0, 0, pose ) &&
			   pose.rotation[ 0 ] == 1.0f && pose.translation[ 0 ] == 2.0f,
		   "scaled GLA translation or rotation changed" );
	testFile_t unsupportedAF;
	Check( !WriteRavenHumanoidAF( unsupportedAF, view, "fixture" ) && unsupportedAF.bytes.Num( ) == 0,
		   "Single-bone GLA published an unsupported humanoid AF" );
	unsigned char rotatedData[ sizeof( data ) ];
	memcpy( rotatedData, data, sizeof( data ) );
	const float bind[ 12 ]		  = { 0, -1, 0, 2, 1, 0, 0, 0, 0, 0, 1, 0 };
	const float inverseBind[ 12 ] = { 0, 1, 0, 0, -1, 0, 0, 2, 0, 0, 1, 0 };
	for ( int i = 0; i < 12; ++i ) {
		PutFloat( rotatedData + 176 + i * 4, bind[ i ] );
		PutFloat( rotatedData + 224 + i * 4, inverseBind[ i ] );
	}
	glaView_t rotated;
	Check( rotated.Open( rotatedData, sizeof( rotatedData ) ), "Rotated GLA tag fixture was rejected" );
	TestGlmView( view, rotated, scaled );
	Check( scaled.Open( rotatedData, sizeof( rotatedData ), bspSettings_t( ), 2.0f ) && scaled.ReadBone( 0, bone ) &&
			   bone.bind[ 0 ][ 3 ] == 4 && bone.inverseBind[ 1 ][ 3 ] == 4 && bone.bind[ 0 ][ 1 ] == -1,
		   "uniform scale lost the inverse bind or changed rotation" );
	int unsupportedParents[ glaView_t::MAX_BONES ];
	Check( !RavenHumanoidParents( view, unsupportedParents ), "Anatomical export accepted a non-humanoid skeleton" );
	bspSettings_t limits;
	limits.maximumReferences = 0;
	Check( !view.Open( data, sizeof( data ), limits ) && view.BoneCount( ) == 0 && !view.ReadLocalPose( 0, 0, pose ),
		   "GLA work limit exposed stale data" );
	limits			 = bspSettings_t( );
	limits.cancelled = []( void * ) -> bool {
		return true;
	};
	Check( !view.Open( data, sizeof( data ), limits ), "GLA cancellation ignored" );
	data[ 276 ] = 1;
	Check( !view.Open( data, sizeof( data ) ), "GLA pose index outside its pool accepted" );
	data[ 276 ] = 0;
	PutInt( data + 172, 0 );
	Check( !view.Open( data, sizeof( data ) ), "GLA self-parent accepted" );
	PutInt( data + 172, -1 );
	data[ 279 ] = 0;
	data[ 280 ] = 0;
	Check( !view.Open( data, sizeof( data ) ), "GLA invalid compressed quaternion accepted" );
}

static int InspectFlight( const char *path ) {
	FILE *file = fopen( path, "rb" );
	if ( !file ) {
		return 2;
	}
	unsigned char bytes[ 21 + ROFF_FLIGHT_LIMIT * 32 ];
	const int	  length = int( fread( bytes, 1, sizeof( bytes ), file ) );
	const bool	  failed = ferror( file ) != 0;
	fclose( file );
	flightClip_t clip;
	if ( failed || !ReadRoffClip( bytes, length, clip ) || clip.milliseconds != 50 ) {
		return 1;
	}
	printf( "%s: %d samples at %d ms\n", path, clip.frameCount, clip.milliseconds );
	return 0;
}

static int InspectMd3( const char *path, const char *tag ) {
	FILE *file = fopen( path, "rb" );
	if ( !file ) {
		return 2;
	}
	const int			  limit = 64 * 1024 * 1024;
	idList<unsigned char> bytes;
	bytes.SetNum( limit + 1 );
	const int  length = int( fread( bytes.Ptr( ), 1, size_t( bytes.Num( ) ), file ) );
	const bool failed = ferror( file ) != 0;
	fclose( file );
	bspSettings_t		  limits;
	idList<surfaceMesh_t> meshes;
	int					  frames = 0;
	if ( failed || length > limit || !ReadStaticMd3( bytes.Ptr( ), length, limits, meshes, &frames ) ) {
		fprintf( stderr, "Invalid MD3 model or frame set\n" );
		return 1;
	}
	printf( "MD3: %d surfaces, %d frames\n", meshes.Num( ), frames );
	if ( tag ) {
		idList<md3TagPose_t> poses;
		if ( !ReadMd3TagTrack( bytes.Ptr( ), length, tag, false, limits, poses ) || poses.Num( ) != frames ||
			 frames < 1 ) {
			fprintf( stderr, "Missing or incomplete tag track %s\n", tag );
			return 1;
		}
		const md3TagPose_t &first = poses[ 0 ];
		printf( "%s: origin %g %g %g, forward %g %g %g\n", tag, first.origin[ 0 ], first.origin[ 1 ], first.origin[ 2 ],
				first.axis[ 0 ][ 0 ], first.axis[ 0 ][ 1 ], first.axis[ 0 ][ 2 ] );
	}
	return 0;
}

static int InspectGla( const char *name, const char *meshName = NULL ) {
	const int			  limit = 64 * 1024 * 1024;
	glaView_t view;
	idList<unsigned char> bytes;
	if ( strcmp( name, "*default" ) == 0 ) {
		if ( !view.OpenDefault( ) ) {
			return 1;
		}
	} else {
		FILE *file = fopen( name, "rb" );
		if ( file == NULL ) {
			return 2;
		}
		bytes.SetNum( limit + 1 );
		const int  length	 = int( fread( bytes.Ptr( ), 1, size_t( bytes.Num( ) ), file ) );
		const bool readError = ferror( file ) != 0;
		fclose( file );
		if ( readError || length > limit || !view.Open( bytes.Ptr( ), length ) ) {
			fprintf( stderr, "Invalid GLA skeleton or frame pool\n" );
			return 1;
		}
	}
	printf( "GLA: %d bones, %d frames\n", view.BoneCount( ), view.FrameCount( ) );
	if ( meshName == NULL ) {
		return 0;
	}
	FILE *file = fopen( meshName, "rb" );
	if ( file == NULL ) {
		return 2;
	}
	idList<unsigned char> meshBytes;
	meshBytes.SetNum( limit + 1 );
	const int  meshLength	 = int( fread( meshBytes.Ptr( ), 1, size_t( meshBytes.Num( ) ), file ) );
	const bool meshReadError = ferror( file ) != 0;
	fclose( file );
	glmView_t mesh;
	if ( meshReadError || meshLength > limit || !mesh.Open( meshBytes.Ptr( ), meshLength, view ) ) {
		fprintf( stderr, "Invalid GLM mesh\n" );
		return 1;
	}
	printf( "GLM: %d surfaces, %d LODs, animation %s\n", mesh.SurfaceCount( ), mesh.LodCount( ),
			mesh.AnimationPath( ) );
	for ( int level = 0; level < mesh.LodCount( ); ++level ) {
		Check( mesh.SelectLod( level ), "GLM level selection failed" );
		int triangles = 0;
		for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			Check( mesh.ReadSurface( i, surface ), "GLM level missing authored surface" );
			triangles += surface.triangles;
		}
		printf( "LOD %d: %d triangles\n", level, triangles );
	}
	return 0;
}

static void TestJK2ArsenalPickupMap( ) {
	fixture_t			  fixture;
	idList<unsigned char> bytes = fixture.Build( );
	bspView_t			  bsp;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ), "arsenal source pickup fixture rejected" );
	idList<mapScriptRunner_t> runners;
	runners.SetNum( 14 );
	char sourceText[ 2048 ] = "{ \"classname\" \"worldspawn\" }\n";
	int	 sourceLength		= int( strlen( sourceText ) );
	int	 at					= 0;
	for ( int slot = 3; slot <= 12; ++slot ) {
		for ( int kind = 0; kind < 2; ++kind ) {
			const jk2ArsenalPickup_t *row = JK2ArsenalPickup( slot, kind != 0 );
			if ( row == NULL ) {
				continue;
			}
			mapScriptRunner_t &runner = runners[ at ];
			runner					  = mapScriptRunner_t( );
			runner.sourceEntity		  = 42 + at;
			runner.arsenalPickupSlot  = slot;
			runner.arsenalAmmoOnly	  = kind != 0;
			runner.arsenalPickupCount = at == 0 ? 0 : 7;
			runner.arsenalPickupFlags = 256 | 1024;
			runner.actorYaw			  = 90.0f;
			runner.origin[ 1 ]		  = float( at * 24 );
			runner.origin[ 2 ]		  = 8.0f;
			const int available		  = int( sizeof( sourceText ) ) - sourceLength;
			const int written =
				snprintf( sourceText + sourceLength, available, "{ \"classname\" \"%s\" }\n", row->sourceClass );
			Check( written > 0 && written < available, "arsenal entity fixture exceeded its bounded buffer" );
			if ( written <= 0 || written >= available ) {
				return;
			}
			sourceLength += written;
			++at;
		}
	}
	Check( at == 14 && JK2ArsenalPickup( 2, false ) == NULL && JK2ArsenalPickup( 12, true ) == NULL,
		   "historical source pickup table expanded or omitted a row" );
	memcpy( runners[ 0 ].targetName, "supply_gate", sizeof( "supply_gate" ) );
	memcpy( runners[ 0 ].relayTarget, "pickup_feedback", sizeof( "pickup_feedback" ) );
	idList<unsigned char> entityBytes = EntityFixture( sourceText, sourceLength + 1 );
	bspView_t			  entityBsp;
	entityView_t		  entities;
	Check( entityBsp.Open( entityBytes.Ptr( ), entityBytes.Num( ) ) && entities.Open( entityBsp ) &&
			   entities.Count( ) == 15,
		   "arsenal classname fixture rejected" );
	mapSettings_t settings;
	settings.jk2Campaign	   = true;
	settings.scriptRunners	   = runners.Ptr( );
	settings.scriptRunnerCount = runners.Num( );
	testFile_t	output;
	mapReport_t report;
	Check( WriteMap( bsp, 0, output, settings, report ), "historical arsenal source pickup export failed" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	for ( int index = 0; index < runners.Num( ); ++index ) {
		const jk2ArsenalPickup_t *row =
			JK2ArsenalPickup( runners[ index ].arsenalPickupSlot, runners[ index ].arsenalAmmoOnly );
		Check( row != NULL, "arsenal emitted an unknown pickup policy" );
		if ( row == NULL ) {
			continue;
		}
		char expectedClass[ 128 ];
		char expectedSource[ 128 ];
		char expectedIdentity[ 64 ];
		snprintf( expectedClass, sizeof( expectedClass ), "\"classname\" \"%s\"", row->nativeClass );
		snprintf( expectedSource, sizeof( expectedSource ), "\"source_class\" \"%s\"", row->sourceClass );
		snprintf( expectedIdentity, sizeof( expectedIdentity ), "\"q3_source_entity\" \"%d\"", 42 + index );
		Check( strstr( text, expectedClass ) != NULL && strstr( text, expectedSource ) != NULL &&
				   strstr( text, expectedIdentity ) != NULL,
			   "source pickup class, native alias or stable identity lost" );
		const entityString_t	 *classname = entities.Find( index + 1, "classname" );
		const jk2ArsenalPickup_t *parsed	= classname != NULL ? JK2ArsenalPickup( entities, *classname ) : NULL;
		Check( parsed == row, "source classname and native slot table differ" );
	}
	Check( strstr( text, "\"count\" \"7\"" ) != NULL && strstr( text, "\"spawnflags\" \"1280\"" ) != NULL &&
			   strstr( text, "\"source_targetname\" \"supply_gate\"" ) != NULL &&
			   strstr( text, "\"start_off\" \"1\"" ) != NULL &&
			   strstr( text, "\"pickup_target\" \"pickup_feedback\"" ) != NULL,
		   "source count, difficulty, activation or acquisition target lost" );
	runners[ 0 ].arsenalPickupSlot = 2;
	testFile_t invalid;
	Check( !WriteMap( bsp, 0, invalid, settings, report ) && report.error == MAP_BAD_INPUT,
		   "invalid native arsenal slot was silently emitted" );
	runners[ 0 ].arsenalPickupSlot = 12;
	runners[ 0 ].arsenalAmmoOnly   = true;
	testFile_t invalidAmmo;
	Check( !WriteMap( bsp, 0, invalidAmmo, settings, report ) && report.error == MAP_BAD_INPUT,
		   "unsupported source ammo-only slot was silently emitted" );
	runners[ 0 ].arsenalPickupSlot	= 3;
	runners[ 0 ].arsenalAmmoOnly	= false;
	runners[ 0 ].arsenalPickupCount = -1;
	testFile_t signedCount;
	Check( WriteMap( bsp, 0, signedCount, settings, report ), "signed source ammo count rejected" );
	signedCount.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( signedCount.bytes.Ptr( ) ), "\"count\" \"-1\"" ) != NULL,
		   "signed source ammo count lost" );
	runners[ 0 ].arsenalPickupCount = -1000001;
	testFile_t invalidCount;
	Check( !WriteMap( bsp, 0, invalidCount, settings, report ) && report.error == MAP_BAD_INPUT,
		   "out-of-range source ammo count was silently emitted" );
}

static void TestJKXArsenalPickupPolicy( ) {
	static const int retailMaxima[] = { 300, 300, 400, 300, 400, 10, 10, 5, 5, 0 };
	for ( int slot = 3; slot <= 12; ++slot ) {
		const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
		Check( policy != NULL && policy->slot == slot, "missing historical arsenal pickup policy" );
		if ( policy == NULL ) {
			continue;
		}
		Check( policy->maximum == retailMaxima[ slot - 3 ], "ammo capacity differs from Outcast weapons.dat" );
		int amount = -1;
		Check( PlanArsenalPickup( *policy, false, 0, false, 0, amount ) &&
				   amount == ( policy->maximum < 50 ? policy->maximum : 50 ),
			   "new source weapon must register and grant bounded default50" );
		Check( !PlanArsenalPickup( *policy, false, 0, true, policy->maximum, amount ),
			   "owned full weapon pickup must remain available" );
		Check( !PlanArsenalPickup( *policy, false, -1000001, false, 0, amount ) &&
				   !PlanArsenalPickup( *policy, false, 1000001, false, 0, amount ),
			   "malformed source pickup count was accepted" );
		if ( policy->maximum > 0 ) {
			Check( PlanArsenalPickup( *policy, false, 1000000, true, policy->maximum - 1, amount ) && amount == 1,
				   "source count must clamp without overflow" );
		}
		if ( slot >= 8 && slot <= 11 ) {
			Check( PlanArsenalPickup( *policy, true, 0, false, 0, amount ) && amount == ( slot == 9 ? 4 : 3 ),
				   "ammo-only default must be4Thermal or3others without requiring ownership" );
			Check( PlanArsenalPickup( *policy, true, 2, false, 0, amount ) && amount == 2,
				   "explicit ammo count must survive" );
			Check( PlanArsenalPickup( *policy, true, 0, false, policy->maximum, amount ) == ( slot != 8 ) &&
					   amount == 0,
				   "only a missing deployable grants ownership at full ammo" );
			arsenalPickupPolicy_t empty = *policy;
			empty.maximum				= 0;
			Check( !PlanArsenalPickup( empty, true, 2, true, 0, amount ) &&
					   PlanArsenalPickup( empty, true, 2, false, 0, amount ) == ( slot != 8 ) && amount == 0,
				   "explicit zero permits only a new deployable" );
		} else {
			Check( !PlanArsenalPickup( *policy, true, 0, false, 0, amount ), "unsupported ammo-only slot accepted" );
		}
	}
	Check( ArsenalPickupPolicy( 2 ) == NULL && ArsenalPickupPolicy( 13 ) == NULL,
		   "invalid source pickup slot accepted" );
	Check( ArsenalPickupExcluded( 256, 0 ) && !ArsenalPickupExcluded( 256, 1 ) && ArsenalPickupExcluded( 512, 1 ) &&
			   ArsenalPickupExcluded( 1024, 2 ) && ArsenalPickupExcluded( 1024, 3 ),
		   "source pickup difficulty mask differs" );
}

#include "Q3ShootersTest.inl"
#include "Q3GametypeItemTest.inl"
#include "Q3SubmapTest.inl"
#include "Q3PanelTest.inl"
#include "Q3TurretTest.inl"
#include "Q3EmplacedTest.inl"
#include "X6MenuTest.inl"

int main( int argc, char **argv ) {
	if ( argc == 3 && !strcmp( argv[ 1 ], "--camera-path" ) ) {
		return InspectCameraPath( argv[ 2 ] );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--flight" ) == 0 ) {
		return InspectFlight( argv[ 2 ] );
	}
	if ( ( argc == 3 || argc == 4 ) && strcmp( argv[ 1 ], "--md3" ) == 0 ) {
		return InspectMd3( argv[ 2 ], argc == 4 ? argv[ 3 ] : NULL );
	}
	if ( argc == 4 && strcmp( argv[ 1 ], "--glm" ) == 0 ) {
		return InspectGla( argv[ 2 ], argv[ 3 ] );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--gla" ) == 0 ) {
		return InspectGla( argv[ 2 ] );
	}
	if ( argc == 4 && !strcmp( argv[ 1 ], "--academy-model-script" ) ) {
		return InspectModelCallback( argv[ 2 ], argv[ 3 ] );
	}
	if ( argc == 4 && ( !strcmp( argv[ 2 ], "jk2" ) || !strcmp( argv[ 2 ], "jk3" ) ) ) {
		const bool emit	  = !strcmp( argv[ 1 ], "--emit-script" );
		const bool sounds = emit || !strcmp( argv[ 1 ], "--translate-with-sounds" );
		if ( sounds || !strcmp( argv[ 1 ], "--translate" ) ) {
			return InspectIcarus( argv[ 3 ], true, !strcmp( argv[ 2 ], "jk3" ), sounds, emit );
		}
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--icarus" ) == 0 ) {
		return InspectIcarus( argv[ 2 ] );
	}
	if ( argc == 2 ) {
		return InspectFile( argv[ 1 ], false );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--geometry" ) == 0 ) {
		return InspectFile( argv[ 2 ], true );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--entities" ) == 0 ) {
		return InspectFile( argv[ 2 ], false, true );
	}
	if ( argc == 3 && strcmp( argv[ 1 ], "--lights" ) == 0 ) {
		return InspectFile( argv[ 2 ], false, false, true );
	}
	TestGlaView( );
	TestSaberWristFrame( );
	TestIcarusCameraControls( );
	TestIcarusTimedCameraPan( );
	TestIcarusCrystalProperties( );
	TestSolidRetry( );
	TestRoffClip( );
	TestFirstWalkwayRoffLength( );
	TestIcarusCinematicHandProps( );
	TestIcarusRoff( );
	TestFlightRoffs( );
	TestCampaignNamedRoff( );
	TestFirstWalkwayJoinedRoff( );
	TestIcarusHallRoff( );
	TestFirstWalkwayIcarusRoff( );
	TestIcarusArmMoverDispatchTasks( );
	TestIcarusLiteralMoverZOffset( );
	TestIcarusLiteralRotation( );
	TestIcarusTimedBodyHold( );
	TestIcarusRandomUseScript( );
	TestIcarusLoopConditions( );
	TestIcarusNegativeLoops( );
	TestIcarusTaskRouting( );
	TestIcarusRunRouteDraws( );
	TestAcademyDisplayHilt( );
	TestCampaignForceRanks( );
	TestAcademyForcePull( );
	TestAcademyForceThrow( );
	TestScriptedIgnition( );
	TestImmediateModelTask( );
	TestModelPlayback( );
	TestAcademyFrameRange( );
	TestCampaignSkipReplacement( );
	TestAcademySkipFlush( );
	TestIcarusAffectEntryFlush( );
	TestIcarusAnnouncer( );
	TestIcarusView( );
	TestIcarusUseScriptSwitch( );
	TestIcarusReceiverMoveTask( );
	TestIcarusPresentationInsert( );
	TestIcarusPresentationCounterInsert( );
	TestIcarusPresentationTailInsert( );
	TestIcarusWalkwaySafetyInsert( );
	TestIcarusMusicState( );
	TestIcarusCombatPointCondition( );
	TestIcarusAnimationCondition( );
	TestIcarusLocationCondition( );
	TestAcademyInsertedNavigation( );
	TestIcarusActorStats( );
	TestIcarusAngles( );
	TestIcarusLiteralOrigin( );
	TestIcarusTeleport( );
	TestIcarusTaggedOrigin( );
	TestIcarusClearAnimationHold( );
	TestIcarusKill( );
	TestIcarusMissionFailure( );
	TestIcarusFace( );
	TestIcarusSourceParmSets( );
	TestIcarusSourceParmWait( );
	TestIcarusNamedParameterNavGoal( '1' );
	TestIcarusNamedParameterNavGoal( '2' );
	TestIcarusCameraShake( );
	TestIcarusCameraFollow( );
	TestIcarusCameraBeginOrdering( );
	TestIcarusCameraTrack( );
	TestIcarusUpperHold( );
	TestIcarusRunClosure( );
	TestIcarusElevatorMoves( );
	TestIcarusBedDispatch( );
	TestIcarusWave( );
	TestIcarusLiteralLoop( );
	TestIcarusInactive( );
	TestIcarusExpressions( );
	TestIcarusTasks( );
	TestIcarusSequence( );
	TestIcarusWait( );
	TestCameraPath( );
	TestScriptPresentation( );
	TestIcarusActivation( );
	TestIcarusActorFields( );
	TestIcarusMovementOrders( );
	TestIcarusCombatOrders( );
	TestIcarusEquipmentOrders( );
	TestIcarusWorldOrders( );
	TestIcarusFrameJoin( );
	TestIcarusSecurityKey( );
	TestIcarusNestedDoorInsert( );
	TestArenaBehaviorOrders( );
	TestIcarusActorPatrol( );
	TestIcarusThreePointPatrol( );
	TestIcarusTimedUseCycle( );
	TestIcarusRandomWait( );
	TestIcarusActorSignals( );
	TestIcarusUseBeforeWaitCycle( );
	TestIcarusEnemy( );
	TestIcarusMoveTagParameter( );
	TestIcarusMouseEvents( );
	TestIcarusShootDistance( );
	TestIcarusCinematicActorDimensions( );
	TestIcarusViewTarget( );
	TestIcarusNamedNavGoal( );
	TestIcarusYaw( );
	TestIcarusWorldSpawn( );
	TestMissileTrails( );
	TestClosingCredits( );
	TestArenaUseScript( );
	TestIcarusActorFlags( );
	TestIcarusActorFlush( );
	TestIcarusFollowLeader( );
	TestIcarusVoiceMode( "CHAN_VOICE_ATTEN", ICARUS_SOUND_ATTENUATED );
	TestIcarusVoiceMode( "CHAN_VOICE_GLOBAL", ICARUS_SOUND_GLOBAL );
	TestIcarusVoiceMode( "CHAN_VOICE", ICARUS_SOUND_DEFAULT, true );
	TestValidAndRetainedLighting( );
	TestMalformedDirectory( );
	TestReferencesAndLighting( );
	TestTreeAndBudgets( );
	TestSurfaceGeometry( );
	TestBespinReceivers( );
	TestBespinLightGroups( );
	TestBespinLightRanking( );
	TestBespinLightShaping( );
	TestPatchGeometry( );
	TestSpriteExport( );
	TestCollisionGeometry( );
	TestFogVolume( );
	TestShaderFogParameters( );
	TestRunnerSmokeShader( );
	TestRunnerLight( );
	TestStaticMd3( );
	TestMd3WeaponTagTrack( );
	TestLwoExport( );
	TestLwoLargeIndices( );
	TestLwoMaterialIdentity( );
	TestPatchCollisionMap( );
	TestCollisionMap( );
	TestProcAreas( );
	TestProcVolume( );
	TestSurfaceLightSettings( );
	TestSurfaceRectangleMask( );
	TestEmissionMask( );
	TestEmissionMaskSmoothing( );
	TestFiniteEmissionProjection( );
	TestSurfaceLightHousing( );
	TestFixtureBeam( );
	TestModelLightProfile( );
	TestMapLightRemovalGuard( );
	TestModelFixtureLens( );
	TestSurfaceFixtureProjector( );
	TestProjectorAreaSides( );
	TestProjectorSourceWalls( );
	TestWorldTriangleOcclusion( );
	TestPointTriangleOcclusion( );
	TestEncounterSources( );
	TestEncounterGeometry( );
	TestFormations( );
	TestWorldRay( );
	TestCoreShieldBevels( );
	TestBaseCoolantHurt( );
	TestCampaignLocation( );
	TestNavigationObstacle( );
	TestBaseSecurityBinding( );
	TestCameraAliases( );
	TestAdditionalBaseKeys( );
	TestScriptedCrystalModel( );
	TestPostFuelPulseWriter( );
	TestMaglockWriter( );
	TestFixedTargetBeam( );
	TestCampaignRunnerBeams( );
	TestCoolantSteam( );
	TestShotSwitch( );
	TestMovingTargetBeam( );
	TestKejimPostExit( );
	TestKejimArmedJanModel( );
	TestCockpitSpeaker( );
	TestCinematic2Audio( );
	TestCinematicLookPoint( );
	TestCombatPointMap( );
	TestPlacedModelMap( );
	TestRackMap( );
	TestShooters( );
	TestGametypeItems( );
	TestSubmaps( );
	TestPanelTurrets( );
	TestMapTurrets( );
	TestEmplacedGuns( );
	TestCargoMap( );
	TestStructuralMap( );
	TestJKXArsenalPickupPolicy( );
	TestJK2ArsenalPickupMap( );
	TestSpectatorStart( );
	TestHudMenuData( );
	TestOutcastArenaStarts( );
	TestEntities( );
	TestDuelistSpawners( );
	DroidProfileXL( );
	Check( MouseXL( ), "Campaign mouse route and pain" );
	TestMissingGestureBanks( );
	TestCinematicFire( );
	TestArenaInfantry( );
	TestGridSun( );
	TestSourceGrid( );
	TestAuthoredLightOverlapVolumes( );
	TestAuthoredLightGroupProtection( );
	TestRetainedLights( );
	TestAmbientLight( );
	TestShaderRecords( );
	if ( failures == 0 ) {
		printf( "Native RBSP fixtures passed\n" );
	}
	return failures == 0 ? 0 : 1;
}
