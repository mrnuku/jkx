// Copyright (C) 2026 JKX
#include "../../common/gamesys/WorldSound.h"

// Raven g_vehicles.cpp and SpeederNPC.cpp share one shift deadline for acceleration and rams.
static void VehicleShiftSound( jkxMount &ride ) {
	const idStr key = va( "snd_soundShift%d", 1 + gameLocal.random.RandomInt( 4 ) );
	if ( ride.spawnArgs.FindKey( key ) ) {
		ride.spawnArgs.SetInt( "vehSoundDebounce", gameLocal.time + 1000 + gameLocal.random.RandomInt( 3001 ) );
		PlayMountSound( ride, key, SND_CHANNEL_ANY );
	}
}

static const char *FlyBySound( const idDict &args ) {
	if ( args.FindKey( "snd_soundFlyBy2" ) &&
		 ( !args.FindKey( "snd_soundFlyBy" ) || !gameLocal.random.RandomInt( 2 ) ) ) {
		return "snd_soundFlyBy2";
	}
	return "snd_soundFlyBy";
}

// AI_GalakMech.cpp Pilot_Steer_Vehicle plays the cue on the passing pilot's vehicle.
void jkxMount::PilotFlyBy( idActor &pilot, float distance, float enemySpeed, float alignment ) {
	if ( distance >= 800.0f || physicsObj.GetLinearVelocity( ).LengthSqr( ) <= Square( 500.0f ) ||
		 gameLocal.time < pilot.spawnArgs.GetInt( "flybySoundDebouncer" ) ||
		 ( enemySpeed >= 100.0f && alignment * ( distance / 800.0f ) >= -0.5f ) ||
		 ( !spawnArgs.FindKey( "snd_soundFlyBy" ) && !spawnArgs.FindKey( "snd_soundFlyBy2" ) ) ) {
		return;
	}
	pilot.spawnArgs.SetInt( "flybySoundDebouncer", gameLocal.time + 2000 );
	PlayMountSound( *this, FlyBySound( spawnArgs ), SND_CHANNEL_ANY );
}

// Pilot_Update places the player's cue at the projected obstruction, independent of the moving vehicle.
static void PilotUpdateFlyBy( jkxMount &ride, idActor &driver ) {
	if ( gameLocal.time < driver.spawnArgs.GetInt( "flybySoundArchitectureDebounce" ) ) {
		return;
	}
	driver.spawnArgs.SetInt( "flybySoundArchitectureDebounce", gameLocal.time + 300 );
	const idVec3 velocity = ride.GetPhysics( )->GetLinearVelocity( );
	if ( velocity.LengthSqr( ) <= Square( 500.0f ) ||
		 ( !ride.spawnArgs.FindKey( "snd_soundFlyBy" ) && !ride.spawnArgs.FindKey( "snd_soundFlyBy2" ) ) ) {
		return;
	}
	const idVec3 start	= driver.GetPhysics( )->GetOrigin( );
	idAngles	 angles = ride.GetAxis( ).ToAngles( );
	angles.roll			= 0;
	const idMat3 axis	= angles.ToMat3( );
	const idVec3 end	= start + velocity * 1.2f - axis[ 1 ] * ( 200.0f * gameLocal.random.CRandomFloat( ) );
	trace_t		 wall;
	gameLocal.TracePoint( &ride, wall, start, end, MASK_SHOT_RENDERMODEL, &ride );
	if ( wall.fraction <= 0 || wall.fraction >= 0.99f || wall.c.normal.z >= 0.5f ||
		 axis[ 0 ] * wall.c.normal >= -0.5f ) {
		return;
	}
	driver.spawnArgs.SetInt( "flybySoundArchitectureDebounce",
							 gameLocal.time + 1000 + gameLocal.random.RandomInt( 1001 ) );
	const char *key	   = FlyBySound( ride.spawnArgs );
	const int	length = jkx::SoundAtSpot( wall.endpos, declManager->FindSound( ride.spawnArgs.GetString( key ) ) );
	if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "flyby %d %s %s length=%d at=%s\n", gameLocal.time, ride.GetName( ), key, length,
						  wall.endpos.ToString( 1 ) );
	}
}

// Academy SP PM_SetVehicleAngles follows the orientation command. The new
// support trace sets angular velocity for the next command, including takeoff.
void jkxMount::SetVehicleAngles( const idVec3 &normal, bool flying, float yaw, bool sliding ) {
	const float previous = spawnArgs.GetFloat( "speederYawDelta" );
	const float spin	 = jkx::SpeederSpinJK3SP( flying, previous, yaw - viewAngles.yaw );
	if ( previous != spin ) {
		spawnArgs.SetFloat( "speederYawDelta", spin );
	}
	viewAngles.yaw		   = yaw;
	const float rollLimit  = spawnArgs.GetFloat( "veh_rollLimit" );
	const float pitchLimit = spawnArgs.GetFloat( "veh_pitchLimit" );
	if ( spawnArgs.GetFloat( "veh_bankingSpeed" ) > 0 && ( rollLimit > 0 || pitchLimit > 0 ) ) {
		const idMat3 level = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
		float		 roll  = 0;
		float		 pitch = 0;
		if ( flying ) {
			pitch = Max( -15.0f, viewAngles.pitch - 1.0f );
		} else {
			// Express the support plane in the vehicle yaw frame.
			const idVec3 local = normal * level.Transpose( );
			const float	 slope = RAD2DEG( idMath::ACos( idMath::ClampFloat( -1, 1, local.z ) ) );
			idVec2		 downhill( local.x, local.y );
			if ( downhill.LengthSqr( ) > 0 ) {
				downhill.Normalize( );
				pitch = downhill.x * slope;
				roll  = ( 1 - idMath::Fabs( downhill.x ) ) * slope * ( downhill.y > 0 ? -1 : 1 );
			}
			pitch = idMath::ClampFloat( viewAngles.pitch - 10, viewAngles.pitch + 10, pitch );
		}
		const float maximum	   = spawnArgs.GetFloat( gameLocal.time < turboTime ? "veh_turboSpeed" : "veh_speedMax" );
		const float rightSpeed = -( physicsObj.GetLinearVelocity( ) * level[ 1 ] );
		if ( !spawnArgs.GetInt( "ramFrames" ) ) {
			viewAngles.roll = jkx::VehicleBankRoll( roll, rightSpeed, maximum, rollLimit, sliding );
		}
		viewAngles.pitch = idMath::ClampFloat( -pitchLimit, pitchLimit, pitch );
		if ( spawnArgs.GetBool( "trace_vehicle" ) &&
			 ( flying || idMath::Fabs( viewAngles.pitch ) > 0.1f || idMath::Fabs( viewAngles.roll ) > 0.1f ) ) {
			gameLocal.Printf( "bank %d %s flying=%d yaw=%.1f pitch=%.1f roll=%.1f side=%.1f\n", gameLocal.time,
							  GetName( ), flying, viewAngles.yaw, viewAngles.pitch, viewAngles.roll, rightSpeed );
		}
	}
	viewAxis = viewAngles.ToMat3( );
}

// SP SpeederNPC.cpp and g_active.cpp. Signed frames preserve the direction through collision.
bool jkxMount::StartStrafeRam( bool right ) {
	const idVec3 velocity  = physicsObj.GetLinearVelocity( );
	const float	 magnitude = velocity.Length( );
	if ( !HasDrivers( ) || spawnArgs.GetInt( "ramFrames" ) || !jkx::CanStrafeRam( 0, magnitude ) ||
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	spawnArgs.SetVector( "ramVelocity", velocity + viewAxis[ 1 ] * ( right ? -magnitude : magnitude ) );
	spawnArgs.SetInt( "ramFrames", right ? 8 : -8 );
	spawnArgs.Delete( "ramVictim" );
	if ( gameLocal.time > spawnArgs.GetInt( "vehSoundDebounce" ) && !gameLocal.random.RandomInt( 2 ) ) {
		VehicleShiftSound( *this );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "ram %d %s right=%d speed=%.1f\n", gameLocal.time, GetName( ), right, magnitude );
	}
	return true;
}

bool jkxMount::StrafeRam( int rightMove, bool flying ) {
	if ( !spawnArgs.GetInt( "ramFrames" ) && !flying ) {
		const int start = spawnArgs.GetInt( "strafeTime" );
		if ( rightMove && !start ) {
			spawnArgs.SetInt( "strafeTime", rightMove > 0 ? gameLocal.time : -gameLocal.time );
		} else if ( !rightMove && start ) {
			spawnArgs.Delete( "strafeTime" );
			if ( jkx::CanStrafeRam( gameLocal.time - idMath::Abs( start ),
									physicsObj.GetLinearVelocity( ).Length( ) ) ) {
				StartStrafeRam( start > 0 );
			}
		}
	}
	return spawnArgs.GetInt( "ramFrames" ) != 0;
}

static void MatrixJumpJK3SP( jkxMount &ride, idPlayer &player ) {
	idPhysics	*body	  = ride.GetPhysics( );
	const idVec3 velocity = body->GetLinearVelocity( );
	const int	 now	  = gameLocal.time;
	if ( &player != gameLocal.GetLocalPlayer( ) || player.spawnArgs.FindKey( "matrixStart" ) ||
		 !jkx::ProbeMatrixJumpJK3SP( now, player.spawnArgs.GetInt( "lastMatrixJumpTime" ), velocity.Length( ),
									 ride.spawnArgs.GetFloat( "speederYawDelta" ) ) ) {
		return;
	}
	// PM_HoverTrace reserves five seconds even for a failed probe. Estimate
	// the apex first, then test the falling hull with doubled horizontal drift.
	player.spawnArgs.SetInt( "lastMatrixJumpTime", now );
	const idVec3 apex = body->GetOrigin( ) + velocity * 0.25f;
	idVec3		 fall = velocity * 2.0f;
	fall.z			  = body->GetGravity( ).z * 1.1f;
	trace_t trace;
	gameLocal.TraceBounds( &ride, trace, apex, apex + fall * 0.25f, body->GetBounds( ), body->GetClipMask( ), &ride );
	if ( !jkx::MatrixJumpClearJK3SP( trace.fraction ) || gameLocal.random.RandomInt( 4 ) != 0 ) {
		return;
	}
	player.spawnArgs.SetInt( "lastMatrixJumpTime", now + 20000 );
	player.StartMatrixEffectSP( );
	if ( player.spawnArgs.FindKey( "matrixStart" ) ) {
		player.spawnArgs.SetInt( "matrixSpeeder", gameLocal.GetSpawnId( &ride ) );
	}
}

void jkxMount::ProcessSpeederCommands( const rvVehiclePosition &seat, const idVec3 &normal, bool flying, float lift,
									   float timeModifier, float prevSpeed, int waterLevel ) {
	const usercmd_t &cmd	   = seat.mInputCmd;
	const bool		 pilot	   = !seat.GetDriver( )->IsType( idPlayer::Type );
	const bool		 wasFlying = spawnArgs.GetBool( "speederWasFlying" );
	const bool		 braking   = spawnArgs.GetBool( "slideBraking" );
	const int		 frames	   = spawnArgs.GetInt( "ramFrames" );
	// g_vehicles calls ProcessOrientCommands before ProcessMoveCommands.
	// Flight overrides a slide, and both suspend the eight-step ram turn.
	const bool turn = frames && !wasFlying && !braking;
	if ( spawnArgs.GetBool( "ramTurn" ) != turn ) {
		spawnArgs.SetBool( "ramTurn", turn );
	}
	float yaw = viewAngles.yaw;
	if ( wasFlying ) {
		yaw = idMath::AngleNormalize180( yaw + spawnArgs.GetFloat( "speederYawDelta" ) );
	} else if ( turn ) {
		viewAngles.roll += jkx::SpeederRamRollJK3SP( frames );
	} else if ( !braking ) {
		yaw = seat.mInputAngles.yaw;
	}
	const bool sliding = jkx::SpeederSlideJK3SP( braking, gameLocal.time, spawnArgs.GetInt( "lastSlideMove" ),
												 turboTime, wasFlying, cmd.forwardmove, viewAngles.roll );
	// Slide braking zeroes the previous throttle, even on release. The
	// ordinary speed increment still runs, independently of physical drift.
	if ( braking ) {
		speed = 0;
	}
	if ( sliding != braking ) {
		spawnArgs.SetBool( "slideBraking", sliding );
		if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "slide %d %s braking=%d speed=%.1f roll=%.1f\n", gameLocal.time, GetName( ), sliding,
							  speed, viewAngles.roll );
		}
	}
	if ( wasFlying != flying ) {
		spawnArgs.SetBool( "speederWasFlying", flying );
	}
	const float maximum	  = spawnArgs.GetFloat( gameLocal.time < turboTime ? "veh_turboSpeed" : "veh_speedMax" );
	const float increment = spawnArgs.GetFloat( "veh_acceleration" ) * timeModifier * ( wasFlying ? 0.4f : 1.0f );
	if ( pilot && ( spawnArgs.GetBool( "pilotYield" ) || spawnArgs.GetBool( "pilotBrake" ) ) ) {
		speed = Max( 0.0f, speed - increment );
	} else if ( pilot && spawnArgs.FindKey( "pilotSpeed" ) ) {
		// BUTTON_VEH_SPEED overrides throttle. Keep JKX's physical cap:
		// two pursuing pilots must not compound their requested speeds.
		speed = idMath::ClampFloat( 0.0f, maximum, spawnArgs.GetFloat( "pilotSpeed" ) );
	} else {
		speed = jkx::SpeederSpeedJK3SP(
			speed, cmd.forwardmove, increment, spawnArgs.GetFloat( "veh_decelIdle" ) * timeModifier,
			spawnArgs.GetFloat( "veh_speedIdle" ), spawnArgs.GetFloat( "veh_speedMin" ), maximum );
	}
	if ( pilot && spawnArgs.FindKey( "pilotSpeedLimit" ) ) {
		speed = Min( speed, Max( prevSpeed - increment, spawnArgs.GetFloat( "pilotSpeedLimit" ) ) );
	}
	const float halfMaxSpeed = spawnArgs.GetFloat( "veh_speedMax" ) * 0.5f;
	if ( gameLocal.time > turboTime && gameLocal.time > spawnArgs.GetInt( "vehSoundDebounce" ) &&
		 speed > halfMaxSpeed && ( prevSpeed < halfMaxSpeed || !gameLocal.random.RandomInt( 1001 ) ) ) {
		VehicleShiftSound( *this );
	}
	if ( !pilot ) {
		PilotUpdateFlyBy( *this, *seat.GetDriver( ) );
	}
	// SpeederNPC::Update uses the steering command's yaw and the previous
	// ground pitch for this move. The support trace affects the next one.
	const idAngles direction( wasFlying ? 0.0f : viewAngles.pitch, yaw, 0.0f );
	if ( !cmd.rightmove && spawnArgs.GetInt( "strafeTime" ) && !wasFlying ) {
		viewAxis = idAngles( viewAngles.pitch, yaw, viewAngles.roll ).ToMat3( );
	}
	const bool ram = StrafeRam( cmd.rightmove, wasFlying );
	if ( flying && !pilot &&
		 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP ) {
		MatrixJumpJK3SP( *this, *static_cast<idPlayer *>( seat.GetDriver( ) ) );
	}
	SetVehicleAngles( normal, flying, yaw, sliding );
	const idMat3 commandAxis = direction.ToMat3( );
	const idVec3 wish		 = sliding ? physicsObj.GetLinearVelocity( )
							   : ram   ? spawnArgs.GetVector( "ramVelocity" )
									   : commandAxis[ 0 ] * speed;
	MoveSpeeder( flying, lift, wish, waterLevel, commandAxis );
}

bool jkxMount::WaterJumpJK3SP( int waterLevel, float lift, const usercmd_t *command, const idVec3 &forward ) {
	const int now	   = gameLocal.time;
	idVec3	  velocity = physicsObj.GetLinearVelocity( );
	const int until	   = spawnArgs.GetInt( "vehWaterJumpUntil" );
	if ( until > now && !LandedWaterJumpJK3( velocity ) ) {
		velocity.z += lift;
	} else {
		if ( until ) {
			spawnArgs.Delete( "vehWaterJumpUntil" );
		}
		const bool timed = now < spawnArgs.GetInt( "vehKnockbackUntil" );
		if ( !command ||
			 !jkx::WaterJumpLedgeJK3SP( waterLevel, timed, command->forwardmove, command->upmove, [ & ]( int height ) {
				 idVec3 flat( forward.x, forward.y, 0 );
				 flat.Normalize( );
				 idVec3 point = physicsObj.GetOrigin( ) + flat * 30;
				 point.z += physicsObj.GetBounds( )[ 0 ].z + 24 + height;
				 const int mask = height == 24 ? CONTENTS_SOLID : MASK_PLAYERSOLID | MASK_WATER;
				 return ( gameLocal.Contents( this, point, NULL, mat3_identity, mask, this ) & mask ) != 0;
			 } ) ) {
			return false;
		}
		velocity   = forward * 200;
		velocity.z = jkx::WaterJumpSpeedJK3SP( waterDepthSP );
		spawnArgs.SetInt( "vehWaterJumpUntil", now + 2000 );
	}
	steppedJumpSP = true;
	StepWaterJumpJK3( velocity );
	return true;
}

void jkxMount::FinishWaterJK3SP( ) {
	if ( steppedJumpSP ) {
		steppedJumpSP = false;
		if ( health > 0 ) {
			physicsObj.SetLinearVelocity( waterJumpVelocity );
			if ( waterJumpVelocity.z < 0 || LandedWaterJumpJK3( waterJumpVelocity ) ) {
				spawnArgs.Delete( "vehWaterJumpUntil" );
			}
		}
	}
	if ( !wetStepSP ) {
		return;
	}
	wetStepSP = false;
	// PMove rechecks hover only after displacement, using the original surface height.
	const idVec3 &end	= physicsObj.GetOrigin( );
	const float	  depth = waterDepthSP + waterStartSP.z - end.z;
	if ( health > 0 && end != waterStartSP && depth >= 0 ) {
		const idBounds &bounds	 = physicsObj.GetBounds( );
		const float		height	 = bounds[ 1 ].z - bounds[ 0 ].z;
		idVec3			velocity = physicsObj.GetLinearVelocity( );
		velocity.z += jkx::WaterLiftJK3( spawnArgs.GetFloat( "veh_bouyancy" ), height,
										 spawnArgs.GetFloat( "veh_hoverHeight" ), depth ) *
					  MS2SEC( gameLocal.GetMSec( ) ) * 60;
		physicsObj.SetLinearVelocity( velocity );
	}
}

void jkxMount::SaberDamageJK3( idActor &attacker, const idVec3 &dir, const char *damageDefName, float scale,
							   int location, bool thrown ) {
	const bool eligible = fl.takedamage && health > 0 && !vfl.dead && !vfl.godmode &&
						  !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) &&
						  !EventIsPosted( &EV_MountDeathUpdate );
	const int  before	= health;
	const int  shields	= spawnArgs.GetInt( "vehShields" );
	// Let the saber cut claim the deadline before ordinary armor loss rolls one.
	selectingDeathDelay = eligible;
	Damage( &attacker, &attacker, dir, damageDefName, scale, location );
	selectingDeathDelay		= false;
	const bool uncontrolled = spawnArgs.FindKey( "outOfControlVelocity" ) != NULL;
	if ( !eligible || ( before <= health && shields <= spawnArgs.GetInt( "vehShields" ) ) ||
		 !jkx::CanCutSpeeder( speed, uncontrolled, thrown, 0 ) ||
		 ( thrown && !jkx::CanCutSpeeder( speed, uncontrolled, true, gameLocal.random.RandomInt( 31 ) ) ) ) {
		if ( eligible && health <= 0 ) {
			Killed( &attacker, &attacker, before - health, dir, location );
		}
		return;
	}

	// G_Damage launches the cut piece with the original velocity, while
	// the remaining hull accelerates and loses steering for ten seconds.
	const idVec3 incoming  = physicsObj.GetLinearVelocity( );
	const float	 maximum   = spawnArgs.GetFloat( "veh_speedMax" );
	idVec3		 direction = incoming;
	const float	 magnitude = direction.Normalize( );
	const idVec3 crash =
		jkx::BoostBrokenSpeeder( magnitude, maximum, direction.z ) ? direction * ( maximum * 1.25f ) : incoming * 1.25f;
	spawnArgs.SetVector( "outOfControlVelocity", crash );
	spawnArgs.SetBool( "vehSpinning", true );
	spawnArgs.SetBool( "inactive", true );
	health		  = 0;
	fl.takedamage = false;
	StartDeathDelay( 10000, &attacker, &attacker, before, dir, location );
	if ( !thrown && attacker.IsType( idPlayer::Type ) ) {
		idRandom visual( gameLocal.framenum ^ ( entityNumber << 8 ) );
		if ( !attacker.IsInVehicle( ) || !visual.RandomInt( 4 ) ) {
			jkx::FocusMatrixJK3SP( static_cast<idPlayer &>( attacker ), *this );
		}
	}
	if ( !thrown && !attacker.IsInVehicle( ) ) {
		jkx::StartSpeederRollJK3( attacker );
	}
	idActor *pilot = GetPosition( 0 )->GetDriver( );
	if ( pilot && !pilot->IsType( idPlayer::Type ) && pilot->spawnArgs.FindKey( "snd_falling" ) ) {
		pilot->StartSound( "snd_falling", SND_CHANNEL_VOICE, 0, false, NULL );
	}
	jkxSeveredLimb::DetachSpeederFront( *this, incoming );
}

#include "Impact.h"
#include "Damage.h"
#include "../../weapon/SpecialContact.h"

void jkxMount::PilotKilledJK3SP( idActor &pilot ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || GetPosition( 0 )->GetDriver( ) != &pilot ||
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return;
	}

	idVec3		direction = physicsObj.GetLinearVelocity( );
	const float magnitude = direction.Normalize( );
	pilot.ProcessEvent( &AI_PostExitVehicle, true );
	const float runaway = jkx::PilotDeathSpeedJK3SP( magnitude, spawnArgs.GetFloat( "veh_speedMax" ), direction.z );
	if ( runaway < 0.0f || HasDrivers( ) || health <= 0 || vfl.dead || EventIsPosted( &EV_MountDeathUpdate ) ) {
		return;
	}
	spawnArgs.SetBool( "inactive", true );
	spawnArgs.SetVector( "outOfControlVelocity", direction * runaway );
	physicsObj.SetLinearVelocity( direction * runaway );
	StartDeathDelay( 10000, this, &pilot, health, vec3_origin, INVALID_JOINT );

	// Ejection resets native velocity. Throw the pilot along the original
	// heading, with a little upward lift and scatter on near-axial travel.
	if ( runaway > 0.0f && ( direction.x || direction.y ) ) {
		pilot.spawnArgs.SetInt( "noRagTime", -1 );
		direction.z = idMath::Fabs( direction.z + 0.3f );
		for ( int i = 0; i < 2; i++ ) {
			if ( idMath::Fabs( direction[ i ] ) < 0.2f ) {
				direction[ i ] = gameLocal.random.CRandomFloat( ) * 0.5f;
			}
		}
		jkx::ContactThrowSP( pilot, direction, magnitude < 500.0f ? 50.0f : magnitude / 10.0f );
	}
}

bool jkxMount::CollideJK3SP( const trace_t &collision, const idVec3 &velocity ) {
	const int number = collision.c.entityNum;
	idEntity *other	 = number >= 0 && number <= ENTITYNUM_WORLD ? gameLocal.entities[ number ] : NULL;
	if ( !other || other == this ) {
		return false;
	}
	jkxMount *mount = other->IsType( jkxMount::Type ) ? static_cast<jkxMount *>( other ) : NULL;
	if ( mount && spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "trafficContact %d %s %s\n", gameLocal.time, GetName( ), other->GetName( ) );
	}

	// Use actual momentum entering the native physics step. A throttle command
	// held against a wall cannot generate a new high speed impact every tick.
	const float mass		 = spawnArgs.GetFloat( "veh_mass" );
	const float speed		 = approachVelocity.Length( );
	const bool	uncontrolled = spawnArgs.FindKey( "outOfControlVelocity" ) != NULL;
	if ( !jkx::VehicleContactJK3SP( speed, mass ) ||
		 ( health <= 0 && !( uncontrolled && spawnArgs.GetBool( "vehSpinning" ) ) ) ) {
		return false;
	}
	const bool animal = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
	if ( !animal && mount && mount->health > 0 &&
		 !idStr::Icmp( spawnArgs.GetString( "sourceBlock" ), mount->spawnArgs.GetString( "sourceBlock" ) ) ) {
		// Either participant can report the collision. Keep the one-contact
		// marker on the attacker even when the victim moved first.
		jkxMount *attacker = spawnArgs.GetInt( "ramFrames" ) ? this : mount;
		jkxMount *victim   = attacker == this ? mount : this;
		const int frames   = attacker->spawnArgs.GetInt( "ramFrames" );
		const int victimId = gameLocal.GetSpawnId( victim );
		if ( frames && attacker->spawnArgs.GetInt( "ramVictim" ) != victimId ) {
			idVec3 toward = victim->physicsObj.GetOrigin( ) - attacker->physicsObj.GetOrigin( );
			toward.Normalize( );
			if ( idMath::Fabs( toward * victim->viewAngles.ToMat3( )[ 1 ] ) > 0.25f ) {
				attacker->spawnArgs.SetInt( "ramVictim", victimId );
				const idVec3 left = idAngles( 0, victim->viewAngles.yaw, 0 ).ToMat3( )[ 1 ];
				jkx::ContactThrowSP( *victim, frames > 0 ? -left : left, 250.0f );
				VehicleImpactEffectJK3( *victim, collision.c.normal );
				if ( attacker->spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "ramHit %d %s victim=%s\n", gameLocal.time, attacker->GetName( ),
									  victim->GetName( ) );
				}
			}
		}
	}

	const bool	  world	  = number == ENTITYNUM_WORLD;
	const bool	  client  = other->IsType( idActor::Type );
	const idVec3 &normal  = collision.c.normal;
	const float	  closing = -( approachVelocity * normal );
	if ( closing <= 0.0f ) {
		return false;
	}
	bool	   glass   = false;
	const bool fragile = !world && jkx::EasyBrushImpact( jkx::gameVariant_t::JK3SP, *other, glass );
	float	   magnitude =
		jkx::VehicleMagnitudeJK3SP( speed, mass, gameLocal.time - spawnArgs.GetInt( "vehLastGroundTime" ), fragile );
	if ( magnitude <= 0.0f ) {
		return false;
	}
	const float toughness = spawnArgs.GetFloat( "veh_toughness" );
	idActor	   *pilot	  = GetPosition( 0 )->GetDriver( );
	if ( !animal ) {
		// Raven debounces the crash, not the force transmitted to another
		// entity. The latter uses unscaled momentum during the cooldown.
		if ( magnitude >= 80.0f && gameLocal.time > spawnArgs.GetInt( "impactDebounce" ) ) {
			spawnArgs.SetInt( "impactDebounce", gameLocal.time + 200 );
			const bool	player	   = pilot && pilot->IsType( idPlayer::Type );
			const bool	turbo	   = gameLocal.time < turboTime;
			const float hit		   = closing / speed;
			const float resistance = jkx::VehicleResistanceJK3SP( toughness, uncontrolled, player, client );
			magnitude = jkx::SpeederImpact( magnitude, hit, client ? 0.0f : normal.z, resistance, !client && turbo );
			bool	  fatal = false;
			idPlayer *local = gameLocal.GetLocalPlayer( );
			if ( !client ) {
				fatal = jkx::TerminalImpactJK3SP( !pilot, uncontrolled, hit, speed, normal.z, approachVelocity.z );
				if ( hit > 0.9f && gameLocal.time - spawnArgs.GetInt( "lastImpact" ) > 2000 && speed > 300 ) {
					spawnArgs.SetInt( "lastImpact", gameLocal.time );
					if ( player
							 ? ( hit > 0.99f && speed > 1000 && !gameLocal.random.RandomInt( 31 ) ) ||
								   ( hit > 0.999f && turbo )
							 : local && local->IsInVehicle( ) &&
								   ( local->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) < 800 &&
								   ( turbo || !gameLocal.random.RandomInt( 2 ) || hit > 0.999f ) ) {
						fatal = true;
					}
				}
				if ( fatal ) {
					if ( local && pilot && local->IsInVehicle( ) &&
						 ( local->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) < 500 ) {
						jkx::FocusMatrixJK3SP( *local, *pilot );
					}
					magnitude = 100000.0f;
				}
			}
			if ( magnitude > 10 ) {
				if ( jkx::ImpactEffectJK3SP( magnitude, speed ) ) {
					VehicleImpactEffectJK3( *this, normal );
				}
				spawnArgs.SetBool( "vehCrashing", true );
			}
			if ( magnitude >= 1 ) {
				idEntity *credit = local ? static_cast<idEntity *>( local ) : gameLocal.world;
				selectingDeathDelay = fatal;
				Damage( credit, credit, vec3_origin, "damage_impact", int( magnitude ), INVALID_JOINT );
				selectingDeathDelay = false;
				if ( fatal && health <= 0 ) {
					fl.takedamage = false;
					health		  = 0;
					CancelEvents( &EV_MountDeathUpdate );
					PostEventMS( &EV_MountDeathUpdate, 0, credit, credit, int( magnitude ), normal, INVALID_JOINT );
				}
				if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "impact %d %s speed=%.1f hit=%.3f damage=%d health=%d\n", gameLocal.time,
									  GetName( ), speed, hit, int( magnitude ), health );
				}
			}
		}
		if ( mount && team == mount->team ) {
			magnitude /= 25.0f;
		}
	}

	const idClipModel *clip			= other->GetPhysics( )->GetClipModel( );
	const bool		   architecture = !glass && ( other->spawnArgs.GetBool( "breakable" ) ||
												  ( clip && !clip->IsTraceModel( ) && !clip->IsRenderModel( ) ) );
	float			   force		= 0.0f;
	if ( !world && magnitude >= 100.0f ) {
		const idVec3 forward   = approachVelocity / speed;
		idVec3		 direction = other->GetPhysics( )->GetOrigin( );
		if ( direction == vec3_origin ) {
			direction = forward;
		} else {
			direction -= physicsObj.GetOrigin( );
			direction.Normalize( );
		}
		const idVec3 top = other->GetPhysics( )->GetAbsBounds( )[ 1 ];
		const bool	 water =
			( gameLocal.Contents( this, top, NULL, mat3_identity, MASK_WATER, other ) & MASK_WATER ) != 0;
		force				   = jkx::ImpactForce( jkx::gameVariant_t::JK3SP, magnitude, forward * direction, water );
		const float resistance = mount ? mount->spawnArgs.GetFloat( "veh_toughness" ) : 0.0f;
		if ( resistance > 0.0f ) {
			force /= resistance;
		}
		// The original respawnTime - level.time test stays true after spawn.
		// Only the empty machine protects its former rider.
		const bool owner =
			!animal && !HasDrivers( ) && spawnArgs.GetInt( "lastPilot" ) == gameLocal.GetSpawnId( other );
		const bool player = other->IsType( idPlayer::Type );
		if ( !owner && other != pilot && ( !player || force >= 10.0f ) ) {
			if ( player ) {
				force *= 0.5f;
			}
			if ( client ) {
				idActor &actor = *static_cast<idActor *>( other );
				jkx::ContactThrowSP( actor, direction, force );
				if ( !mount ) {
					jkxNPC::StaffKnockdown( actor, direction, true, force, this );
				}
			}
			if ( force >= 1.0f && other->fl.takedamage ) {
				other->Damage( this, this, approachVelocity, "damage_vehicle_impact", int( force ), INVALID_JOINT );
			}
		}
	}
	if ( fl.takedamage && !spawnArgs.GetBool( "no_impact_damage" ) && !( world && normal.z > 0.5f ) &&
		 !( collision.c.material && ( collision.c.material->GetSurfaceFlags( ) & SURF_NODAMAGE ) ) ) {
		const float injury = jkx::VehicleInjuryJK3SP( magnitude, force, toughness, architecture, mount != NULL );
		if ( injury >= 1 ) {
			Damage( gameLocal.world, gameLocal.world, vec3_origin, "damage_impact", int( injury / 2.0f ), INVALID_JOINT );
		}
	}
	return false;
}
