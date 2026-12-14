// Raven AI_RocketTrooper.cpp. Jet ownership is independent of AI path ownership.
bool jkxStormtrooper::FlyStartJK3( int duration ) {
	if ( gameLocal.time < spawnArgs.GetInt( "jetRecharge" ) || move.moveType == MOVETYPE_FLY ) {
		return false;
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	trace_t		 trace;
	gameLocal.TraceBounds( this, trace, origin, origin + idVec3( 0, 0, 32 ), physicsObj.GetBounds( ), MASK_MONSTERSOLID,
						   this );
	if ( trace.fraction < 1 ) {
		return false;
	}
	spawnArgs.SetInt( "jetPackTime", duration ? gameLocal.time + duration : -1 );
	spawnArgs.SetInt( "heightChange", 0 );
	SetMoveType( MOVETYPE_FLY );
	physicsObj.UseFlyMove( true );
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	velocity.z		= DecisionDelay( 50, 125 );
	physicsObj.SetLinearVelocity( velocity );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_JET actor=%s start=%d until=%d z=%g\n", GetName( ), gameLocal.time,
						  spawnArgs.GetInt( "jetPackTime" ), origin.z );
	}
	return true;
}

void jkxStormtrooper::FlyStopJK3( ) {
	spawnArgs.Delete( "jetPackTime" );
	spawnArgs.SetInt( "jetRecharge", gameLocal.time + DecisionDelay( 1000, 5000 ) );
	spawnArgs.SetInt( "jumpChaseDebounce", gameLocal.time + DecisionDelay( 500, 2000 ) );
	if ( move.moveType == MOVETYPE_FLY ) {
		physicsObj.UseFlyMove( false );
		SetMoveType( MOVETYPE_ANIM );
	}
}

void jkxStormtrooper::ThinkNPC( ) {
	const int end = spawnArgs.GetInt( "jetPackTime" );
	if ( end &&
		 ( health <= 0 || !enemy.ent || enemy.ent->health <= 0 || leader || aifl.scripted || CinematicOwnsBehavior( ) ||
		   ForcedMarch( ) || IsHidden( ) || ( end > 0 && gameLocal.time >= end ) ) ) {
		FlyStopJK3( );
	}
	jkxNPC::ThinkNPC( );
}

void jkxStormtrooper::AdjustFlySpeed( idVec3 &velocity ) {
	idAI::AdjustFlySpeed( velocity );
	if ( !spawnArgs.GetInt( "jetPackTime" ) || !enemy.ent ) {
		return;
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "heightChange" ) ) {
		const int height = int( enemy.ent->GetPhysics( )->GetBounds( )[ 1 ].z );
		spawnArgs.SetInt( "hoverOffset", DecisionDelay( height / 2, height + 8 ) );
		spawnArgs.SetInt( "heightChange", gameLocal.time + DecisionDelay( 1000, 3000 ) );
	}
	const float diff = enemy.lastKnownPosition.z + spawnArgs.GetInt( "hoverOffset" ) - physicsObj.GetOrigin( ).z;
	velocity.z		 = physicsObj.GetLinearVelocity( ).z * 0.5f;
	if ( idMath::Fabs( diff ) > 20 ) {
		velocity.z += 0.5f * idMath::ClampFloat( -200, 200, diff );
	}
}

bool jkxStormtrooper::RocketTrooperJK3( ) {
	if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		return false;
	}
	const char *rank = spawnArgs.GetString( "npc_rank" );
	if ( physicsObj.OnGround( ) && ( !idStr::Icmp( rank, "lt" ) || !idStr::Icmp( rank, "lt_comm" ) ||
									 !idStr::Icmp( rank, "commander" ) || !idStr::Icmp( rank, "captain" ) ) ) {
		FlyStartJK3( 0 );
	}
	if ( !spawnArgs.GetInt( "jetPackTime" ) ) {
		return false;
	}
	TurnToward( enemy.lastKnownPosition );
	const idVec3 delta = enemy.lastKnownPosition - physicsObj.GetOrigin( );
	if ( RangedChaseEnabled( ) && !IsHoldingPosition( ) &&
		 ( !enemy.fl.visible || delta.ToVec2( ).LengthSqr( ) > 256 * 256 ) ) {
		if ( move.moveCommand != MOVE_TO_ENEMY ) {
			MoveToEnemy( );
		}
	} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	UpdateAction( );
	return true;
}
