// Copyright (C) 2026 JKX
#include "Effects.h"
#include "../../weapon/ThermalShockwave.h"
#include "ShipPart.inl"

static void SampleEngineJK3MP( idDict &args, float speed ) {
	if ( !args.FindKey( "snd_soundEngineStart" ) ) {
		return;
	}
	const bool stopped = args.GetBool( "vehEngineStopped" );
	if ( jkx::EngineStartsJK3MP( stopped, speed ) ) {
		args.SetBool( "vehEngineStartPending", true );
	}
	if ( stopped != ( speed == 0 ) ) {
		args.SetBool( "vehEngineStopped", speed == 0 );
	}
}

void jkxMount::UpdateEffectsJK3MP( ) {
	if ( IsHidden( ) || vfl.dead ) {
		spawnArgs.Delete( "vehEngineStartPending" );
		return;
	}
	// CG_VehicleEffects uses the listener's movement speed and view
	// direction, even for an observer who isn't driving another hull.
	idPlayer  *viewer = gameLocal.GetLocalPlayer( );
	const bool first  = spawnArgs.FindKey( "snd_soundFlyBy" ) != NULL;
	const bool second = spawnArgs.FindKey( "snd_soundFlyBy2" ) != NULL;
	if ( viewer && ( first || second ) && viewer->GetVehicleController( ).GetVehicle( ) != this ) {
		const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( viewer->GetPlayerPhysics( ) );
		if ( jkx::VehicleFlyByJK3MP( gameLocal.time, spawnArgs.GetInt( "vehLastFlyBy" ), speed, physics.GetMoveSpeed( ),
									 ( renderEntity.origin - physics.GetOrigin( ) ).LengthSqr( ),
									 viewer->viewAngles.ToForward( ) * renderEntity.axis[ 0 ] ) ) {
			// A local sound choice must not advance the server's damage RNG.
			idRandom	choice( gameLocal.time + entityNumber );
			const char *key = first && ( !second || choice.RandomInt( 2 ) ) ? "snd_soundFlyBy" : "snd_soundFlyBy2";
			StartSound( key, SND_CHANNEL_ANY, 0, false, NULL );
			spawnArgs.SetInt( "vehLastFlyBy", gameLocal.time );
		}
	}
	// A listen server observes the hull directly. Remote pilots can
	// re-simulate input, so use only received speeds for their edge.
	if ( gameLocal.isServer ) {
		SampleEngineJK3MP( spawnArgs, speed );
	}
	if ( spawnArgs.GetBool( "vehEngineStartPending" ) ) {
		spawnArgs.Delete( "vehEngineStartPending" );
		StartSound( "snd_soundEngineStart", SND_CHANNEL_ANY, 0, false, NULL );
	}
	if ( !spawnArgs.FindKey( "fx_vehBurn" ) ) {
		return;
	}
	const int removed = spawnArgs.GetInt( "vehRemovedSurfaces" );
	const int previous = spawnArgs.GetInt( "vehDebrisSurfaces" );
	const int detached = jkx::DetachedSurfacesJK3MP( removed, previous );
	if ( previous != removed ) {
		spawnArgs.SetInt( "vehDebrisSurfaces", removed );
	}
	if ( removed && spawnArgs.GetBool( "veh_surfDestruction" ) ) {
		// CG_CreateSurfaceDebris precedes the 50 ms throttle. A missing
		// wing suppresses normal exhaust. Gear has no flame marker.
		const char *const tags[]  = { "l_wingdamage", "l_wingdamage", "r_wingdamage", "r_wingdamage", "nosedamage" };
		bool			  missing = false;
		for ( int i = 0; i < 5; ++i ) {
			if ( jkx::ShipSurfaceMaskJK3MP( spawnArgs, removed & ( 4 << i ) ) ) {
				missing = true;
				// Emit one burst when a surface first disappears. The fire
				// below continues on subsequent frames.
				idVec3 point;
				idVec3 normal;
				if ( ( detached & ( 4 << i ) ) && spawnArgs.FindKey( "fx_vehDetached" ) &&
					 VehiclePulse( tags[ i ], "fx_vehDetached", true, &point, &normal ) ) {
					// CG_CreateSurfaceDebris throws the model along the ship's
					// forward axis, independently of the damage bolt's normal.
					jkxThermalShockwave::Detonate( *this, point, &normal );
					jkxShipPart::Launch( *this, jkx::ShipPartKeyJK3MP( i ), point, renderEntity.axis[ 0 ], 4 << i );
					StartSound( "snd_vehDetached", SND_CHANNEL_ANY, 0, false, NULL );
				}
				VehiclePulse( tags[ i ], "fx_vehBurn", true );
			}
		}
		if ( missing ) {
			return;
		}
	}
	const int now = gameLocal.time;
	if ( !jkx::VehiclePulseDueJK3MP( now, nextVehicleFX ) ) {
		return;
	}
	nextVehicleFX	 = now + 50;
	const bool turbo = now < turboTime;
	const int  flags = spawnArgs.GetInt( "vehDamageFlags" );
	// Keep presentation draws off the authoritative damage RNG.
	idRandom random( now + entityNumber );
	const bool burner = !Fighter( ) && spawnArgs.GetInt( "burnerDelay" ) > 0;
	if ( jkx::VehicleExhaustJK3MP( speed, turbo, burner || spawnArgs.FindKey( "fx_vehExhaust" ) != NULL,
								   spawnArgs.FindKey( "fx_vehTurbo" ) != NULL ) ) {
		const char *effect = turbo ? "fx_vehTurbo" : "fx_vehExhaust";
		const int	range  = jkx::ExhaustDrawRangeJK3MP( flags );
		for ( int i = 1; i <= 4; ++i ) {
			const idStr tag = va( "exhaust%d", i );
			if ( !spawnArgs.FindKey( tag + "Bone0" ) ) {
				break;
			}
			if ( range && !random.RandomInt( range ) ) {
				continue;
			}
			if ( Fighter( ) ) {
				VehiclePulse( tag, effect );
			} else {
				// The arena speeder uses a flat forward vector rather than
				// the campaign's matrix at the exhaust.
				idVec3 port;
				if ( TagPoint( tag, port ) ) {
					idAngles flat	  = renderEntity.axis.ToAngles( );
					flat.pitch		  = 0;
					const idMat3 axis = flat.ToMat3( );
					const idVec3 point = renderEntity.origin + port * axis;
					if ( burner && !turbo ) {
						EmitBurner( i, point, axis );
					} else {
						gameLocal.PlayEffect( spawnArgs, effect, point, axis );
					}
				}
			}
		}
	}
	if ( health <= 0 ) {
		gameLocal.PlayEffect( spawnArgs, "fx_vehBurn", renderEntity.origin, idVec3( 0, 0, 1 ).ToMat3( ) );
	}
	// One draw covers all regions. Heavy damage adds the second graph.
	if ( flags && !random.RandomInt( 6 ) ) {
		const char *const tags[] = { "nosedamage", "exhaust1", "r_wingdamage", "l_wingdamage" };
		for ( int i = 0; i < 4; ++i ) {
			if ( ( flags & ( 0x11 << i ) ) && spawnArgs.FindKey( "fx_vehInjure" ) ) {
				VehiclePulse( tags[ i ], "fx_vehInjure", true );
			}
			if ( ( flags & ( 0x10 << i ) ) && spawnArgs.FindKey( "fx_vehDamage" ) ) {
				VehiclePulse( tags[ i ], "fx_vehDamage", true );
			}
		}
	}
}
