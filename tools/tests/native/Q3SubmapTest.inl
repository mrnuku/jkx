// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3SubmapEntities.h"
#include "src/tools/q3converter/Q3SubmapGeometry.h"

// The standalone test's idStr only implements formatting short map keys.
struct submapTextFixture_t {
	char data[ 4096 ] = { };
	int	 used		  = 0;

	int Length( ) const {
		return used;
	}

	void Append( const char *text, int count ) {
		if ( count < 0 || count >= int( sizeof( data ) ) - used ) {
			Check( false, "submap entity fixture overflow" );
			return;
		}
		memcpy( data + used, text, count );
		used += count;
		data[ used ] = '\0';
	}
};

// Each BSP has a world and an inline model. A second insertion must move
// the first instance's inline ranges without changing its '*n' identity.
static idList<unsigned char> SubmapBytes( const char *text, bool child ) {
	fixture_t fixture;
	const int length = int( strlen( text ) ) + 1;
	memcpy( fixture.Allocate( LUMP_ENTITIES, length ), text, length );
	if ( child ) {
		unsigned char *shader = fixture.lumps[ LUMP_SHADERS ].Ptr( );
		memcpy( shader, "textures/test/ship", sizeof( "textures/test/ship" ) );
		PutInt( shader + 64, 0 );
		PutInt( shader + 68, raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE );
	}
	unsigned char *models	= fixture.Allocate( LUMP_MODELS, 2 * 40 );
	unsigned char *brushes	= fixture.Allocate( LUMP_BRUSHES, 2 * 12 );
	unsigned char *sides	= fixture.Allocate( LUMP_BRUSH_SIDES, 12 * 12 );
	unsigned char *planes	= fixture.Allocate( LUMP_PLANES, 12 * 16 );
	unsigned char *vertices = fixture.Allocate( LUMP_VERTICES, 6 * 80 );
	unsigned char *indices	= fixture.Allocate( LUMP_INDICES, 6 * 4 );
	unsigned char *surfaces = fixture.Allocate( LUMP_SURFACES, 2 * 148 );
	for ( int i = 0; i < 2; ++i ) {
		unsigned char *model = models + 40 * i;
		for ( int axis = 0; axis < 3; ++axis ) {
			PutFloat( model + axis * 4, -8.0f );
			PutFloat( model + 12 + axis * 4, 8.0f );
		}
		PutInt( model + 24, i );
		PutInt( model + 28, 1 );
		PutInt( model + 32, i );
		PutInt( model + 36, 1 );
		PutInt( brushes + 12 * i, i * 6 );
		PutInt( brushes + 12 * i + 4, 6 );
		for ( int j = 0; j < 6; ++j ) {
			const int side = i * 6 + j;
			PutFloat( planes + side * 16 + ( j / 2 ) * 4, j % 2 ? 1.0f : -1.0f );
			PutFloat( planes + side * 16 + 12, 8.0f );
			// A compiler can reuse the same plane for world and inline brushes.
			// The importer must rotate only the world reference.
			PutInt( sides + side * 12, child ? j : side );
			PutInt( sides + side * 12 + 8, i );
		}
		unsigned char *surface = surfaces + 148 * i;
		PutInt( surface + 4, -1 );
		PutInt( surface + 8, MST_PLANAR );
		PutInt( surface + 12, i * 3 );
		PutInt( surface + 16, 3 );
		PutInt( surface + 20, i * 3 );
		PutInt( surface + 24, 3 );
		for ( int j = 0; j < 4; ++j ) {
			PutInt( surface + 36 + j * 4, -1 );
		}
		for ( int j = 0; j < 3; ++j ) {
			unsigned char *vertex = vertices + ( 3 * i + j ) * 80;
			PutFloat( vertex, 2.0f + i );
			PutFloat( vertex + 4, j == 1 ? 2.0f : 1.0f );
			PutFloat( vertex + 8, j == 2 ? 2.0f : 1.0f );
			PutFloat( vertex + 52, 1.0f );
			PutInt( indices + ( 3 * i + j ) * 4, j );
		}
	}
	return fixture.Build( );
}

static bool SubmapValue( const entityView_t &entities, int i, const char *key, const char *value ) {
	const entityString_t *field = entities.Find( i, key );
	return field && entities.Equal( *field, value );
}

static bool SubmapVector( const entityView_t &entities, int i, const char *key, float x, float y, float z ) {
	float p[ 3 ];
	bool  found = false;
	return entities.Vector( i, key, p, found ) && found && p[ 0 ] == x && p[ 1 ] == y && p[ 2 ] == z;
}

static bool SubmapPiece( const bspView_t &view, int modelNumber, int piece, bool child, float x, float y, float z,
						 float nx, float ny, float distance ) {
	bspModel_t	   model;
	bspSurface_t   surface;
	bspShader_t	   shader;
	bspVertex_t	   vertex;
	bspBrush_t	   brush;
	bspBrushSide_t side;
	bspPlane_t	   plane;
	int			   index;
	return view.ReadModel( modelNumber, model ) && piece < model.surfaceCount && piece < model.brushCount &&
		   view.ReadSurface( model.firstSurface + piece, surface ) && view.ReadVertex( surface.firstVertex, vertex ) &&
		   view.ReadIndex( surface.firstIndex + 2, index ) && index == 2 && view.ReadShader( surface.shader, shader ) &&
		   !strcmp( shader.name, child ? "textures/test/ship" : "textures/test/lamp" ) &&
		   view.ReadBrush( model.firstBrush + piece, brush ) && brush.shader == surface.shader &&
		   view.ReadBrushSide( brush.firstSide + 1, side ) && side.shader == surface.shader &&
		   side.surface == model.firstSurface + piece && view.ReadPlane( side.plane, plane ) &&
		   fabsf( vertex.xyz[ 0 ] - x ) < .001f && fabsf( vertex.xyz[ 1 ] - y ) < .001f &&
		   fabsf( vertex.xyz[ 2 ] - z ) < .001f && fabsf( vertex.normal[ 0 ] - nx ) < .001f &&
		   fabsf( vertex.normal[ 1 ] - ny ) < .001f && fabsf( plane.normal[ 0 ] - nx ) < .001f &&
		   fabsf( plane.normal[ 1 ] - ny ) < .001f && fabsf( plane.distance - distance ) < .001f;
}

static void TestSubmaps( ) {
	submap::instanceStack_t stack( 2 );
	Check( stack.Next( ) == 0 && stack.Enter( 1, 2, 2 ), "submap root entry" );
	stack.SetEnd( 4 );
	Check( stack.Next( ) == 2 && stack.Enter( 1, 3, 4 ), "nested instance" );
	stack.SetEnd( 5 );
	Check( stack.Next( ) == 4 && !stack.Enter( 1, 2, 5 ) && stack.Next( ) == 3 && stack.Next( ) == 1 &&
			   stack.Enter( 1, 2, 5 ) && stack.Next( ) == -1,
		   "submap cycle or sibling cursor" );
	const char parentText[] = "{\"classname\" \"worldspawn\"}\n{\"classname\" \"func_static\" \"model\" \"*1\"}\n";
	const char childText[] =
		"{\"classname\" \"worldspawn\" \"message\" \"child\"}\n"
		"{\"classname\" \"func_static\" \"model\" \"*1\" \"origin\" \"10 2 3\" \"angles\" \"0 300 0\" "
		"\"targetname\" \"door\" \"direction\" \"0 5 0\" \"spawnflags\" \"512\"}\n"
		"{\"classname\" \"target_relay\" \"target\" \"door\" \"target2\" \"shared\" \"angle\" \"20\" "
		"\"killtarget\" \"door\" \"brushparent\" \"door\" \"brushchild\" \"door\" \"enemy\" \"door\" \"ICARUSname\" "
		"\"door\"}\n";
	const idList<unsigned char> parentBytes = SubmapBytes( parentText, false );
	const idList<unsigned char> childBytes	= SubmapBytes( childText, true );
	bspView_t					parent;
	bspView_t					child;
	entityView_t				children;
	if ( !parent.Open( parentBytes.Ptr( ), parentBytes.Num( ) ) ||
		 !child.Open( childBytes.Ptr( ), childBytes.Num( ) ) || !children.Open( child ) ) {
		Check( false, "invalid source BSP for submap fixture" );
		return;
	}
	const float			first[]	 = { 30, 40, 50 };
	const float			second[] = { 60, 70, -20 };
	submapTextFixture_t rejected;
	Check( !AppendSubmapEntities( children, first, 90, false, 1, "", 2, rejected, 1 ),
		   "submap accepted out-of-range inline model" );
	const idList<unsigned char> recursive =
		SubmapBytes( "{\"classname\" \"worldspawn\"}\n{\"classname\" \"misc_bsp\" \"bspmodel\" \"nested\"}\n", true );
	bspView_t			nested;
	entityView_t		nestedEntities;
	submapTextFixture_t nestedOutput;
	Check( nested.Open( recursive.Ptr( ), recursive.Num( ) ) && nestedEntities.Open( nested ) &&
			   !AppendSubmapEntities( nestedEntities, first, 0, true, 1, "", 2, nestedOutput, 2 ),
		   "nested submap silently omitted" );
	const idList<unsigned char> repeatedFields = SubmapBytes(
		"{ classname worldspawn } "
		"{ classname func_static model *1 origin \"1 2 3\" origin \"4.25 6 8\" angles \"4 30 9\" angle 25.5 } "
		"{ classname target_relay angle 17 angles \"5 15 7\" target local TARGET outside "
		"targetname novalue targetname red_flag enemy local enemy outside }",
		true );
	for ( bool arena : { false, true } ) {
		submapTextFixture_t fields;
		if ( !nested.Open( repeatedFields.Ptr( ), repeatedFields.Num( ) ) || !nestedEntities.Open( nested ) ||
			 !AppendSubmapEntities( nestedEntities, first, 90, arena, 1, "", 2, fields, 2 ) ) {
			Check( false, "submap repeated transform rejected" );
			continue;
		}
		const idList<unsigned char> result = EntityFixture( fields.data, fields.Length( ) + 1 );
		bspView_t					view;
		entityView_t				parsed;
		Check( view.Open( result.Ptr( ), result.Num( ) ) && parsed.Open( view ) &&
				   SubmapVector( parsed, 0, "origin", arena ? 4.25f : 34.25f, arena ? 6 : 46, arena ? 8 : 58 ) &&
				   SubmapValue( parsed, 0, "angle", arena ? "25.5" : "115.5" ) && !parsed.Find( 0, "angles" ) &&
				   SubmapVector( parsed, 1, "angles", 5, 105, 7 ),
			   "campaign offsets follow final field parsing while arena adjusts the first field before parsing" );
		const entityString_t *enemy = parsed.LastField( 1, "enemy" );
		Check( SubmapValue( parsed, 1, "target", "outside" ) && SubmapValue( parsed, 1, "targetname", "red_flag" ) &&
				   SubmapValue( parsed, 1, "enemy", arena ? "1-local" : "local" ) && enemy &&
				   parsed.Equal( *enemy, "outside" ),
			   "arena prefixes first aliases only and resolves final parsed target fields" );
	}
	const idList<unsigned char> receivers =
		SubmapBytes( "{ classname worldspawn } "
					 "{ classname misc_bsp classname func_static model *9 model *1 spawnflags 1792 SPAWNFLAGS 512 } "
					 "{ classname fx_runner fxFile \"env/first\" FXFILE \"env/last\" delay 100 delay 200 } "
					 "{ classname fx_runner angle 0 angle 24 } "
					 "{ classname fx_runner angles \"5 6 7\" }",
					 true );
	for ( bool arena : { false, true } ) {
		submapTextFixture_t fields;
		if ( !nested.Open( receivers.Ptr( ), receivers.Num( ) ) || !nestedEntities.Open( nested ) ||
			 !AppendSubmapEntities( nestedEntities, first, 90, arena, 1, "", 3, fields, 2 ) ) {
			Check( false, "submap parsed an overridden placement or inline model" );
			continue;
		}
		const idList<unsigned char> result = EntityFixture( fields.data, fields.Length( ) + 1 );
		bspView_t					view;
		entityView_t				parsed;
		Check( view.Open( result.Ptr( ), result.Num( ) ) && parsed.Open( view ) &&
				   SubmapValue( parsed, 0, "classname", "func_static" ) && SubmapValue( parsed, 0, "model", "*3" ) &&
				   SubmapValue( parsed, 0, "spawnflags", "512" ) && SubmapValue( parsed, 1, "delay", "100" ) &&
				   SubmapValue( parsed, 1, "fxFile", arena ? "env/first" : "env/last" ),
			   "child fields resolve before rebasing while G_SpawnString retains its first match" );
		Check( SubmapVector( parsed, 1, "origin", 30, 40, 50 ) &&
				   ( arena ? SubmapValue( parsed, 1, "angle", "90" ) : !parsed.Find( 1, "angle" ) ) &&
				   SubmapValue( parsed, 2, "angle", arena ? "24" : "0" ) &&
				   ( arena ? SubmapVector( parsed, 3, "angles", 5, 96, 7 ) : !parsed.Find( 3, "angle" ) ),
			   "campaign runner retains UP or first scalar, arena runner consumes adjusted angles" );
	}
	const idList<unsigned char> sequence = SubmapBytes(
		"{ classname worldspawn } { classname misc_bsp bspmodel excluded spawnflags 1792 } "
		"{ classname target_relay spawnflags 0 spawnflags 1792 targetname excluded } "
		"{ classname func_static model *1 } { classname misc_bsp bspmodel inner angle 15 origin \"9 0 1\" } "
		"{ classname misc_bsp bspmodel inner angles \"0 15 0\" } { classname func_static model *1 }",
		true );
	submapTextFixture_t output;
	if ( nested.Open( sequence.Ptr( ), sequence.Num( ) ) && nestedEntities.Open( nested ) &&
		 AppendSubmapEntities( nestedEntities, first, 90, false, 1, "", 3, output, 2, 2 ) ) {
		const idList<unsigned char> result = EntityFixture( output.data, output.Length( ) + 1 );
		bspView_t					view;
		entityView_t				parsed;
		Check( view.Open( result.Ptr( ), result.Num( ) ) && parsed.Open( view ) && parsed.Count( ) == 4 &&
				   SubmapValue( parsed, 0, "model", "*3" ) && SubmapVector( parsed, 1, "origin", 39, 40, 51 ) &&
				   SubmapValue( parsed, 1, "angle", "15" ) && SubmapVector( parsed, 2, "angles", 0, 105, 0 ) &&
				   SubmapValue( parsed, 3, "model", "*1" ),
			   "campaign nested yaw and model offset reset" );
	} else {
		Check( false, "campaign child rejected" );
	}
	const idList<unsigned char> modesMap =
		SubmapBytes( "{ classname worldspawn } { classname misc_bsp notteam 1 } { classname misc_bsp notfree 1 } "
					 "{ classname misc_bsp gametype powerduel } { classname misc_bsp gametype duel } "
					 "{ classname misc_bsp gametype CTF } { classname misc_bsp gametype \"ffa team\" }",
					 true );
	const submap::arenaModes_t flags = { false, false, false, true, false };
	const submap::arenaModes_t mixed = { true, false, true, false, false };
	const submap::arenaModes_t duel	 = { false, true, false, false, false };
	Check( nested.Open( modesMap.Ptr( ), modesMap.Num( ) ) && nestedEntities.Open( nested ) &&
			   submap::ArenaFilter( nestedEntities, 1, flags ) == submap::spawnFilter_t::SKIP &&
			   submap::ArenaFilter( nestedEntities, 2, flags ) == submap::spawnFilter_t::KEEP &&
			   submap::ArenaFilter( nestedEntities, 1, mixed ) == submap::spawnFilter_t::MODE &&
			   submap::ArenaFilter( nestedEntities, 2, duel ) == submap::spawnFilter_t::SKIP &&
			   submap::ArenaFilter( nestedEntities, 3, duel ) == submap::spawnFilter_t::KEEP &&
			   submap::ArenaFilter( nestedEntities, 4, duel ) == submap::spawnFilter_t::MODE &&
			   submap::ArenaFilter( nestedEntities, 5, flags ) == submap::spawnFilter_t::SKIP &&
			   submap::ArenaFilter( nestedEntities, 6, mixed ) == submap::spawnFilter_t::KEEP,
		   "MP submap eligibility, substring matching and mixed collision" );
	submap::expansion_t split;
	Check( split.Select( nestedEntities, 1, &mixed ) == submap::spawnFilter_t::KEEP && split.selected == submap::FREE &&
			   split.variants == ( 1 << submap::TEAM ) &&
			   split.Select( nestedEntities, 2, &mixed ) == submap::spawnFilter_t::SKIP,
		   "FFA hull selection before child numbering" );
	split.selected = submap::Arena( false, false, false, true, false, 0 );
	Check( split.Select( nestedEntities, 1, &mixed ) == submap::spawnFilter_t::SKIP &&
			   split.Select( nestedEntities, 2, &mixed ) == submap::spawnFilter_t::KEEP &&
			   submap::ArenaFilter( nestedEntities, 4, duel, submap::Arena( false, true, true, false, false, 0 ) ) ==
				   submap::spawnFilter_t::SKIP,
		   "team and power duel hull selection" );
	const idList<unsigned char> skills =
		SubmapBytes( "{ classname worldspawn } { classname misc_bsp spawnflags 1024 spawnflags 256 }", true );
	submap::expansion_t campaign;
	Check( nested.Open( skills.Ptr( ), skills.Num( ) ) && nestedEntities.Open( nested ) &&
			   campaign.Select( nestedEntities, 1, NULL ) == submap::spawnFilter_t::SKIP &&
			   campaign.variants == ( ( 1 << submap::MEDIUM ) | ( 1 << submap::HARD ) ) &&
			   submap::CampaignFilter( nestedEntities, 1, true, submap::Skill( 1 ) ) == submap::spawnFilter_t::KEEP &&
			   submap::CampaignFilter( nestedEntities, 1, true, submap::Skill( 3 ) ) == submap::spawnFilter_t::KEEP,
		   "campaign hull variants and final spawnflags" );
	const idList<unsigned char> relicMap =
		SubmapBytes( "{ classname worldspawn } { classname misc_bsp bspmodel excluded notfree 1 } "
					 "{ classname target_relay gametype holocron targetname cube } "
					 "{ classname target_relay gametype jedimaster targetname saber } "
					 "{ classname target_relay gametype ffa targetname ordinary }",
					 true );
	const submap::arenaModes_t relics = { false, false, false, false, false, true, true };
	const submap::arenaModes_t master = { false, false, false, false, false, false, true };
	submapTextFixture_t		   relicOutput;
	Check( nested.Open( relicMap.Ptr( ), relicMap.Num( ) ) && nestedEntities.Open( nested ) &&
			   submap::ArenaFilter( nestedEntities, 2, relics ) == submap::spawnFilter_t::MODE &&
			   submap::ArenaFilter( nestedEntities, 3, relics ) == submap::spawnFilter_t::MODE &&
			   AppendSubmapEntities( nestedEntities, first, 0, true, 3, "", 2, relicOutput, 2, 2, &master ) &&
			   strstr( relicOutput.data, "3-saber" ) && !strstr( relicOutput.data, "3-cube" ) &&
			   !strstr( relicOutput.data, "3-ordinary" ) && !strstr( relicOutput.data, "excluded" ),
		   "MP relic modes must skip excluded children before expanding nested BSPs or publishing aliases" );
	const idList<unsigned char> filtered =
		SubmapBytes( "{\"classname\" \"worldspawn\"}\n{\"classname\" \"target_relay\" \"notsingle\" \"1\"}\n", true );
	bspView_t			filterMap;
	entityView_t		filterEntities;
	submapTextFixture_t filteredOutput;
	Check( filterMap.Open( filtered.Ptr( ), filtered.Num( ) ) && filterEntities.Open( filterMap ) &&
			   AppendSubmapEntities( filterEntities, first, 0, false, 1, "", 2, filteredOutput, 2 ) &&
			   !filteredOutput.Length( ) &&
			   AppendSubmapEntities( filterEntities, first, 0, true, 1, "", 2, filteredOutput, 2 ) &&
			   filteredOutput.Length( ) > 0,
		   "submap notsingle applied outside campaign" );
	const bool modes[] = { false, true };
	for ( const bool arena : modes ) {
		submapTextFixture_t text;
		text.Append( parentText, sizeof( parentText ) - 1 );
		const bspSettings_t	  limits;
		idList<unsigned char> bytes;
		idList<unsigned char> repeated;
		bspView_t			  once;
		bspView_t			  merged;
		entityView_t		  entities;
		if ( !AppendSubmapEntities( children, first, 90, arena, 1, "red", 2, text, 2 ) ||
			 !MergeSubmapGeometry( parent, child, first, 90, text.data, text.Length( ) + 1, bytes, limits ) ||
			 !once.Open( bytes.Ptr( ), bytes.Num( ) ) ||
			 !AppendSubmapEntities( children, second, 180, arena, 2, "blue", 3, text, 2 ) ||
			 !MergeSubmapGeometry( once, child, second, 180, text.data, text.Length( ) + 1, repeated, limits ) ||
			 !merged.Open( repeated.Ptr( ), repeated.Num( ) ) || !entities.Open( merged ) ) {
			Check( false, "repeated submap import failed" );
			continue;
		}
		Check( merged.RecordCount( LUMP_MODELS ) == 4 && entities.Count( ) == 6 && !entities.Find( 0, "message" ) &&
				   SubmapValue( entities, 1, "model", "*1" ) && SubmapValue( entities, 2, "model", "*2" ) &&
				   SubmapValue( entities, 4, "model", "*3" ) && SubmapValue( entities, 4, "spawnflags", "512" ),
			   "submap model numbering or world isolation" );
		// Neither instance is in the parent leaf tree. Both world hulls
		// must occlude, but their opaque inline brushes remain model-local.
		bspModel_t	 world;
		worldRay_t	 hit;
		uint64_t	 work		   = 1024;
		const double firstStart[]  = { 14, 40, 50 };
		const double firstEnd[]	   = { 46, 40, 50 };
		const double secondStart[] = { 60, 54, -20 };
		const double secondEnd[]   = { 60, 86, -20 };
		const double inlineStart[] = { -16, 0, 0 };
		const double inlineEnd[]   = { 16, 0, 0 };
		Check( merged.SetSubmapBrushRange( parent ) && merged.ReadModel( 0, world ) &&
				   TraceWorldRay( merged, world, firstStart, firstEnd, limits, work, hit ) && hit.brush == 1 &&
				   fabs( hit.fraction - 0.25 ) < 0.001 &&
				   TraceWorldRay( merged, world, secondStart, secondEnd, limits, work, hit ) && hit.brush == 2 &&
				   fabs( hit.fraction - 0.25 ) < 0.001 &&
				   TraceWorldRay( merged, world, inlineStart, inlineEnd, limits, work, hit ) && hit.brush == -1 &&
				   hit.fraction == 1 && !hit.startSolid,
			   "world ray missed an inserted submap hull or hit inline-only geometry" );
		Check( SubmapPiece( merged, 0, 0, false, 2, 1, 1, 1, 0, 8 ) &&
				   SubmapPiece( merged, 0, 1, true, 29, 42, 51, 0, 1, 48 ) &&
				   SubmapPiece( merged, 0, 2, true, 58, 69, -19, -1, 0, -52 ),
			   "submap world transforms and references" );
		Check( SubmapPiece( merged, 1, 0, false, 3, 1, 1, 1, 0, 8 ) &&
				   SubmapPiece( merged, 2, 0, true, 3, 1, 1, 1, 0, 8 ) &&
				   SubmapPiece( merged, 3, 0, true, 3, 1, 1, 1, 0, 8 ),
			   "submap inline model geometry was transformed twice" );
		Check( SubmapVector( entities, 2, "origin", arena ? 28 : 40, arena ? 50 : 42, 53 ) &&
				   SubmapVector( entities, 4, "origin", arena ? 50 : 70, arena ? 68 : 72, -17 ) &&
				   SubmapVector( entities, 2, "angles", 0, arena ? 30 : 390, 0 ) &&
				   SubmapVector( entities, 2, "direction", 0, arena ? 95 : 5, 0 ) &&
				   SubmapValue( entities, 3, "angle", "110" ),
			   "submap SP offsets versus arena yaw adjustment" );
		Check( SubmapValue( entities, 2, "targetname", arena ? "1-door" : "door" ) &&
				   SubmapValue( entities, 4, "targetname", arena ? "2-door" : "door" ) &&
				   SubmapValue( entities, 3, "target2", "shared" ),
			   "submap target namespace" );
		const char *const aliases[] = { "target", "killtarget", "brushparent", "brushchild", "enemy", "ICARUSname" };
		for ( const char *key : aliases ) {
			Check( SubmapValue( entities, 3, key, arena ? "1-door" : "door" ) &&
					   SubmapValue( entities, 5, key, arena ? "2-door" : "door" ),
				   "submap reference crossed instances" );
		}
		Check( arena ? SubmapValue( entities, 2, "BSPInstanceID", "1-" ) &&
						   SubmapValue( entities, 3, "jkx_submap_team", "red" ) &&
						   SubmapValue( entities, 5, "jkx_submap_team", "blue" )
					 : !entities.Find( 2, "BSPInstanceID" ) && !entities.Find( 3, "jkx_submap_team" ),
			   "submap leaked arena identity or team filter" );
	}
}
