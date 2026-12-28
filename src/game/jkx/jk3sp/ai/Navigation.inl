// Copyright (C) 2026 JKX
#include "Relocation.h"

void jkxNPC::ClearPathAfterRelocation( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( !jkx::InvalidateRouteAfterRelocation( variant, move.myArea, move.pathArea, move.pathLen, move.pathTime ) ) {
		return;
	}
	// G_SetOrigin forgets the actor's current and previous waypoints and
	// NAV::ClearPath drops the route, not the NPC's goal or script task.
	spawnArgs.Delete( "navWaypoint" );
	spawnArgs.Delete( "navLastWaypoint" );
	spawnArgs.Delete( "navWaypointTime" );
	spawnArgs.Delete( "navFailedTarget" );
	spawnArgs.Delete( "navFailedUntil" );
	spawnArgs.Delete( "navBlockedSince" );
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

// G_CheckInSolidTeleport tests startsolid/allsolid only. A floor touched
// during the downward sweep is allowed, unlike a failed spawn-floor check.
static bool CheckInSolidTeleportJK3( jkxNPC &actor, const idVec3 &point ) {
	const idPhysics *physics = actor.GetPhysics( );
	idBounds		 hull	 = physics->GetBounds( );
	hull[ 0 ].z				 = 0;
	hull[ 1 ].z -= 24.0f;
	if ( hull[ 1 ].z <= 0 ) {
		return true;
	}
	trace_t trace;
	return gameLocal.TraceBounds( &actor, trace, point, point, hull, physics->GetClipMask( ), &actor );
}

void jkxNPC::UpdateBlockedNavigationJK3( ) {
	const bool canFly  = CanFlyEdgeJK3( );
	const bool pending = aifl.scripted && move.moveCommand == MOVE_NONE && move.moveStatus == MOVE_STATUS_WAITING &&
						 move.goalEntity && spawnArgs.GetBool( "navgoal_combat" );
	const bool walking = move.fl.moving && move.moveCommand >= NUM_NONMOVING_COMMANDS &&
						 move.moveCommand != MOVE_RV_PLAYBACK && move.moveCommand != MOVE_SLIDE_TO_POSITION;
	idEntity  *opponent = GetEnemy( );
	const bool failed	= !aifl.scripted && opponent && spawnArgs.GetInt( "navFailedUntil" ) >= gameLocal.time &&
						  spawnArgs.GetInt( "navFailedTarget" ) == gameLocal.GetSpawnId( opponent );
	if ( ( !walking && !pending && !failed ) || aifl.dead || health <= 0 || move.fl.disabled || IsHidden( ) ||
		 IsFrozenSolid( ) || ( !canFly && !CanJumpEdgeJK3( ) ) || spawnArgs.FindKey( "waypointJumpTime" ) ||
		 spawnArgs.FindKey( "waypointJumpBackup" ) ) {
		spawnArgs.Delete( "navBlockedSince" );
		return;
	}

	// NAV::GetNearestNode retains the last valid handle before refreshing
	// the actor's current one. AAS area IDs and an enemy's last known
	// position are never recovery destinations.
	const int	 now	 = gameLocal.time;
	const idVec3 feet	 = physicsObj.GetOrigin( );
	int			 current = spawnArgs.GetInt( "navWaypoint", "-1" );
	if ( now > spawnArgs.GetInt( "navWaypointTime", "-1" ) ) {
		if ( jkx::NodeIndexJK3( current ) >= 0 ) {
			spawnArgs.SetInt( "navLastWaypoint", current );
		}
		current = jkx::NearestWaypointJK3( *this, current, feet, canFly );
		spawnArgs.SetInt( "navWaypoint", current );
		spawnArgs.SetInt( "navWaypointTime", now + 1000 );
	}
	if ( !pending && !failed && !move.fl.blocked && !move.fl.obstacleInPath && !move.fl.goalUnreachable &&
		 move.blockTime <= now ) {
		spawnArgs.Delete( "navBlockedSince" );
		return;
	}
	if ( !spawnArgs.FindKey( "navBlockedSince" ) ) {
		spawnArgs.SetInt( "navBlockedSince", now );
		return;
	}
	const int elapsed = now - spawnArgs.GetInt( "navBlockedSince" );
	if ( elapsed <= 2000 ) {
		return;
	}
	const int	 node	  = jkx::NodeIndexJK3( current );
	const int	 previous = jkx::NodeIndexJK3( spawnArgs.GetInt( "navLastWaypoint", "-1" ) );
	const idVec3 origin	  = feet + idVec3( 0, 0, 24 );
	const float	 distance = node < 0 ? 0.0f : ( jkx::wayNodes[ node ].point - origin ).LengthSqr( );
	bool		 hidden	  = false;
	bool		 solid	  = false;
	if ( elapsed > 15000 && previous >= 0 && ( node < 0 || distance > Square( 150.0f ) ) ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player ) {
			const idVec3	  point = jkx::wayNodes[ previous ].point;
			const pvsHandle_t pvs	= gameLocal.pvs.SetupCurrentPVS( player->GetPhysics( )->GetOrigin( ) );
			hidden = !gameLocal.pvs.InCurrentPVS( pvs, point ) && !gameLocal.pvs.InCurrentPVS( pvs, origin );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			solid = hidden && CheckInSolidTeleportJK3( *this, point );
		}
	}
	const jkx::waypointRecovery_t recovery =
		jkx::WaypointRecoveryJK3( elapsed, node >= 0, distance, previous >= 0, hidden, solid );
	if ( recovery == jkx::waypointRecovery_t::TELEPORT ) {
		SetOrigin( jkx::wayNodes[ previous ].point - idVec3( 0, 0, 24 ) );
		ClearPathAfterRelocation( );
		jkx::PlayForceCue( *this, "snd_jump" );
		return;
	}
	// The native script order retains its own completion task. A Jedi
	// chasing an actor uses NPC_TryJump(entity), which checks the target's
	// footing and selects a landing spot outside its hull.
	if ( !aifl.scripted && ( IsType( jkxJedi::Type ) || spawnArgs.FindKey( "searchHome" ) || FleeingJK3( ) ) ) {
		if ( recovery == jkx::waypointRecovery_t::PREVIOUS ) {
			TryJumpEdgeJK3( jkx::wayNodes[ previous ].feet );
		} else {
			idEntity *target = failed || move.moveCommand == MOVE_TO_ENEMY ? opponent
							   : move.moveCommand == MOVE_TO_ENTITY		   ? move.goalEntity.GetEntity( )
																		   : NULL;
			TryJumpEdgeJK3( target ? target->GetPhysics( )->GetOrigin( ) : move.moveDest, target );
		}
	}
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
		   ( spawnArgs.GetBool( "civilianFlee" ) || !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_flee" ) ||
			 ( ( spawnArgs.GetBool( "weapon_none" ) || spawnArgs.GetBool( "dangerEscape" ) ) &&
			   !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) );
}

bool jkxNPC::UpdateFleeJK3( ) {
	if ( UpdateJumpEdgeJK3( ) ) {
		return false;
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
		return reached;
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
			JawaFleeSoundJK3( );
			spawnArgs.SetInt( "fleeGoalEntity", spawnArgs.GetInt( "cp_point" ) );
		}
	}
	return reached;
}
