#include "Volley.h"
#include "../weapon/WeaponRocket.h"
#include "../weapon/BoltProjectile.h"
#include "../weapon/SaberBlade.h"

static idVec3 VehicleShotOriginJK3( const jkxMount &ride ) {
	// WriteCampaignVehicles translates Raven's actor origin to Q4's foot plane.
	idVec3 origin = ride.GetPhysics( )->GetOrigin( );
	origin.z	  = jkx::VehicleOriginHeightJK3( origin.z );
	return origin;
}

void jkxMount::RechargeWeapons( ) {
	// Update runs even with no pilot. The next unit starts a new interval,
	// without catching up on the time the bank spent at full capacity.
	for ( int bank = 0; bank < 4; ++bank ) {
		const bool turret = bank >= 2;
		const int  slot	  = bank % 2 + 1;
		idStr	   prefix = va( turret ? "veh_turret%d" : "veh_weap%d", slot );
		if ( !*spawnArgs.GetString( turret ? prefix + "Weap" : prefix ) ) {
			continue;
		}
		const int	maximum	 = spawnArgs.GetInt( prefix + "AmmoMax" );
		const int	interval = spawnArgs.GetInt( prefix + "AmmoRechargeMS" );
		const idStr rounds	 = va( turret ? "turretRounds%d" : "rounds%d", slot );
		const idStr last	 = va( turret ? "turretLastAmmoInc%d" : "lastAmmoInc%d", slot );
		const int	ammo	 = spawnArgs.GetInt( rounds, va( "%d", maximum ) );
		if ( jkx::RechargeRoundJK3( gameLocal.time, spawnArgs.GetInt( last ), interval, ammo, maximum ) ) {
			spawnArgs.SetInt( last, gameLocal.time );
			spawnArgs.SetInt( rounds, ammo + 1 );
		}
	}
}

void jkxMount::ToggleWeaponsJK3MP( ) {
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ||
		 !GetPosition( 0 )->IsOccupied( ) || gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return;
	}
	// Both optional banks respond to the same holdable-button edge.
	for ( int i = 1; i <= 2; ++i ) {
		if ( spawnArgs.GetInt( va( "veh_weap%dLink", i ) ) == 1 ) {
			const idStr key = va( "weaponLinked%d", i );
			spawnArgs.SetBool( key, !spawnArgs.GetBool( key ) );
		}
	}
}

bool jkxMount::VehicleCameraTraceJK3MP( idActor &pilot, const idVec3 &end, float best, trace_t &hit ) {
	const idVec3 origin	  = VehicleShotOriginJK3( *this );
	const float	 strafe	  = spawnArgs.GetInt( "fighterStrafe" ) / 2000.0f;
	const float	 range	  = jkx::StrafeRangeJK3MP( spawnArgs.GetFloat( "veh_cameraRange" ), strafe );
	const float	 lateral  = jkx::StrafeOffsetJK3MP( spawnArgs.GetFloat( "veh_cameraHorzOffset" ), strafe );
	float		 vertical = spawnArgs.GetFloat( "veh_cameraVertOffset" );
	idAngles	 angles	  = viewAngles;
	if ( spawnArgs.GetBool( "veh_cameraPitchDependantVertOffset" ) ) {
		const float pitch = idMath::AngleNormalize180( GetPosition( 0 )->mInputAngles.pitch );
		vertical		  = jkx::SeatHeight( pitch, false );
		angles.pitch -= pitch * 0.75f;
	} else {
		angles.pitch += spawnArgs.GetFloat( "veh_cameraPitchOffset" );
	}
	if ( !gameLocal.serverInfo.GetBool( "bg_fighterAltControl" ) ) {
		angles.pitch = idMath::ClampFloat( -80, 80, idMath::AngleNormalize180( angles.pitch ) );
	}
	const idVec3   focus = pilot.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, pilot.EyeHeight( ) );
	const idVec3   ideal = focus + idVec3( 0, 0, vertical );
	const idBounds camera( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, focus, ideal, camera, MASK_SOLID | CONTENTS_PLAYERCLIP, this );
	const idVec3 target = trace.endpos;
	gameLocal.TraceBounds( this, trace, target, ideal - angles.ToForward( ) * range, camera,
						   MASK_SOLID | CONTENTS_PLAYERCLIP, this );
	idVec3 eye = trace.endpos;
	if ( lateral ) {
		idVec3 axis = target - eye;
		if ( !axis.Normalize( ) || !axis.x || !axis.y ) {
			axis = angles.ToForward( );
		}
		eye += axis.ToAngles( ).ToMat3( )[ 1 ] * lateral;
	}
	idVec3 ray = end - eye;
	if ( !ray.Normalize( ) ) {
		return false;
	}
	gameLocal.TracePoint( this, hit, eye, eye + ray * jkx::crosshairAccuracyJK3MP, CONTENTS_SOLID | CONTENTS_BODY,
						  this );
	return jkx::CameraHitJK3MP( hit.fraction, ( eye - origin ).Length( ), spawnArgs.GetFloat( "veh_length" ), best );
}

void jkxMount::VehicleSightJK3MP( idVec3 &start, idVec3 &direction ) const {
	start = VehicleShotOriginJK3( *this );
	start.z += jkx::SightHeightJK3MP( ConfiguredWalker( ), spawnArgs.GetFloat( "veh_height" ) );
	direction = viewAngles.ToForward( );
}

void jkxMount::VehicleAimJK3MP( idActor &pilot, bool correct, const idVec3 &muzzle, idVec3 &direction ) {
	const idVec3 origin	  = VehicleShotOriginJK3( *this );
	idVec3		 axis	  = viewAngles.ToForward( );
	const float	 distance = gameLocal.world ? gameLocal.world->spawnArgs.GetFloat( "distanceCull", "6000" ) : 6000;
	trace_t		 hit;
	bool		 camera = false;
	if ( pilot.IsType( idPlayer::Type ) &&
		 ( ConfiguredWalker( ) || jkx::FighterCameraRayJK3MP( Fighter( ), distance ) ) ) {
		idVec3 start;
		VehicleSightJK3MP( start, axis );
		const idVec3 end = start + axis * distance;
		gameLocal.TracePoint( this, hit, start, end, CONTENTS_SOLID | CONTENTS_BODY, this );
		if ( ConfiguredWalker( ) ) {
			direction = hit.endpos - muzzle;
			direction.Normalize( );
			return;
		}
		camera = VehicleCameraTraceJK3MP( pilot, end, hit.fraction * distance, hit );
	}
	if ( !camera ) {
		if ( !correct ) {
			return;
		}
		if ( !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
			axis = idAngles( 0, viewAngles.yaw, 0 ).ToForward( );
		}
		gameLocal.TracePoint( this, hit, origin, origin + axis * 32768, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP,
							  this );
		if ( hit.fraction <= 0 || hit.fraction >= 1 ) {
			return;
		}
	}
	idVec3	  end	 = hit.endpos;
	idEntity *target = gameLocal.GetTraceEntity( hit );
	if ( target && target->IsType( jkxMount::Type ) ) {
		// Raven leads along the crosshair ray, not along lateral target motion.
		end += axis * ( target->GetPhysics( )->GetLinearVelocity( ) * axis );
	}
	direction = end - muzzle;
	direction.Normalize( );
}

void jkxMount::VehicleAimJK3SP( idActor &pilot, const idVec3 &muzzle, idVec3 &direction ) {
	const idVec3 origin = VehicleShotOriginJK3( *this );
	trace_t		 hit;
	gameLocal.TracePoint( this, hit, origin, origin + viewAngles.ToForward( ) * 8192,
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	// The released campaign converges even when the trace misses.
	direction = hit.endpos - muzzle;
	direction.Normalize( );
	idEntity *enemy = pilot.IsType( jkxNPC::Type ) ? static_cast<jkxNPC &>( pilot ).GetEnemy( ) : NULL;
	if ( !enemy ) {
		return;
	}
	rvVehicle *ride =
		enemy->IsType( idActor::Type ) ? static_cast<idActor *>( enemy )->GetVehicleController( ).GetVehicle( ) : NULL;
	idVec3 aim = ( enemy->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( *static_cast<idActor *>( enemy ) )
												  : enemy->GetPhysics( )->GetOrigin( ) ) -
				 muzzle;
	if ( aim.Normalize( ) &&
		 jkx::PilotAimJK3SP( aim * direction, ride && ride->spawnArgs.GetBool( "slideBraking" ) ) ) {
		direction = aim;
	}
}

void jkxMount::TrackMissileJK3MP( idActor &pilot ) {
	const idVec3 origin = VehicleShotOriginJK3( *this );
	const idVec3 end	= origin + viewAngles.ToForward( ) * 16384;
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, origin, end, MASK_PLAYERSOLID, this );
	if ( trace.fraction >= 1 ) {
		trace_t camera;
		if ( VehicleCameraTraceJK3MP( pilot, end, 16384, camera ) ) {
			trace = camera;
		}
	}
	const bool missed = trace.fraction >= 1 || trace.c.entityNum >= ENTITYNUM_NONE || trace.c.entityNum == entityNumber;
	idEntity  *hit	  = missed ? NULL : gameLocal.GetTraceEntity( trace );
	const int  now	  = gameLocal.time;
	const int  deadline = spawnArgs.GetInt( "rocketTargetTime" );
	if ( jkx::DropVehicleLockJK3MP( jkxWeaponRocket::BreakLockJK3MP( hit ), missed, now, deadline ) ) {
		spawnArgs.Delete( "rocketTarget" );
		return;
	}
	bool refreshed = false;
	if ( hit && hit != &pilot && ( hit->IsType( idActor::Type ) || hit->IsType( jkxMount::Type ) ) ) {
		const int number = gameLocal.GetSpawnId( hit );
		if ( !spawnArgs.FindKey( "rocketTarget" ) ||
			 ( number != spawnArgs.GetInt( "rocketTarget" ) && deadline < now ) ) {
			spawnArgs.SetInt( "rocketTarget", number );
			spawnArgs.SetInt( "rocketLockTime", now );
		}
		refreshed = number == spawnArgs.GetInt( "rocketTarget" );
		if ( refreshed ) {
			spawnArgs.SetInt( "rocketTargetTime", now + 500 );
		}
	}
	if ( spawnArgs.FindKey( "rocketTarget" ) ) {
		const bool frozen = spawnArgs.GetBool( "rocketLockFrozen" );
		const bool freeze = jkx::FreezeVehicleLockJK3MP( missed, frozen, refreshed );
		if ( freeze != frozen ) {
			spawnArgs.SetBool( "rocketLockFrozen", freeze );
		}
	}
}
