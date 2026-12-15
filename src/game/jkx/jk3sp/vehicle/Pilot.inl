// Raven SP AI_GalakMech.cpp. Pilot dispatch precedes the normal infantry behavior.
bool jkxNPC::GetMasterPosition( idVec3 &origin, idMat3 &axis ) const {
	if ( IsInVehicle( ) && vehicleController.GetVehicle( )->IsType( jkxMount::Type ) ) {
		vehicleController.GetDriverPosition( origin, axis );
		return true;
	}
	return idAI::GetMasterPosition( origin, axis );
}

stateResult_t jkxNPC::State_PilotApproach( const stateParms_t &parms ) {
	if ( !spawnArgs.FindKey( "pilotVehicle" ) ) {
		SetState( "State_Combat" );
		return SRESULT_DONE_WAIT;
	}
	return SRESULT_WAIT;
}

void jkxNPC::PilotSteerVehicle( rvVehicle &ride, idEntity &opponent ) {
	const idVec3 origin = ride.GetPhysics( )->GetOrigin( );
	idEntity	*target = &opponent;
	if ( opponent.IsType( idActor::Type ) && static_cast<idActor *>( target )->IsInVehicle( ) ) {
		target = static_cast<idActor *>( target )->GetVehicleController( ).GetVehicle( );
	}
	const bool	  mounted	 = target->IsType( jkxMount::Type );
	const float	  enemySpeed =
		mounted ? static_cast<jkxMount *>( target )->Speed( ) : target->GetPhysics( )->GetLinearVelocity( ).Length( );
	const idMat3 &targetAxis = mounted							 ? static_cast<jkxMount *>( target )->GetAxis( )
							   : target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->viewAxis
																 : target->GetPhysics( )->GetAxis( );
	const idVec3  forward	 = targetAxis[ 0 ];
	idVec3		  aim		 = target->GetPhysics( )->GetOrigin( ) - origin;
	idVec3		  direction	 = aim + forward * 20.0f;
	const bool	  flank		 = mounted && enemySpeed > 10 && gameLocal.time < spawnArgs.GetInt( "pilotFlankUntil" );
	if ( flank ) {
		const idVec3 side = targetAxis[ 1 ];
		direction += side * ( aim * side > 0 ? -60.0f : 60.0f );
	}
	const float distance = direction.Normalize( );
	const float aimDistance = aim.Normalize( );
	const float accuracy = aim * ride.GetAxis( )[ 0 ];
	if ( !flank && gameLocal.time >= spawnArgs.GetInt( "flankAttackCheck" ) ) {
		spawnArgs.SetInt( "flankAttackCheck", gameLocal.time + 1000 + gameLocal.random.RandomInt( 2001 ) );
		if ( distance < 4000 && !gameLocal.random.RandomInt( 2 ) ) {
			spawnArgs.SetInt( "pilotFlankUntil", gameLocal.time + 8000 + gameLocal.random.RandomInt( 6001 ) );
		}
	}
	usercmd_t cmd = { };
	// Raven's SP BUTTON_VEH_SPEED is an AI command, not a human input or network flag.
	if ( flank ) {
		const bool	turbo	= static_cast<jkxMount &>( ride ).TurboTime( ) > gameLocal.time;
		const float desired = jkx::PilotFlankSpeed( ride.spawnArgs.GetFloat( "veh_speedMax" ), turbo, distance,
													enemySpeed, direction * ride.GetAxis( )[ 0 ] );
		ride.spawnArgs.SetFloat( "pilotSpeed", desired );
		if ( distance < 1000.0f ) {
			direction.Lerp( direction, forward, 1.0f - distance / 1000.0f );
		}
	} else {
		ride.spawnArgs.Delete( "pilotSpeed" );
	}
	if ( !flank && jkx::PilotAccelerate( distance, enemySpeed, accuracy, mounted ) ) {
		cmd.forwardmove = 127;
	}
	if ( flank ? distance > 2500 || static_cast<jkxMount *>( target )->TurboTime( ) > gameLocal.time
			   : jkx::PilotTurbo( distance, enemySpeed ) ) {
		cmd.buttons |= BUTTON_ZOOM;
	}
	if ( aimDistance < 2000.0f && accuracy > 0.95f ) {
		cmd.buttons |= BUTTON_ATTACK;
	}
	// NPC_UpdateAngles excludes mounted pilots from the infantry aim multiplier.
	const idAngles desired = direction.ToAngles( );
	idAngles	   facing  = ride.GetAxis( ).ToAngles( );
	const float	   turn	   = ( 60.0f + 3.0f * spawnArgs.GetFloat( "yawSpeed", "90" ) ) * MS2SEC( gameLocal.GetMSec( ) );
	facing.yaw += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( desired.yaw, facing.yaw ) );
	facing.pitch += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( desired.pitch, facing.pitch ) );
	vehicleController.SetInput( cmd, facing );
}

bool jkxNPC::PilotMasterUpdate( ) {
	if ( !spawnArgs.GetBool( "pilot" ) ) {
		return false;
	}
	idEntity *opponent = enemy.ent.GetEntity( );
	if ( IsInVehicle( ) ) {
		rvVehicle *ride = vehicleController.GetVehicle( );
		if ( !ride->IsType( jkxMount::Type ) ) {
			return false;
		}
		if ( !opponent || opponent->health <= 0 ) {
			ExitVehicle( true );
			spawnArgs.Delete( "pilotVehicle" );
			return true;
		}
		PilotSteerVehicle( *ride, *opponent );
		idAnimatedEntity::Think( );
		return true;
	}
	idEntityPtr<idEntity> previous;
	previous.SetSpawnId( spawnArgs.GetInt( "pilotVehicle" ) );
	if ( !opponent || opponent->health <= 0 || !aas ) {
		if ( previous && move.goalEntity == previous.GetEntity( ) ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "pilotVehicle" );
		return false;
	}
	const idVec3 origin	 = GetPhysics( )->GetOrigin( );
	jkxMount	*closest = NULL;
	float		 best	 = Square( 1000.0f );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( jkxMount::Type ) || ent->health <= 0 || ent->spawnArgs.GetBool( "inactive" ) ||
			 idStr::Icmp( ent->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
			continue;
		}
		jkxMount *ride = static_cast<jkxMount *>( ent );
		if ( ride->HasDrivers( ) || ride->IsLocked( ) ) {
			continue;
		}
		if ( previous == ride ) {
			closest = ride;
			break;
		}
		const idVec3 goal	  = ride->GetPhysics( )->GetOrigin( );
		const float	 distance = ( goal - origin ).LengthSqr( );
		if ( distance >= best ) {
			continue;
		}
		const int area		  = PointReachableAreaNum( origin );
		const int destination = PointReachableAreaNum( goal );
		aasPath_t path;
		if ( area && destination && PathToGoal( path, area, origin, destination, goal ) ) {
			closest = ride;
			best	= distance;
		}
	}
	if ( !closest ) {
		if ( previous && move.goalEntity == previous.GetEntity( ) ) {
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "pilotVehicle" );
		return false;
	}
	if ( previous != closest ) {
		spawnArgs.SetInt( "pilotVehicle", gameLocal.GetSpawnId( closest ) );
		if ( closest->spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "pilot %d %s approach %s enemy %s\n", gameLocal.time, GetName( ), closest->GetName( ),
							  opponent->GetName( ) );
		}
	}
	if ( ( closest->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ) < Square( 80.0f ) ) {
		StopMove( MOVE_STATUS_DONE );
		if ( EnterVehicle( closest ) ) {
			PilotSteerVehicle( *closest, *opponent );
			return true;
		}
		spawnArgs.Delete( "pilotVehicle" );
		return false;
	}
	if ( !MoveToEntity( closest, 50.0f ) ) {
		spawnArgs.Delete( "pilotVehicle" );
		return false;
	}
	if ( !stateThread.CurrentStateIs( "State_PilotApproach" ) ) {
		SetState( "State_PilotApproach" );
	}
	idAI::Think( );
	return true;
}
