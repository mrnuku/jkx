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
	const int next = SearchNeighbor( SearchNode( -1 ) );
	idVec3	  goal;
	if ( SearchPosition( next, goal ) && MoveTo( goal, 1.0f ) ) {
		spawnArgs.SetInt( "searchGoal", next );
	}
}

void jkxNPC::UpdateFleeJK3( ) {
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
			const int	 next	= SearchNeighbor( SearchNode( -1 ), &danger );
			moving				= SearchPosition( next, goal ) && MoveTo( goal );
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
	if ( now >= spawnArgs.GetInt( "panic" ) && now - move.lastMoveTime > 3000 && now - surrender > 3000 ) {
		TurnToward( threat->GetPhysics( )->GetOrigin( ) );
		Surrender( );
	}
	// Reserving cover also issues a movement command. Finish immediate evasion first.
	if ( !evade && ( !escape || reached ) && now >= spawnArgs.GetInt( "findNewEscapePointDebounce" ) ) {
		spawnArgs.SetInt( "findNewEscapePointDebounce", now + 2500 );
		ReleaseCombatPoint( );
		if ( MoveToRetreatPoint( ) ) {
			spawnArgs.SetInt( "fleeGoalEntity", spawnArgs.GetInt( "cp_point" ) );
		}
	}
}
