#include "../../Game_local.h"
#include "Mount.h"
#include "Boarding.h"

CLASS_DECLARATION( rvVehicleAnimated, jkxMount )
EVENT( EV_Activate, jkxMount::Event_Mount )
END_CLASS

void jkxMount::Spawn( ) {
	if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3SP ||
		 GetNumPositions( ) != 1 || !spawnArgs.FindKey( "veh_type" ) ) {
		gameLocal.Warning( "Invalid campaign mount %s", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health		  = spawnArgs.GetInt( "veh_armor" );
	healthMax	  = health;
	fl.takedamage = health > 0;
	animator.CycleAnim( ANIMCHANNEL_ALL, animator.GetAnim( "idle" ), gameLocal.time, 0 );
}

void jkxMount::Event_Mount( idEntity *activator ) {
	if ( activator && activator->IsType( idActor::Type ) ) {
		activator->ProcessEvent( &AI_EnterVehicle, this );
	}
}

int jkxMount::AddDriver( int position, idActor *driver ) {
	if ( !jkx::CanBoardDriverSeat( position, driver && !driver->IsInVehicle( ), driver ? driver->health : 0, health,
								   IsLocked( ) || spawnArgs.GetBool( "inactive" ) ) ||
		 IsFrozen( ) || GetPosition( 0 )->IsOccupied( ) || vfl.scripted ) {
		return -1;
	}
	const int added = rvVehicleAnimated::AddDriver( position, driver );
	if ( added >= 0 && spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s driver %s\n", gameLocal.time, GetName( ), driver->GetName( ) );
	}
	return added;
}

bool jkxMount::RemoveDriver( int position, bool force ) {
	if ( !rvVehicleAnimated::RemoveDriver( position, force ) ) {
		return false;
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s released force=%d\n", gameLocal.time, GetName( ), force );
	}
	return true;
}

void jkxMount::GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) {
	const rvVehiclePosition *seat = GetPosition( position );
	axis						  = seat->fl.inputValid ? seat->mInputAngles.ToMat3( ) : viewAxis;
	const idVec3 pivot			  = physicsObj.GetOrigin( ) + seat->mEyeOffset * viewAxis;
	const idVec3 goal			  = pivot - axis[ 0 ] * spawnArgs.GetFloat( "veh_cameraRange" ) +
									idVec3( 0, 0, spawnArgs.GetFloat( "veh_cameraVertOffset" ) );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, pivot, goal, MASK_SOLID, this );
	origin = trace.endpos;
}

void jkxMount::Think( ) {
	// Keep Q4's seat and physics tick without accumulating a second root delta.
	rvVehicle::Think( );
}

void jkxMount::RunPrePhysics( ) {
	rvVehicleAnimated::RunPrePhysics( );
	physicsObj.SetDelta( vec3_origin );
}

void jkxMount::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( speed );
	savefile->WriteInt( turboTime );
}

void jkxMount::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( speed );
	savefile->ReadInt( turboTime );
}
