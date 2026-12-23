#include "../../../Game_local.h"
#include "../../mp/Player.h"
#include "../../vehicle/Boarding.h"
#include "../../vehicle/Mount.h"

bool jkxMount::OwnsSeatMP( const idActor &driver ) const {
	if ( !driver.IsType( jkxMultiplayerPlayer::Type ) ) {
		return false;
	}
	const jkxMultiplayerPlayer &player = static_cast<const jkxMultiplayerPlayer &>( driver );
	return jkx::CanResolveMountMP( pilotSpawnId, pilotLife, gameLocal.GetSpawnId( &driver ), player.MountLifeMP( ),
								   GetInstance( ) == player.GetInstance( ), fl.networkStale || player.fl.networkStale,
								   player.health > 0, player.spectating );
}

void jkxMount::CheckPilotMP( ) {
	if ( !pilotSpawnId || GetNumPositions( ) != 1 ) {
		return;
	}
	idActor *driver = GetPosition( 0 )->GetDriver( );
	if ( !driver ) {
		// A disconnected client may have been freed before the vehicle ticks.
		pilotSpawnId					= 0;
		pilotLife						= 0;
		boardingPose					= 0;
		GetPosition( 0 )->fl.inputValid = false;
		if ( drivers ) {
			UpdateDrivers( -1 );
		}
		return;
	}
	if ( driver->GetVehicleController( ).GetVehicle( ) != this ) {
		RemoveDriver( 0, true );
	} else if ( !OwnsSeatMP( *driver ) ) {
		driver->ProcessEvent( &AI_PostExitVehicle, true );
	}
}

void jkxMount::ReleaseReplicaMP( ) {
	if ( gameLocal.isClient && GetNumPositions( ) == 1 ) {
		idActor *driver = GetPosition( 0 )->GetDriver( );
		if ( driver ) {
			driver->ReleaseMountMP( this );
		}
	}
}

bool jkxMount::ClientStale( ) {
	ReleaseReplicaMP( );
	return rvVehicleAnimated::ClientStale( );
}

// Q4's position snapshot contains only the weapon index. The player bind
// identifies a joint but can outlive a pilot's life, so require both records.
void jkxMount::WriteToSnapshot( idBitMsgDelta &msg ) const {
	rvVehicleAnimated::WriteToSnapshot( msg );
	msg.WriteLong( pilotSpawnId );
	msg.WriteLong( pilotLife );
	msg.WriteByte( modelChoice + 1 );
	msg.WriteLong( health );
	msg.WriteFloat( speed );
	msg.WriteLong( turboTime );
	msg.WriteBits( boardingPose, 2 );
	msg.WriteLong( boardingStart );
	msg.WriteLong( spawnArgs.GetInt( "boardingUntil" ) );
	msg.WriteBits( spawnArgs.GetBool( "vehFlying" ), 1 );
}

void jkxMount::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	rvVehicleAnimated::ReadFromSnapshot( msg );
	viewAxis		   = viewAngles.ToMat3( );
	const int incoming = msg.ReadLong( );
	const int life	   = msg.ReadLong( );
	if ( incoming != pilotSpawnId || life != pilotLife ) {
		ReleaseReplicaMP( );
		pilotSpawnId = incoming;
		pilotLife	 = life;
	}
	const int choice = msg.ReadByte( ) - 1;
	if ( choice >= 0 && choice != modelChoice ) {
		const char *model = spawnArgs.GetString( va( "vehicleModel_%d", choice ) );
		if ( *model ) {
			modelChoice = choice;
			SetModel( model );
			spawnArgs.Set( "model", model );
		}
	}
	health		  = msg.ReadLong( );
	speed		  = msg.ReadFloat( );
	turboTime	  = msg.ReadLong( );
	boardingPose  = msg.ReadBits( 2 );
	boardingStart = msg.ReadLong( );
	spawnArgs.SetInt( "boardingUntil", msg.ReadLong( ) );
	spawnArgs.SetBool( "vehFlying", msg.ReadBits( 1 ) != 0 );
	UpdateVisuals( );
}

void jkxMount::ClientPredictionThink( ) {
	// rvVehicleAnimated normally calls Think on clients. Never replay
	// pilot orders, projectile creation or collision damage on a replica.
	if ( GetNumPositions( ) != 1 || fl.networkStale ) {
		return;
	}
	idActor *previous = GetPosition( 0 )->GetDriver( );
	if ( previous ) {
		previous->ResolveMountMP( );
	}
	idEntityPtr<idEntity> ref;
	if ( pilotSpawnId && ref.SetSpawnId( pilotSpawnId ) ) {
		idEntity *candidate = ref.GetEntity( );
		if ( candidate && candidate != previous && candidate->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<idActor *>( candidate )->ResolveMountMP( );
		}
	}
	idActor *pilot = GetPosition( 0 )->GetDriver( );
	if ( pilot && boardingPose && gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		const bool	animal = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
		const char *pose  = jkx::BoardingAnimJK3( animal, boardingPose == 1 ? 1.0f : boardingPose == 2 ? -1.0f : 0.0f );
		idAnimator *rider = pilot->GetAnimator( );
		const int	clip  = rider->GetAnim( pose );
		if ( clip && ( rider->CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ||
					   rider->CurrentAnim( ANIMCHANNEL_ALL )->GetStartTime( ) != boardingStart ) ) {
			rider->PlayAnim( ANIMCHANNEL_ALL, clip, boardingStart, 0 );
		}
	}
	AttachRiders( );
	UpdateAnimation( );
	Present( );
	UpdateExhaust( );
}
