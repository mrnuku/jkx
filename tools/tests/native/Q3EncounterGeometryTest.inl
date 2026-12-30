// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3EncounterGeometry.h"

static void TestEncounterGeometry( ) {
	fixture_t fixture;
	// A non-opaque solid floor, an NPC-only clip alongside the centre
	// line, a low ceiling, a pool, a thin floor across a void and a slope.
	const float	   boxes[][ 6 ] = { { -128, -128, -16, 128, 128, 0 },	 { -4, 8, 0, 4, 50, 64 },
									{ 48, 48, 40, 100, 100, 64 },		 { -100, 48, -1, -48, 100, 10 },
									{ 176, -128, -0.125f, 272, 128, 0 }, { 176, 176, -64, 272, 272, 0 },
									{ 272, 0, -16, 344, 128, 0 },		 { 344.25f, 0, -16, 416, 128, 0 } };
	const int	   contents[]	= { raven::CONTENTS_SOLID, raven::CONTENTS_MONSTERCLIP, raven::CONTENTS_SOLID,
									raven::CONTENTS_WATER, raven::CONTENTS_SOLID,		raven::CONTENTS_SOLID,
									raven::CONTENTS_SOLID, raven::CONTENTS_SOLID };
	const int	   count		= sizeof( boxes ) / sizeof( boxes[ 0 ] );
	unsigned char *planes		= fixture.Allocate( LUMP_PLANES, ( count * 6 + 1 ) * 16 );
	unsigned char *shaders		= fixture.Allocate( LUMP_SHADERS, count * 72 );
	unsigned char *brushes		= fixture.Allocate( LUMP_BRUSHES, count * 12 );
	unsigned char *sides		= fixture.Allocate( LUMP_BRUSH_SIDES, count * 6 * 12 );
	unsigned char *refs			= fixture.Allocate( LUMP_LEAF_BRUSHES, count * 4 );
	PutFloat( planes, 1 );
	PutFloat( planes + 12, 384 );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ) + 44, count );
	unsigned char *models = fixture.Allocate( LUMP_MODELS, 160 );
	PutInt( models + 28, 1 );
	PutInt( models + 36, count );
	for ( int model = 1; model <= 3; ++model ) {
		for ( int i = 0; i < 3; ++i ) {
			const float extent = model == 2 && i == 1 ? 24 : 8;
			PutFloat( models + 40 * model + i * 4, -extent );
			PutFloat( models + 40 * model + 12 + i * 4, extent );
		}
	}
	const char text[] =
		"{ \"classname\" \"worldspawn\" }\n"
		"{ \"classname\" \"trigger_hurt\" \"model\" \"*1\" \"origin\" \"64 -64 16\" }\n"
		"{ \"classname\" \"func_door\" \"model\" \"*2\" \"origin\" \"-100 -64 16\" "
		"\"angle\" \"90\" \"lip\" \"8\" \"spawnflags\" \"1\" }\n"
		"{ \"classname\" \"func_plat\" \"model\" \"*3\" \"origin\" \"64 -100 100\" \"height\" \"64\" }\n";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( text ) ), text, sizeof( text ) );
	for ( int i = 0; i < count; ++i ) {
		memcpy( shaders + i * 72, "textures/test/brush", sizeof( "textures/test/brush" ) );
		PutInt( shaders + i * 72 + 68, contents[ i ] );
		PutInt( brushes + i * 12, i * 6 );
		PutInt( brushes + i * 12 + 4, 6 );
		PutInt( brushes + i * 12 + 8, i );
		PutInt( refs + 4 * i, i );
		for ( int side = 0; side < 6; ++side ) {
			const int	   index	= i * 6 + side;
			const bool	   negative = side & 1;
			const int	   axis		= side / 2;
			unsigned char *plane	= planes + ( index + 1 ) * 16;
			PutFloat( plane + axis * 4, negative ? -1 : 1 );
			PutFloat( plane + 12, negative ? -boxes[ i ][ axis ] : boxes[ i ][ axis + 3 ] );
			if ( i == 5 && side == 4 ) {
				// z = 0.75 * (x - 224)
				PutFloat( plane, -0.6f );
				PutFloat( plane + 8, 0.8f );
				PutFloat( plane + 12, -134.4f );
			}
			PutInt( sides + index * 12, index + 1 );
			PutInt( sides + index * 12 + 4, i );
			PutInt( sides + index * 12 + 8, -1 );
		}
	}
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t					bsp;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
		Check( false, "encounter geometry fixture could not open" );
		return;
	}
	bspSettings_t limits;
	uint64_t	  work = 100000;
	entityView_t  entities;
	Check( entities.Open( bsp ), "encounter hazard entity fixture could not open" );
	encounterGeometry_t geometry( bsp, limits, work, &entities );
	const float			left[]		  = { -64, 0, 24 };
	const float			right[]		  = { 64, 0, 24 };
	const float			rear[]		  = { -64, -64, 24 };
	const float			farSide[]	  = { 224, 0, 24 };
	const float			ledge[]		  = { 120, 0, 24 };
	const float			ceiling[]	  = { 64, 64, 24 };
	const float			water[]		  = { -64, 64, 24 };
	const float			hurt[]		  = { 64, -64, 24 };
	const float			slidingDoor[] = { -100, -8, 24 };
	const float			platform[]	  = { 64, -100, 24 };
	const float			slope[]		  = { 224, 224, 24 };
	const float			join[]		  = { 308, 48, 24 };
	const float			diagonal[]	  = { 224, -48, 24 };
	const float			beyondSlit[]  = { 380, 48, 24 };
	encounterFloor_t	from, to;
	bool				clear;
	Check( geometry.Place( left, 16, 56, from ) && from.brush == 0 && from.feet[ 2 ] == 0 &&
			   geometry.Place( rear, 16, 56, to ) && to.brush == from.brush &&
			   geometry.ClearPath( from, to, 16, 56, clear ) && clear,
		   "clear formation on solid floor rejected" );
	Check( geometry.Place( right, 16, 56, to ) && to.brush == 0 && geometry.ClearPath( from, to, 16, 56, clear ) &&
			   !clear,
		   "formation hull passed through monsterclip" );
	Check( geometry.Place( farSide, 16, 56, from ) && from.brush == 4 && from.feet[ 2 ] == 0 &&
			   geometry.ClearPath( from, to, 16, 56, clear ) && !clear,
		   "formation crossed unsupported gap" );
	Check( geometry.Place( join, 16, 56, to ) && to.brush == 6 && geometry.ClearPath( from, to, 16, 56, clear ) &&
			   clear && geometry.ClearPath( to, from, 16, 56, clear ) && clear,
		   "formation rejected a continuous floor seam" );
	Check( geometry.Place( diagonal, 16, 56, from ) && from.brush == 4 &&
			   geometry.ClearPath( from, to, 16, 56, clear ) && !clear,
		   "formation let the hull overhang a corner" );
	// Eight-unit samples at x=340 and x=348 would miss this quarter-unit slit.
	Check( geometry.Place( beyondSlit, 16, 56, from ) && from.brush == 7 &&
			   geometry.ClearPath( from, to, 16, 56, clear ) && !clear &&
			   geometry.ClearPath( to, from, 16, 56, clear ) && !clear,
		   "formation missed a narrow floor gap" );
	Check( geometry.Place( ledge, 16, 56, to ) && to.brush < 0, "formation accepted unsupported corners" );
	Check( geometry.Place( ceiling, 16, 56, to ) && to.brush < 0, "formation accepted low ceiling" );
	Check( geometry.Place( water, 16, 56, to ) && to.brush < 0, "formation accepted water" );
	Check( geometry.Place( hurt, 16, 56, to ) && to.brush < 0, "formation ignored translated trigger_hurt" );
	Check( geometry.Place( slidingDoor, 16, 56, to ) && to.brush < 0, "formation ignored sliding door travel" );
	Check( geometry.Place( platform, 16, 56, to ) && to.brush < 0, "formation ignored platform travel" );
	Check( geometry.Place( slope, 16, 56, to ) && to.brush == 5 && to.feet[ 2 ] > 11.99f && to.feet[ 2 ] < 12.01f,
		   "formation failed to raise the hull to the highest slope corner" );
	work = 1;
	Check( !geometry.Place( left, 16, 56, from ) && from.brush < 0, "formation leaked an unverified site" );
}
