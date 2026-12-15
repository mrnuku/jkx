// Academy AI_Animal.cpp. AAS walk reachabilities replace the waypoint neighbours.
static int AnimalNeighbor( idAAS &aas, int area ) {
	idList<int> neighbors;
	if ( area > 0 ) {
		for ( const idReachability *reach = aas.GetFile( )->GetArea( area ).reach; reach; reach = reach->next ) {
			if ( reach->travelType == TFL_WALK && reach->toAreaNum > 0 ) {
				neighbors.AddUnique( reach->toAreaNum );
			}
		}
	}
	return neighbors.Num( ) ? neighbors[ gameLocal.random.RandomInt( neighbors.Num( ) ) ] : 0;
}

jkxMount *jkxMount::AnimalUpdateLeader( ) {
	const idVec3		  origin = physicsObj.GetOrigin( );
	idEntityPtr<jkxMount> previous;
	previous.SetSpawnId( spawnArgs.GetInt( "animalLeader" ) );
	jkxMount *leader   = NULL;
	float	  distance = Square( 800.0f );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == this || !ent->IsType( jkxMount::Type ) || ent->health <= 0 ||
			 idStr::Icmp( ent->spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
			continue;
		}
		jkxMount *other = static_cast<jkxMount *>( ent );
		if ( other->HasDrivers( ) || other->spawnArgs.GetInt( "animalLeader" ) || other->vfl.scripted ) {
			continue;
		}
		const float range = ( other->physicsObj.GetOrigin( ) - origin ).LengthSqr( );
		if ( previous == other && range <= Square( 1000.0f ) ) {
			return other;
		}
		if ( range < distance ) {
			distance = range;
			leader	 = other;
		}
	}
	spawnArgs.SetInt( "animalLeader", leader ? gameLocal.GetSpawnId( leader ) : 0 );
	return leader;
}

void jkxMount::AnimalDefault( ) {
	const int	 now	= gameLocal.time;
	const idVec3 origin = physicsObj.GetOrigin( );
	idAAS		*aas	= gameLocal.GetAAS( "aas32" );
	const int	 area	= aas ? aas->PointReachableAreaNum( origin, physicsObj.GetBounds( ), AREA_REACHABLE_WALK ) : 0;
	jkxMount	*leader = AnimalUpdateLeader( );
	idVec3		 goal	= origin;
	bool		 walk	= true;
	if ( leader ) {
		if ( leader->speed > 0.0f && ( leader->physicsObj.GetOrigin( ) - origin ).LengthSqr( ) > Square( 100.0f ) ) {
			goal = leader->physicsObj.GetOrigin( );
			walk = leader->speed <= spawnArgs.GetFloat( "veh_speedMax" ) * 0.275f;
		}
	} else if ( area ) {
		if ( now > spawnArgs.GetInt( "investigateDebounceTime" ) ) {
			const int  choice = gameLocal.random.RandomInt( 11 );
			const bool moving = choice < 9;
			spawnArgs.SetBool( "animalWalk", moving && !gameLocal.random.RandomInt( 2 ) );
			const int duration =
				moving ? 3000 + gameLocal.random.RandomInt( 7001 ) : 2000 + gameLocal.random.RandomInt( 4001 );
			spawnArgs.SetInt( "investigateDebounceTime", now + duration );
			const int next		  = choice < 8 ? AnimalNeighbor( *aas, area ) : 0;
			idVec3	  destination = next ? aas->AreaCenter( next ) : origin;
			if ( choice == 8 ) {
				destination += idAngles( 0, gameLocal.random.RandomInt( 360 ), 0 ).ToForward( ) * 256.0f;
			}
			spawnArgs.SetVector( "animalGoal", destination );
		}
		goal = spawnArgs.GetVector( "animalGoal" );
		walk = spawnArgs.GetBool( "animalWalk" );
	}
	idVec3 direction	 = goal - origin;
	direction.z			 = 0;
	const float distance = direction.Normalize( );
	const float seconds	 = MS2SEC( gameLocal.GetMSec( ) );
	speed				 = 0;
	if ( distance > 20.0f && area ) {
		const float turn = spawnArgs.GetFloat( "veh_turningSpeed" ) * 60.0f * seconds;
		viewAngles.yaw += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( direction.ToYaw( ), viewAngles.yaw ) );
		viewAxis		   = viewAngles.ToMat3( );
		const idVec3 point = origin + viewAxis[ 0 ] * Min( distance, 48.0f );
		trace_t		 path;
		gameLocal.TraceBounds( this, path, origin, point, physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
		if ( path.fraction >= 1.0f && viewAxis[ 0 ] * direction > 0.7f ) {
			trace_t floor;
			gameLocal.TracePoint( this, floor, point + idVec3( 0, 0, 12 ), point - idVec3( 0, 0, 24 ), MASK_SOLID,
								  this );
			if ( floor.fraction < 1.0f && floor.c.normal.z >= 0.7f ) {
				speed = spawnArgs.GetFloat( "veh_speedMax" ) * ( walk ? 0.275f : 1.0f );
			}
		}
	}
	physicsObj.SetDelta( viewAxis[ 0 ] * speed * seconds );
	const int clip = animator.GetAnim( speed > 0 ? ( walk ? "BOTH_VT_WALK_FWD" : "BOTH_VT_RUN_FWD" ) : "idle" );
	if ( clip && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, now, 80 );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) && now / 250 != ( now - gameLocal.GetMSec( ) ) / 250 ) {
		gameLocal.Printf( "herd %d %s leader=%s area=%d speed=%.1f origin=%s\n", now, GetName( ),
						  leader ? leader->GetName( ) : "-", area, speed, origin.ToString( 1 ) );
	}
}
