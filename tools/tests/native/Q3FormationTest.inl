// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3Formation.h"

#include "src/tools/q3converter/Q3EncounterReservations.h"

static void TestHeavyReservations( ) {
	const char					text[] = R"map({ classname worldspawn }
{ classname misc_atst_drivable origin "0 0 24" }
{ classname NPC_Droid_ATST origin "500 0 24" }
{ classname NPC_Monster_Rancor origin "1000 0 24" spawnflags 1 }
{ classname NPC_Monster_Wampa origin "1500 0 24" }
{ classname NPC_Vehicle NPC_type tauntaun origin "2000 0 24" }
)map";
	const idList<unsigned char> bytes  = EntityFixture( text, sizeof( text ) );
	bspView_t					bsp;
	entityView_t				entities;
	mapSettings_t				settings;
	settings.entities = &entities;
	encounterReservations_t sites;
	uint64_t				work = 10000;
	Check( bsp.Open( bytes.Ptr( ), bytes.Num( ) ) && entities.Open( bsp ) && sites.Init( bsp, settings, work ),
		   "heavy reservation sources" );
	const float blocked[][ 3 ] = { { 52, 0, 0 }, { 580, 0, 240 }, { 1110, 0, 300 }, { 1542, 0, 0 }, { 2080, 0, 0 } };
	bool		available;
	for ( const float *point : blocked ) {
		Check( sites.Available( point, 16, 68, work, available ) && !available, "reserve heavy actor footprint" );
	}
	const float clear[][ 3 ] = { { 80, 0, 0 }, { 1542, 0, 129 } };
	for ( const float *point : clear ) {
		Check( sites.Available( point, 16, 68, work, available ) && available, "heavy actor clearance" );
	}
}

static void TestFormations( ) {
	TestHeavyReservations( );
	fixture_t fixture;
	const char text[] = R"map({ classname worldspawn }
{ classname NPC_Stormtrooper targetname wave origin "0 0 24" }
{ classname NPC_Stormtrooper targetname wave origin "0 96 24" }
{ classname NPC_Stormtrooper targetname wave origin "400 0 24" }
{ classname NPC_Stormtrooper targetname wave origin "0 -160 24" }
{ classname NPC_Stormtrooper targetname later origin "128 0 24" }
{ classname NPC_Jan origin "-52 26 24" }
{ classname path_corner origin "-104 40 24" target p2 }
{ classname path_corner origin "-104 -40 24" targetname p2 }
{ classname target_level_change origin "0 -52 24" }
)map";
	memcpy( fixture.Allocate( LUMP_ENTITIES, sizeof( text ) ), text, sizeof( text ) );
	PutInt( fixture.lumps[ LUMP_SHADERS ].Ptr( ) + 64, 0 );
	PutInt( fixture.lumps[ LUMP_LEAVES ].Ptr( ) + 44, 1 );
	PutInt( fixture.lumps[ LUMP_MODELS ].Ptr( ) + 36, 1 );
	fixture.Allocate( LUMP_LEAF_BRUSHES, 4 );
	PutInt( fixture.Allocate( LUMP_BRUSHES, 12 ) + 4, 6 );
	unsigned char *planes = fixture.Allocate( LUMP_PLANES, 7 * 16 );
	unsigned char *sides = fixture.Allocate( LUMP_BRUSH_SIDES, 6 * 12 );
	PutFloat( planes, 1 );
	for ( int i = 0; i < 6; ++i ) {
		unsigned char *plane = planes + 16 * ( i + 1 );
		PutFloat( plane + 4 * ( i / 2 ), i & 1 ? -1 : 1 );
		PutFloat( plane + 12, i < 4 ? 640 : i == 4 ? 0 : 16 );
		PutInt( sides + i * 12, 1 + i );
		PutInt( sides + i * 12 + 8, -1 );
	}
	const idList<unsigned char> bytes = fixture.Build( );
	bspView_t bsp;
	entityView_t entities;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ) {
		Check( false, "formation fixture source" );
		return;
	}
	idList<mapScriptRunner_t> actors;
	for ( int i = 1; i <= 5; ++i ) {
		mapScriptRunner_t actor = {};
		actor.sourceEntity = i;
		actor.actorSpawnCombat = true;
		actor.actorYaw = i == 4 ? 180 : 0;
		bool found;
		Check( entities.Vector( i, "origin", actor.origin, found ) && found, "actor position" );
		idStr::Copynz( actor.targetName, i == 5 ? "later" : "wave", sizeof( actor.targetName ) );
		actors.Append( actor );
	}
	mapSettings_t settings;
	settings.entities = &entities;
	settings.scriptRunners = actors.Ptr( );
	settings.scriptRunnerCount = actors.Num( );
	encounterPlan_t plan;
	for ( int title = 0; title < 2; ++title ) {
		settings.academyScene = title != 0;
		settings.jk2Campaign = !settings.academyScene;
		settings.multiplayerArena = false;
		for ( int i = 0; i < actors.Num( ); ++i ) {
			idStr::Copynz( actors[ i ].actorSpawnDef, title ? "academy_snowtrooper" : "stormtrooper",
						   sizeof( actors[ i ].actorSpawnDef ) );
		}
		mapReport_t report;
		Check( plan.Build( bsp, settings, report ), "build infantry wave" );
		for ( int i = 0; i < actors.Num( ); ++i ) {
			const formationSlots_t *slots = plan.Slots( i );
			Check( slots && slots->leader == ( i == 1 ? 1 : i + 1 ), "split waves by distance, facing and trigger" );
			if ( !slots ) {
				continue;
			}
			for ( int j = 0; j < slots->count; ++j ) {
				const float *site = slots->floor[ j ].feet;
				Check( slots->floor[ j ].brush == 0 && site[ 2 ] == 0, "formation on original floor" );
				Check( fabsf( site[ 0 ] + 52 ) >= 32 || fabsf( site[ 1 ] - 26 ) >= 32, "protected actor reservation" );
				Check( fabsf( site[ 0 ] + 104 ) >= 32 || fabsf( site[ 1 ] ) >= 72, "patrol reservation" );
				Check( fabsf( site[ 0 ] ) >= 64 || fabsf( site[ 1 ] + 52 ) >= 64, "exit reservation" );
				for ( int k = 0; k <= i; ++k ) {
					const formationSlots_t *other = plan.Slots( k );
					for ( int n = 0; other && n < ( k == i ? j : other->count ); ++n ) {
						const float *prior = other->floor[ n ].feet;
						Check( fabsf( site[ 0 ] - prior[ 0 ] ) >= 32 || fabsf( site[ 1 ] - prior[ 1 ] ) >= 32,
							   "formation tiers cannot overlap" );
					}
				}
			}
		}
		Check( report.formationSlots[ 0 ] == 5 && report.formationSlots[ 1 ] >= report.formationSlots[ 2 ] &&
				   report.formationSlots[ 2 ] > 0, "density tier reservations" );
		actors[ 0 ].excludedSkills = 3;
		testFile_t	first, second;
		mapReport_t exportReport;
		const bool	written =
			WriteMap( bsp, 0, first, settings, exportReport ) && WriteMap( bsp, 0, second, settings, exportReport );
		Check( written && first.bytes.Num( ) == second.bytes.Num( ) &&
				   !memcmp( first.bytes.Ptr( ), second.bytes.Ptr( ), first.bytes.Num( ) ),
			   "deterministic encounter map" );
		first.bytes.Append( 0 );
		const char *map = reinterpret_cast<const char *>( first.bytes.Ptr( ) );
		Check( strstr( map, "\"spawn_excluded_skills\" \"3\"" ) && strstr( map, "\"reinforcement_1_density\" \"2\"" ) &&
				   strstr( map, "\"reinforcement_2_density\" \"3\"" ) &&
				   strstr( map, "\"reinforcement_3_density\" \"4\"" ) &&
				   strstr( map, "\"reinforcement_1_origin\" \"" ) && strstr( map, "\"origin\" \"0 0 24\"" ) &&
				   !strstr( map, "\"noFlood\"" ),
			   "slot tags must preserve skill filters and authored flood origins" );
		settings.multiplayerArena = true;
		Check( plan.Build( bsp, settings, report ) && !plan.Slots( 0 ), "no SP positions after MP switch" );
	}
}
