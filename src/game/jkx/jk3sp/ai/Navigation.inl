#include "Relocation.h"

void jkxNPC::ClearPathAfterRelocation( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( !jkx::InvalidateRouteAfterRelocation( variant, move.myArea, move.pathArea, move.pathLen, move.pathTime ) ) {
		return;
	}
	// G_SetOrigin forgets the actor's current and previous waypoints and
	// NAV::ClearPath drops the route, not the NPC's goal or script task.
	cachedAreaTime		= -1;
	cachedMovePathTime	= -1;
	move.myPos			= physicsObj.GetOrigin( );
	move.seekPos		= move.myPos;
	move.lastMoveOrigin = move.myPos;
	move.lastMoveTime	= gameLocal.time;
	move.goalEntityOrigin.Zero( );
	move.obstacle			 = NULL;
	move.fl.obstacleInPath	 = false;
	move.fl.blocked			 = false;
	move.blockTime			 = 0;
	move.nextWanderTime		 = 0;
	move.coverProgressOrigin = move.myPos;
	move.coverStallTime		 = 0;
	move.stallProgressOrigin = move.myPos;
	move.stallTime			 = 0;
	move.stallStage			 = 0;
}

// NAV::SafePathExists compares squared distance along the selected route.
// Q4 supplies each transition, including the native travel restrictions.
bool jkxNPC::SafePathExistsJK3( int destinationArea, const idVec3 &destination, const idVec3 &danger,
								float dangerDistanceSquared ) {
	if ( !aas || !aas->GetFile( ) || destinationArea <= 0 ) {
		return false;
	}
	idVec3 start = physicsObj.GetOrigin( );
	int	   area	 = PointReachableAreaNum( start );
	if ( area == destinationArea ) {
		return true;
	}
	for ( int remaining = aas->GetFile( )->GetNumAreas( ); area > 0 && remaining > 0; --remaining ) {
		idReachability *reach = NULL;
		int				time;
		if ( !aas->RouteToGoalArea( area, start, destinationArea, move.travelFlags, time, &reach ) || !reach ||
			 reach->toAreaNum == area ) {
			return false;
		}
		const idVec3 points[]  = { reach->start, reach->end, destination };
		const bool	 finalArea = reach->toAreaNum == destinationArea;
		for ( int i = 0; i < ( finalArea ? 3 : 2 ); ++i ) {
			idVec3 closest = danger;
			if ( start == points[ i ] ) {
				continue;
			}
			closest.ProjectToLineSeg( start, points[ i ] );
			if ( ( closest - danger ).LengthSqr( ) < dangerDistanceSquared ) {
				return false;
			}
			start = points[ i ];
		}
		if ( finalArea ) {
			return true;
		}
		area = reach->toAreaNum;
	}
	return false;
}

void jkxNPC::UpdateWanderJK3( ) {
	const int  now	   = gameLocal.time;
	const bool blocked = move.fl.blocked && now - move.lastMoveTime > 1000;
	if ( !blocked && ( move.fl.moving || now <= spawnArgs.GetInt( "searchUntil" ) ) ) {
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	ReleaseGuardPose( );
	if ( !spawnArgs.FindKey( "wanderWalk" ) ) {
		spawnArgs.SetBool( "wanderPreviousNoRun", move.fl.noRun );
	}
	const bool travel = jkx::WanderPathJK3( DecisionDelay( 0, 10 ) );
	const bool walk	  = travel && DecisionDelay( 0, 1 ) == 0;
	spawnArgs.SetBool( "wanderWalk", walk );
	move.fl.noRun = !move.fl.noWalk && ( walk || spawnArgs.GetBool( "wanderPreviousNoRun" ) );
	spawnArgs.SetInt( "searchUntil", now + DecisionDelay( travel ? 3000 : 2000, 10000 ) );
	if ( !travel ) {
		PlayGuardPose( DecisionDelay( 0, 1 ) ? "BOTH_GUARD_IDLE1" : "BOTH_GUARD_LOOKAROUND1" );
		return;
	}
	const int from = SearchNode( -1 );
	const int next = SearchNeighbor( from );
	idVec3	  goal;
	if ( SearchPosition( next, goal ) && MoveToBranchJK3( from, next, goal, 1.0f ) ) {
		spawnArgs.SetInt( "searchGoal", next );
	}
}

bool jkxNPC::FleeingJK3( ) const {
	return AcademyBehavior( ) &&
		   ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_flee" ) ||
			 ( spawnArgs.GetBool( "weapon_none" ) && !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) );
}

void jkxNPC::UpdateFleeJK3( ) {
	if ( UpdateJumpEdgeJK3( ) ) {
		return;
	}
	CheckForEnemy( true, false );
	idEntity *threat = enemy.ent;
	const int now	 = gameLocal.time;
	if ( threat && CanSee( threat, false ) ) {
		enemy.lastVisibleTime = now;
	}
	const bool	 recent = threat && jkx::FleeThreatRecentJK3( now, enemy.lastVisibleTime );
	const idVec3 origin = physicsObj.GetOrigin( );
	float		 avoid	= 50.0f;
	if ( recent ) {
		if ( !idStr::Icmp( threat->spawnArgs.GetString( "npc_class" ), "rancor" ) ) {
			avoid = 400.0f;
		}
		avoid += physicsObj.GetBounds( )[ 1 ].x + threat->GetPhysics( )->GetBounds( )[ 1 ].x;
	}
	idEntityPtr<idEntity> escape;
	escape.SetSpawnId( spawnArgs.GetInt( "fleeGoalEntity" ) );
	if ( escape && threat &&
		 ( escape->GetPhysics( )->GetOrigin( ) - threat->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) <
			 Square( avoid ) ) {
		ReleaseCombatPoint( );
		spawnArgs.Delete( "fleeGoalEntity" );
		escape = NULL;
	}
	const bool cover = escape && escape->spawnArgs.GetBool( "combat_point" );
	idVec3	   destination;
	float	   radius = 0.0f;
	if ( escape ) {
		destination = escape->GetPhysics( )->GetOrigin( );
		radius		= escape->spawnArgs.GetFloat( "navgoal_radius", "8" );
		if ( cover && !CombatPointDestination( *escape, destination ) ) {
			ReleaseCombatPoint( );
			spawnArgs.Delete( "fleeGoalEntity" );
			escape = NULL;
		}
	}
	const bool reached	 = escape && ( origin - destination ).LengthSqr( ) < Square( radius );
	const bool evade	 = recent && ( origin - threat->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) < Square( avoid );
	const int  surrender = spawnArgs.GetInt( "surrenderTime" );
	bool	   moving	 = false;
	if ( evade ) {
		// A second probe can extend past the safe floor while the first step is still valid.
		const idVec3 danger	  = threat->GetPhysics( )->GetOrigin( );
		const bool	 escaping = move.moveCommand == MOVE_OUT_OF_RANGE && move.goalEntity == threat && move.fl.moving &&
								!move.fl.blocked &&
								( move.moveDest - danger ).LengthSqr( ) > ( origin - danger ).LengthSqr( );
		moving				  = escaping || Evade( *threat ) || MoveOutOfRange( threat, avoid );
	} else if ( !reached && now >= surrender ) {
		if ( escape ) {
			moving = cover ? MoveTo( destination, radius ) : MoveToEntity( escape, radius );
		}
		if ( !moving && recent ) {
			idVec3		 goal;
			const idVec3 danger = threat->GetPhysics( )->GetOrigin( );
			const int	 from	= SearchNode( -1 );
			const int	 next	= SearchNeighbor( from, &danger );
			moving				= SearchPosition( next, goal ) && MoveToBranchJK3( from, next, goal, 0.0f );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "NPC_FLEE actor=%s threat=%s recent=%d evade=%d moving=%d command=%d\n", GetName( ),
						  threat ? threat->GetName( ) : "none", recent, evade, moving, int( move.moveCommand ) );
	}
	if ( !moving && move.fl.moving ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !recent ) {
		return;
	}
	if ( jkx::TimerDone( spawnArgs, "panic", now ) && now - move.lastMoveTime > 3000 && now - surrender > 3000 ) {
		TurnToward( threat->GetPhysics( )->GetOrigin( ) );
		Surrender( );
	}
	// Reserving cover also issues a movement command. Finish immediate evasion first.
	if ( !evade && ( !escape || reached ) && jkx::TimerDone( spawnArgs, "findNewEscapePointDebounce", now ) ) {
		spawnArgs.SetInt( "findNewEscapePointDebounce", now + 2500 );
		ReleaseCombatPoint( );
		if ( MoveToRetreatPoint( true ) ) {
			spawnArgs.SetInt( "fleeGoalEntity", spawnArgs.GetInt( "cp_point" ) );
		}
	}
}
