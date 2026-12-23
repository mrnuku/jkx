#include "Hyperspace.h"

void jkxMount::WriteHyperspaceJK3MP( idBitMsgDelta &msg ) const {
	msg.WriteLong( hyperSpaceTime );
	msg.WriteBits( hyperReady, 1 );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( hyperAngles[ i ] );
	}
	msg.WriteLong( turnaroundTime );
	msg.WriteVec3( turnaroundPoint );
}

void jkxMount::ReadHyperspaceJK3MP( const idBitMsgDelta &msg ) {
	hyperSpaceTime = msg.ReadLong( );
	hyperReady	   = msg.ReadBits( 1 ) != 0;
	for ( int i = 0; i < 3; ++i ) {
		hyperAngles[ i ] = msg.ReadFloat( );
	}
	turnaroundTime	= msg.ReadLong( );
	turnaroundPoint = msg.ReadVec3( );
}

static idEntity *FlightMarkerJK3MP( idEntity &volume, const char *key ) {
	const char *target = volume.spawnArgs.GetString( key );
	// G_Find returns the first matching point, with no random target selection.
	for ( int i = 0; *target && i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *marker = gameLocal.entities[ i ];
		if ( marker && marker->GetInstance( ) == volume.GetInstance( ) &&
			 !idStr::Icmp( target, marker->spawnArgs.GetString( "source_targetname" ) ) ) {
			return marker;
		}
	}
	gameLocal.Error( "%s missing flight marker %s '%s'", volume.GetName( ), key, target );
	return NULL;
}

void jkxMount::FlightTriggerJK3MP( idEntity &volume, bool jump ) {
	const int  now	  = gameLocal.time;
	const bool active = jkx::InHyperspaceJK3MP( now, hyperSpaceTime );
	if ( active && ( !jump || !hyperReady || now - hyperSpaceTime < jkx::hyperTransfer ) ) {
		return;
	}
	idEntity *entry = FlightMarkerJK3MP( volume, "source_target" );
	if ( !entry ) {
		return;
	}
	if ( !active ) {
		if ( !HasDrivers( ) || spawnArgs.GetInt( "vehRemovedSurfaces" ) ) {
			Damage( this, this, vec3_origin, "damage_impact", 99999, INVALID_JOINT );
			return;
		}
		if ( jump ) {
			hyperSpaceTime = now;
			hyperAngles	   = entry->spawnArgs.GetAngles( "source_angles" );
			hyperReady	   = false;
		} else {
			turnaroundTime	= now + 2 * volume.spawnArgs.GetInt( "traveltime" );
			turnaroundPoint = entry->GetPhysics( )->GetOrigin( );
		}
		return;
	}

	idEntity *exit = FlightMarkerJK3MP( volume, "source_target2" );
	if ( !exit ) {
		return;
	}
	hyperReady		   = false;
	const idVec3 local = ( physicsObj.GetOrigin( ) - entry->GetPhysics( )->GetOrigin( ) ) *
						 entry->spawnArgs.GetAngles( "source_angles" ).ToMat3( ).Transpose( );
	hyperAngles		   = exit->spawnArgs.GetAngles( "source_angles" );
	viewAngles		   = hyperAngles;
	viewAxis		   = viewAngles.ToMat3( );
	// TeleportPlayer offsets one unit vertically. The native bind carries the
	// pilot through the same transform without a second teleport or unbind.
	physicsObj.SetOrigin( exit->GetPhysics( )->GetOrigin( ) + local * viewAxis + idVec3( 0, 0, 1 ) );
	physicsObj.SetLinearVelocity( viewAxis[ 0 ] * 400.0f );
	StartSound( "snd_hyperEnd", SND_CHANNEL_ANY, 0, true, NULL );
}

bool jkxMount::ForceHeadingJK3MP( const rvVehiclePosition &seat ) {
	const bool jump = jkx::InHyperspaceJK3MP( gameLocal.time, hyperSpaceTime );
	if ( !jump && turnaroundTime <= gameLocal.time ) {
		return false;
	}
	rvVehiclePosition *input	 = GetPosition( 0 );
	input->mInputCmd.upmove		 = 127;
	input->mInputCmd.forwardmove = 0;
	input->mInputCmd.rightmove	 = 0;
	const float seconds			 = MS2SEC( gameLocal.GetMSec( ) );
	if ( jump ) {
		int matchedAxes = 0;
		for ( int i = 0; i < 3; ++i ) {
			const float delta = idMath::AngleDelta( hyperAngles[ i ], viewAngles[ i ] );
			if ( jkx::HyperAlignedJK3MP( delta, seconds ) ) {
				viewAngles[ i ] = hyperAngles[ i ];
				++matchedAxes;
			} else {
				const float angle = viewAngles[ i ] + jkx::HyperTurnJK3MP( delta, seconds );
				viewAngles[ i ]	  = i == 1 ? idMath::AngleNormalize360( angle ) : idMath::AngleNormalize180( angle );
			}
		}
		if ( gameLocal.time - hyperSpaceTime < jkx::hyperTransfer ) {
			if ( matchedAxes != 3 ) {
				// Time spent facing the portal does not consume any travel time.
				hyperSpaceTime += gameLocal.GetMSec( );
			} else {
				hyperReady = true;
			}
		}
	} else {
		const idAngles target = ( turnaroundPoint - physicsObj.GetOrigin( ) ).ToAngles( );
		viewAngles.yaw -= idMath::AngleDelta( seat.mInputAngles.yaw, target.yaw ) * 0.6f * seconds;
		viewAngles.pitch -= idMath::AngleDelta( seat.mInputAngles.pitch, target.pitch ) * 0.6f * seconds;
		viewAngles.Normalize180( );
	}
	idActor *pilot = seat.GetDriver( );
	if ( pilot && pilot->IsType( idPlayer::Type ) ) {
		static_cast<idPlayer *>( pilot )->SetViewAngles( idAngles( 0, viewAngles.yaw, 0 ) );
	}
	const float limit = spawnArgs.GetFloat( "veh_pitchLimit", "-1" );
	if ( limit >= 0 && !gameLocal.serverInfo.GetBool( "bg_fighterAltControl" ) &&
		 !spawnArgs.GetInt( "vehRemovedSurfaces" ) && spawnArgs.GetInt( "electrifyTime" ) < gameLocal.time ) {
		viewAngles.pitch = idMath::ClampFloat( -limit, limit, viewAngles.pitch );
	}
	return true;
}
