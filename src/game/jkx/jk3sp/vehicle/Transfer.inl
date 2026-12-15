// Raven SP g_vehicles.cpp. The player has no persistent enemy pointer in Q4.
// Only consider occupied enemy speeders actively engaging this rider.
bool jkxMount::JumpToEnemyVeh( idActor &driver, int side ) {
	if ( idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	const float magnitude = physicsObj.GetLinearVelocity( ).Length( );
	jkxMount   *target	  = NULL;
	float		nearest	  = 70.0f;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == this || !ent->IsType( jkxMount::Type ) || ent->health <= 0 ||
			 idStr::Icmp( ent->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
			continue;
		}
		jkxMount *ride	= static_cast<jkxMount *>( ent );
		idActor	 *pilot = ride->GetPosition( 0 )->GetDriver( );
		if ( !pilot || !pilot->IsType( jkxNPC::Type ) || static_cast<jkxNPC *>( pilot )->GetEnemy( ) != &driver ||
			 pilot->health <= 0 || !pilot->GetAnimator( )->GetAnim( "BOTH_VS_MOUNTTHROWEE" ) || ride->IsLocked( ) ||
			 ride->IsFrozen( ) || ride->vfl.scripted || ride->IsFlipped( ) ||
			 gameLocal.time < ride->spawnArgs.GetInt( "boardingUntil" ) ) {
			continue;
		}
		idVec3		delta	 = pilot->GetPhysics( )->GetOrigin( ) - driver.GetPhysics( )->GetOrigin( );
		const float height	 = delta.z;
		const float distance = delta.Normalize( );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf(
				"jumpCheck %d %s target=%s distance=%.1f dz=%.1f speeds=%.1f/%.1f side=%.2f alignment=%.2f\n",
				gameLocal.time, GetName( ), ride->GetName( ), distance, height, magnitude,
				ride->physicsObj.GetLinearVelocity( ).Length( ), -( delta * viewAxis[ 1 ] ),
				viewAxis[ 0 ] * ride->viewAxis[ 0 ] );
		}
		if ( distance < nearest &&
			 jkx::CanJumpToEnemyVeh( distance, height, magnitude, ride->physicsObj.GetLinearVelocity( ).Length( ), side,
									 -( delta * viewAxis[ 1 ] ), viewAxis[ 0 ] * ride->viewAxis[ 0 ] ) ) {
			nearest = distance;
			target	= ride;
		}
	}
	if ( !target || !driver.GetAnimator( )->GetAnim( side > 0 ? "BOTH_VS_MOUNTTHROW_L" : "BOTH_VS_MOUNTTHROW_R" ) ) {
		return false;
	}
	// Q4 binds both actors into physics teams. Change those teams after the current physics tick.
	PostEventMS( &EV_MountTransfer, 0, &driver, target->GetPosition( 0 )->GetDriver( ), side );
	return true;
}

void jkxMount::Event_Transfer( idEntity *rider, idEntity *pilot, int side ) {
	if ( !rider || !pilot || rider->health <= 0 || pilot->health <= 0 || health <= 0 || IsLocked( ) ||
		 GetPosition( 0 )->GetDriver( ) != rider || !pilot->IsType( jkxNPC::Type ) ) {
		return;
	}
	jkxNPC	  *oldPilot = static_cast<jkxNPC *>( pilot );
	rvVehicle *vehicle	= oldPilot->GetVehicleController( ).GetVehicle( );
	if ( !vehicle || !vehicle->IsType( jkxMount::Type ) || vehicle->GetPosition( 0 )->GetDriver( ) != pilot ||
		 vehicle->health <= 0 || vehicle->IsLocked( ) || vehicle->IsFrozen( ) || vehicle->IsFlipped( ) ||
		 vehicle->spawnArgs.GetBool( "inactive" ) || oldPilot->GetEnemy( ) != rider ) {
		return;
	}
	jkxMount *target = static_cast<jkxMount *>( vehicle );
	if ( vfl.scripted || target->vfl.scripted || IsFrozen( ) ) {
		return;
	}
	const idVec3 velocity = physicsObj.GetLinearVelocity( );
	const idVec3 boardingVelocity = target->physicsObj.GetLinearVelocity( );
	idVec3		 away	  = physicsObj.GetOrigin( ) - target->physicsObj.GetOrigin( );
	away.Normalize( );
	rider->CancelEvents( &AI_PostExitVehicle );
	pilot->CancelEvents( &AI_PostExitVehicle );
	pilot->ProcessEvent( &AI_PostExitVehicle, true );
	rider->ProcessEvent( &AI_PostExitVehicle, true );
	target->spawnArgs.SetInt( "mountThrow", side );
	rider->ProcessEvent( &AI_EnterVehicle, target );
	target->spawnArgs.Delete( "mountThrow" );
	if ( target->GetPosition( 0 )->GetDriver( ) != rider ) {
		pilot->ProcessEvent( &AI_EnterVehicle, target );
		rider->ProcessEvent( &AI_EnterVehicle, this );
		return;
	}
	OnExit( );
	target->spawnArgs.SetVector( "boardingVelocity", boardingVelocity );
	target->speed = boardingVelocity.Length( );
	AbandonSpeeder( static_cast<idActor *>( rider ), velocity + away * 50.0f );
	// The displaced pilot is a temporary animated attachment, never a second driver.
	idAnimator *anim = oldPilot->GetAnimator( );
	const int	clip = anim->GetAnim( "BOTH_VS_MOUNTTHROWEE" );
	oldPilot->spawnArgs.SetInt( "throwPilotUntil", gameLocal.time + anim->AnimLength( clip ) );
	oldPilot->spawnArgs.SetInt( "throwPilotContents", oldPilot->GetPhysics( )->GetContents( ) );
	oldPilot->GetPhysics( )->SetContents( 0 );
	oldPilot->GetPhysics( )->SetAxis( target->GetAxis( ) );
	oldPilot->BindToJoint( target, target->GetPosition( 0 )->mDriverJoint, true );
	oldPilot->GetPhysics( )->SetOrigin( vec3_origin );
	anim->ClearAllAnims( gameLocal.time, 0 );
	anim->PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "transfer %d %s to=%s rider=%s displaced=%s until=%d\n", gameLocal.time, GetName( ),
						  target->GetName( ), rider->GetName( ), pilot->GetName( ),
						  oldPilot->spawnArgs.GetInt( "throwPilotUntil" ) );
	}
}

void jkxMount::AbandonSpeeder( idActor *rider, const idVec3 &velocity ) {
	if ( HasDrivers( ) || health <= 0 || EventIsPosted( &EV_MountDeathUpdate ) ||
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return;
	}
	spawnArgs.SetBool( "inactive", true );
	spawnArgs.SetVector( "outOfControlVelocity", velocity );
	physicsObj.SetLinearVelocity( velocity );
	PostEventMS( &EV_MountDeathUpdate, 10000, rider, rider, health, vec3_origin, INVALID_JOINT );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "abandon %d %s velocity=%s\n", gameLocal.time, GetName( ), velocity.ToString( 1 ) );
	}
}
