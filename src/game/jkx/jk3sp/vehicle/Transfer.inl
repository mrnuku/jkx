// Copyright (C) 2026 JKX
#include "Transfer.h"

// G_CanJumpToEnemyVeh considers the rider's current enemy. The enemy's
// attention affects G_ChooseLookEnemy's rating, not boarding permission.
bool jkxMount::JumpToEnemyVeh( idActor &driver, int side ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || !driver.IsType( idPlayer::Type ) ||
		 spawnArgs.FindKey( "transferTarget" ) || !side ||
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	idActor *pilot = jkx::PlayerLookEnemy( static_cast<idPlayer &>( driver ) );
	if ( !pilot || !pilot->IsType( jkxNPC::Type ) || pilot->health <= 0 ||
		 !pilot->GetAnimator( )->GetAnim( "BOTH_VS_MOUNTTHROWEE" ) ) {
		return false;
	}
	rvVehicle *vehicle = pilot->GetVehicleController( ).GetVehicle( );
	if ( !vehicle || vehicle == this || !vehicle->IsType( jkxMount::Type ) ||
		 idStr::Icmp( vehicle->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ||
		 vehicle->GetPosition( 0 )->GetDriver( ) != pilot || vehicle->health <= 0 || vehicle->IsLocked( ) ||
		 vehicle->IsFrozen( ) || vehicle->IsFlipped( ) || vehicle->spawnArgs.GetBool( "inactive" ) ||
		 gameLocal.time < vehicle->spawnArgs.GetInt( "boardingUntil" ) ) {
		return false;
	}
	jkxMount *target = static_cast<jkxMount *>( vehicle );
	if ( target->vfl.scripted || target->spawnArgs.GetBool( "autonomous" ) ) {
		return false;
	}
	idVec3 delta = pilot->GetPhysics( )->GetOrigin( ) - driver.GetPhysics( )->GetOrigin( );
	const float height = delta.z;
	int jumpSide = jkx::SavedJumpSideJK3( gameLocal.time, spawnArgs.GetInt( "safeJumpMountTime" ),
										   spawnArgs.GetFloat( "safeJumpMountRightDot" ), side, height );
	if ( !jumpSide ) {
		// Before the first physics tick after restore only velocity is available.
		const float magnitude = resultSpeed >= 0 ? resultSpeed : physicsObj.GetLinearVelocity( ).Length( );
		const float otherSpeed = target->resultSpeed >= 0 ? target->resultSpeed : target->physicsObj.GetLinearVelocity( ).Length( );
		const float distance = delta.Normalize( );
		const float right = -( delta * viewAxis[ 1 ] );
		const float alignment = viewAxis[ 0 ] * target->viewAxis[ 0 ];
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf(
				"jumpCheck %d %s target=%s distance=%.1f dz=%.1f speeds=%.1f/%.1f side=%.2f alignment=%.2f\n",
				gameLocal.time, GetName( ), target->GetName( ), distance, height, magnitude, otherSpeed, right, alignment );
		}
		if ( !jkx::CanJumpToEnemyVeh( distance, height, magnitude, otherSpeed, side, right, alignment ) ) {
			return false;
		}
		spawnArgs.SetInt( "safeJumpMountTime", gameLocal.time + 3000 + gameLocal.random.RandomInt( 1001 ) );
		spawnArgs.SetFloat( "safeJumpMountRightDot", right );
		jumpSide = right > 0 ? 1 : -1;
	}
	if ( !driver.GetAnimator( )->GetAnim( jumpSide > 0 ? "BOTH_VS_MOUNTTHROW_L" : "BOTH_VS_MOUNTTHROW_R" ) ) {
		return false;
	}
	// Q4 binds both actors into physics teams. Pin the destination as well
	// as both riders until those teams can safely change after physics.
	spawnArgs.SetInt( "transferTarget", gameLocal.GetSpawnId( target ) );
	PostEventMS( &EV_MountTransfer, 0, &driver, pilot, jumpSide );
	return true;
}

void jkxMount::Event_Transfer( idEntity *rider, idEntity *pilot, int side ) {
	const int destination = spawnArgs.GetInt( "transferTarget" );
	spawnArgs.Delete( "transferTarget" );
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || !rider || !pilot || rider->health <= 0 ||
		 pilot->health <= 0 || health <= 0 || IsLocked( ) || GetPosition( 0 )->GetDriver( ) != rider ||
		 !pilot->IsType( jkxNPC::Type ) || !rider->IsType( idPlayer::Type ) ) {
		return;
	}
	jkxNPC	  *oldPilot = static_cast<jkxNPC *>( pilot );
	rvVehicle *vehicle	= oldPilot->GetVehicleController( ).GetVehicle( );
	if ( !vehicle || !vehicle->IsType( jkxMount::Type ) || gameLocal.GetSpawnId( vehicle ) != destination ||
		 vehicle->GetPosition( 0 )->GetDriver( ) != pilot || vehicle->health <= 0 || vehicle->IsLocked( ) ||
		 vehicle->IsFrozen( ) || vehicle->IsFlipped( ) || vehicle->spawnArgs.GetBool( "inactive" ) ||
		 gameLocal.time < vehicle->spawnArgs.GetInt( "boardingUntil" ) ) {
		return;
	}
	jkxMount *target = static_cast<jkxMount *>( vehicle );
	if ( vfl.scripted || target->vfl.scripted || IsFrozen( ) || IsFlipped( ) || spawnArgs.GetBool( "inactive" ) ||
		 spawnArgs.GetBool( "autonomous" ) || target->spawnArgs.GetBool( "autonomous" ) ||
		 gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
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
	// This is an atomic pilot swap. Both seats must also accept rollback.
	target->spawnArgs.Delete( "reboardAfter" );
	spawnArgs.Delete( "reboardAfter" );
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
	oldPilot->spawnArgs.SetInt( "throwPilotDriver", gameLocal.GetSpawnId( rider ) );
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

void jkxMount::ReleaseThrownPilotJK3SP( idActor &pilot, bool bound ) {
	pilot.spawnArgs.Delete( "throwPilotUntil" );
	pilot.spawnArgs.Delete( "throwPilotDriver" );
	if ( bound ) {
		pilot.Unbind( );
	}
	pilot.GetPhysics( )->SetContents( pilot.spawnArgs.GetInt( "throwPilotContents" ) );
	pilot.spawnArgs.Delete( "throwPilotContents" );
}

void jkxMount::EjectOldPilotJK3SP( ) {
	// EjectAll visits the old pilot after the current pilot, before radius
	// damage. The temporary joint binding is saved with the throwee.
	for ( idEntity *part = GetNextTeamEntity( ); part; part = part->GetNextTeamEntity( ) ) {
		if ( part->GetBindMaster( ) != this || !part->IsType( jkxNPC::Type ) ||
			 !part->spawnArgs.FindKey( "throwPilotUntil" ) ) {
			continue;
		}
		idActor	  *pilot = static_cast<idActor *>( part );
		idVec3	   origin;
		idMat3	   axis;
		const bool clear = FindRiderExitPoint( 0, origin, axis, pilot );
		ReleaseThrownPilotJK3SP( *pilot, true );
		if ( clear ) {
			pilot->GetPhysics( )->SetOrigin( origin );
			pilot->GetPhysics( )->SetAxis( axis );
		}
		return;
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
	StartDeathDelay( 10000, rider, rider, health, vec3_origin, INVALID_JOINT );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "abandon %d %s velocity=%s\n", gameLocal.time, GetName( ), velocity.ToString( 1 ) );
	}
}
