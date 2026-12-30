// Copyright (C) 2026 JKX

// The converter proves support on static world brushes. A triggered wave can
// arrive much later, after doors, bodies or scripted hazards have moved.
static const char *ReinforcementSite( idEntity &source, jkxNPC &actor, idVec3 &feet ) {
	const idPhysics &body	= *actor.GetPhysics( );
	const idVec3	&anchor = body.GetOrigin( );
	const idVec3	 offset = feet - anchor;
	if ( !( offset.LengthSqr( ) <= 192.0f * 192.0f ) ||
		 !body.GetGravityNormal( ).Compare( idVec3( 0, 0, -1 ), 0.001f ) ) {
		return "anchor";
	}

	// Reserve the full converter infantry envelope, even when the parent
	// is shorter or has already crouched. Only settle onto the expected
	// floor, never a body, a moving platform or the storey below it.
	idBounds hull( idVec3( -16, -16, 0 ), idVec3( 16, 16, 68 ) );
	hull.AddBounds( body.GetBounds( ) );
	const int	 mask = MASK_MONSTERSOLID | MASK_WATER | CONTENTS_AAS_SOLID;
	const idVec3 lift( 0, 0, 2 );
	idBounds	 probe = hull;
	probe[ 1 ].z -= lift.z;
	trace_t trace;
	if ( !gameLocal.TraceBounds( &actor, trace, feet + lift, feet - lift, probe, mask, &actor ) ||
		 trace.c.entityNum != ENTITYNUM_WORLD || !( trace.c.contents & CONTENTS_SOLID ) ||
		 ( trace.c.contents & MASK_WATER ) || trace.c.normal.z < 0.7f ||
		 ( trace.c.material && ( trace.c.material->GetSurfaceFlags( ) & SURF_SLICK ) ) ) {
		return "floor";
	}
	const idVec3   site	  = trace.endpos;
	const idBounds bounds = hull.Translate( site );
	if ( SpawnOccupied( source, bounds, NULL ) ||
		 gameLocal.TraceBounds( &actor, trace, site, site, hull, mask, &actor ) ) {
		return "occupancy";
	}
	idEntity *triggers[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, bounds, CONTENTS_TRIGGER, triggers, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		if ( triggers[ i ]->IsType( idTrigger_Hurt::Type ) ) {
			return "hazard";
		}
	}

	// A concealed source can have an exposed flank. Each optional member
	// must independently pass the parent's visibility and safety rules.
	const int flags = source.spawnArgs.GetInt( "source_spawnflags", source.spawnArgs.GetString( "spawnflags", "0" ) );
	const idVec3 origin = site + idVec3( 0, 0, 24 );
	if ( ( ShySpawn( flags, source.spawnArgs.GetBool( "spawn_on_start" ) ) && ShySpawnVisible( origin ) ) ||
		 ( SafeSpawn( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ), flags ) &&
		   SafeSpawnBlockedJK3( source, origin ) ) ) {
		return "visibility";
	}

	// Do not accept a distant detour around a newly closed door. Ignore
	// other squad members along the route, but never at the spawn site.
	idBounds passage = hull;
	passage[ 0 ].z += 18;
	if ( gameLocal.TraceBounds( &actor, trace, site, anchor, passage, mask & ~CONTENTS_BODY, &actor ) ) {
		return "passage";
	}
	const int area = actor.PointReachableAreaNum( site );
	const int goal = actor.PointReachableAreaNum( anchor );
	if ( actor.aas && ( !area || actor.aas->PointAreaNum( site ) != area ||
						( actor.aas->AreaTravelFlags( area ) & ( TFL_INVALID | TFL_WATER ) ) ) ) {
		return "area";
	}
	// PathToGoal also consults the authored waypoint graph on SP maps
	// without AAS. Reject a slot if neither source provides a route.
	aasPath_t path;
	if ( !actor.PathToGoal( path, area, site, goal, anchor ) ) {
		return "route";
	}
	feet = site;
	return NULL;
}
