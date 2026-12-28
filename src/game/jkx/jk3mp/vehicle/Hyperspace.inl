// Copyright (C) 2026 JKX
#include "Hyperspace.h"
#include "FlightBoundary.h"
#include "../../../mp/match/MatchDeadline.h"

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
	const int remaining = jkx::HyperKnockbackRemainingJK3MP( hyperSpaceTime, hyperReady, gameLocal.time );
	if ( remaining ) {
		spawnArgs.SetInt( "vehKnockbackUntil", mpMatchAddMillisecondsClamped( gameLocal.time, remaining ) );
	} else {
		spawnArgs.Delete( "vehKnockbackUntil" );
	}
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

void jkxMount::TouchFlightVolumesJK3MP( ) {
	if ( !gameLocal.isServer || health <= 0 || GetGameTitle( ) != jkx::GAME_JK3 ||
		 gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	// G_TouchTriggers tests all vehicle hulls. Only the subsequent box
	// sweep from shipboundary_think is limited to piloted fighters.
	idClipModel *contacts[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( this, physicsObj.GetAbsBounds( ), CONTENTS_TRIGGER, contacts,
														  MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *volume = contacts[ i ]->GetEntity( );
		if ( !volume ) {
			continue;
		}
		// The SDK already touches triggers on vehicles with touchtriggers set.
		// Other Academy hulls still contact hurt and space brushes without a pilot.
		if ( !touchTriggers && volume->IsType( idTrigger_Hurt::Type ) && volume->spawnArgs.GetBool( "brush_trigger" ) &&
			 physicsObj.ClipContents( contacts[ i ] ) ) {
			trace_t touch = { };
			volume->ProcessEvent( &EV_Touch, this, &touch );
			if ( health <= 0 ) {
				return;
			}
			continue;
		}
		if ( !volume->IsType( jkxFlightBoundary::Type ) || !physicsObj.ClipContents( contacts[ i ] ) ) {
			continue;
		}
		const bool jump = !idStr::Icmp( volume->spawnArgs.GetString( "source_class" ), "trigger_hyperspace" );
		FlightTriggerJK3MP( *volume, jump );
		if ( health <= 0 ) {
			return;
		}
	}
	// PMove applies forced heading to the rider for any vehicle. Fighters
	// apply it inside TurnFighter after updating their oriented hull.
	if ( !Fighter( ) ) {
		rvVehiclePosition *seat = GetPosition( 0 );
		if ( seat->GetDriver( ) && ForceHeadingJK3MP( *seat ) ) {
			seat->mInputAngles = viewAngles;
			viewAxis		   = viewAngles.ToMat3( );
		}
	}
}

void jkxMount::FlightTriggerJK3MP( idEntity &volume, bool jump ) {
	if ( !gameLocal.isServer || health <= 0 || volume.GetInstance( ) != GetInstance( ) ||
		 GetGameTitle( ) != jkx::GAME_JK3 || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const int  now	  = gameLocal.time;
	const bool active = jkx::InHyperspaceJK3MP( now, hyperSpaceTime );
	if ( active && !jkx::FlightTransferJK3MP( jump, hyperReady, now - hyperSpaceTime ) ) {
		return;
	}
	idEntity *entry = FlightMarkerJK3MP( volume, "source_target" );
	if ( !entry ) {
		return;
	}
	if ( !active ) {
		if ( !GetPosition( 0 )->GetDriver( ) || spawnArgs.GetInt( "vehRemovedSurfaces" ) ) {
			Damage( this, this, vec3_origin, "damage_impact", 99999, INVALID_JOINT );
			return;
		}
		if ( jump ) {
			hyperSpaceTime = now;
			hyperAngles	   = entry->spawnArgs.GetAngles( "source_angles" );
			hyperReady	   = false;
		} else {
			const int travel = volume.spawnArgs.GetInt( "traveltime" );
			turnaroundTime	 = mpMatchAddMillisecondsClamped( mpMatchAddMillisecondsClamped( now, travel ), travel );
			turnaroundPoint = entry->GetPhysics( )->GetOrigin( );
			if ( volume.IsType( jkxFlightBoundary::Type ) ) {
				static_cast<jkxFlightBoundary &>( volume ).Refresh( );
			}
		}
		return;
	}

	idEntity *exit = FlightMarkerJK3MP( volume, "source_target2" );
	if ( !exit ) {
		return;
	}
	hyperReady		   = false;
	// Flight hulls are stored at the foot plane. Marker coordinates stay
	// in Raven space. Convert before rotating, especially at banked exits.
	const idVec3 center( 0, 0, jkx::fighterCenterJK3MP );
	const idVec3 local = ( physicsObj.GetOrigin( ) + center - entry->GetPhysics( )->GetOrigin( ) ) *
						 entry->spawnArgs.GetAngles( "source_angles" ).ToMat3( ).Transpose( );
	hyperAngles		   = exit->spawnArgs.GetAngles( "source_angles" );
	viewAngles		   = hyperAngles;
	viewAxis		   = viewAngles.ToMat3( );
	// TeleportPlayer offsets one unit vertically. The native bind carries the
	// pilot through the same transform without a second teleport or unbind.
	physicsObj.SetOrigin( exit->GetPhysics( )->GetOrigin( ) + local * viewAxis - center + idVec3( 0, 0, 1 ) );
	physicsObj.SetLinearVelocity( viewAxis[ 0 ] * 400.0f );
	// TeleportPlayer sets PMF_TIME_KNOCKBACK even on an otherwise
	// knockback-immune fighter. Start at actual contact, which may be late.
	spawnArgs.SetInt( "vehKnockbackUntil", mpMatchAddMillisecondsClamped( now, jkx::hyperKnockback ) );
	StartSound( "snd_hyperEnd", SND_CHANNEL_ANY, 0, true, NULL );
}

bool jkxMount::ForceHeadingJK3MP( const rvVehiclePosition &seat ) {
	idActor						*pilot = seat.GetDriver( );
	const jkx::forcedHeadingMP_t heading =
		jkx::ForcedHeadingJK3MP( gameLocal.time, hyperSpaceTime, turnaroundTime, pilot != NULL );
	if ( heading == jkx::forcedHeadingMP_t::None ) {
		return false;
	}
	if ( heading == jkx::forcedHeadingMP_t::Hold ) {
		return true;
	}
	rvVehiclePosition *input	 = GetPosition( 0 );
	input->mInputCmd.upmove		 = 127;
	input->mInputCmd.forwardmove = 0;
	input->mInputCmd.rightmove	 = 0;
	const float seconds			 = MS2SEC( gameLocal.GetMSec( ) );
	if ( heading == jkx::forcedHeadingMP_t::Jump ) {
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
		const idAngles target =
			( turnaroundPoint - physicsObj.GetOrigin( ) - idVec3( 0, 0, jkx::fighterCenterJK3MP ) ).ToAngles( );
		viewAngles.yaw -= idMath::AngleDelta( seat.mInputAngles.yaw, target.yaw ) * 0.6f * seconds;
		viewAngles.pitch -= idMath::AngleDelta( seat.mInputAngles.pitch, target.pitch ) * 0.6f * seconds;
		viewAngles.Normalize180( );
	}
	if ( pilot && pilot->IsType( idPlayer::Type ) ) {
		static_cast<idPlayer *>( pilot )->SetViewAngles( idAngles( 0, viewAngles.yaw, 0 ) );
	}
	const float limit = spawnArgs.GetFloat( "veh_pitchLimit", "-1" );
	if ( Fighter( ) && limit >= 0 && !UnrestrainedPitchRollJK3MP( ) && !spawnArgs.GetInt( "vehRemovedSurfaces" ) &&
		 spawnArgs.GetInt( "electrifyTime" ) < gameLocal.time ) {
		viewAngles.pitch = idMath::ClampFloat( -limit, limit, viewAngles.pitch );
	}
	return true;
}
