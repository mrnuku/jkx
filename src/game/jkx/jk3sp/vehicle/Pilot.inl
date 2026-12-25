#include "../../sp/camera/MatrixFocus.h"
#include "Transfer.h"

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

// AAS cannot see a vehicle about to cross an otherwise clear corridor.
// Sweep the combined hulls in relative space over one braking interval.
// Deliberate contact with the opponent remains a tactical decision.
static idEntity *PilotCrossingTraffic( jkxMount &ride, const idEntity &target, jkxMount *&leader, float &limit ) {
	const float brake  = ride.spawnArgs.GetFloat( "veh_acceleration" ) * 60.0f;
	const float cruise = Max( ride.Speed( ), ride.spawnArgs.GetFloat( "veh_speedMax" ) );
	if ( brake <= 0 || cruise <= 0 || ride.spawnArgs.GetInt( "ramFrames" ) || ride.spawnArgs.GetBool( "vehFlying" ) ) {
		return NULL;
	}
	const float	   horizon	= cruise / brake;
	const idBounds hull		= ride.GetPhysics( )->GetAbsBounds( );
	const idVec3   center	= hull.GetCenter( );
	const idVec3   forward	= ride.GetAxis( )[ 0 ];
	const idVec3   travel	= forward * ( cruise * horizon );
	idBounds	   corridor = hull;
	corridor.AddBounds( hull.Translate( travel ) );
	corridor.ExpandSelf( horizon * Max( cruise, ride.spawnArgs.GetFloat( "veh_turboSpeed" ) ) );
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &ride, corridor, MASK_MONSTERSOLID, nearby, MAX_GENTITIES );
	float	  nearest	  = idMath::INFINITY;
	float	  crossingGap = idMath::INFINITY;
	idEntity *crossing	  = NULL;
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = nearby[ i ];
		if ( other == &ride || other == &target || !other->IsType( jkxMount::Type ) || other->IsHidden( ) ) {
			continue;
		}
		const idVec3 velocity = other->GetPhysics( )->GetLinearVelocity( );
		idBounds	 obstacle = other->GetPhysics( )->GetAbsBounds( );
		const idVec3 offset	  = obstacle.GetCenter( ) - center;
		const float	 gap	  = offset * forward;
		if ( gap <= 0 ) {
			continue;
		}
		obstacle.ExpandSelf( hull.Size( ) * 0.5f );
		// A stopped queue is invisible to a moving-only sweep. Follow the
		// closest occupied hull, independent of clip broadphase order.
		jkxMount *mount = static_cast<jkxMount *>( other );
		if ( mount->HasDrivers( ) && mount->health > 0 && forward * mount->GetAxis( )[ 0 ] > 0.75f &&
			 !idStr::Icmp( mount->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) &&
			 obstacle.LineIntersection( center, center + travel ) ) {
			if ( gap < nearest ) {
				nearest				 = gap;
				leader				 = mount;
				const idVec3 extent	 = obstacle.Size( ) * 0.5f;
				const float	 contact = idMath::Fabs( forward.x ) * extent.x + idMath::Fabs( forward.y ) * extent.y;
				limit				 = jkx::PilotFollowSpeed( gap, contact, velocity * forward, horizon );
			}
			continue;
		}
		if ( gap < crossingGap && velocity.ToVec2( ).LengthSqr( ) >= 1 &&
			 obstacle.LineIntersection( center, center + travel - velocity * horizon ) ) {
			crossing	= other;
			crossingGap = gap;
		}
	}
	return crossing;
}

// Two oncoming pilots would otherwise both alternate between yielding and
// restarting. Keep a right-hand lane in world space until the hulls pass.
static bool PilotPassOpposing( rvVehicle &ride, idEntity &target, idEntity *traffic, idVec3 &direction ) {
	idEntityPtr<jkxMount> passing;
	passing.SetSpawnId( ride.spawnArgs.GetInt( "pilotPass" ) );
	jkxMount  *other	= passing.GetEntity( );
	const bool starting = !other;
	if ( starting ) {
		if ( !traffic || !traffic->IsType( jkxMount::Type ) ) {
			return false;
		}
		other = static_cast<jkxMount *>( traffic );
	}
	if ( other == &target || ( traffic && other != traffic ) || other->IsHidden( ) || other->health <= 0 ||
		 !other->HasDrivers( ) || idStr::Icmp( other->spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	const idVec3	origin	  = ride.GetPhysics( )->GetOrigin( );
	const idBounds &bounds	  = ride.GetPhysics( )->GetBounds( );
	const float		clearance = bounds[ 1 ].y + other->GetPhysics( )->GetBounds( )[ 1 ].y;
	idVec3			forward	  = starting ? ride.GetAxis( )[ 0 ] : ride.spawnArgs.GetVector( "pilotPassForward" );
	forward.z				  = 0;
	if ( !forward.Normalize( ) || forward * other->GetAxis( )[ 0 ] >= -0.75f || forward * direction <= 0 ) {
		return false;
	}
	const float gap = forward * ( other->GetPhysics( )->GetOrigin( ) - origin );
	if ( gap < -clearance ) {
		return false;
	}
	const idVec3 right = forward.Cross( idVec3( 0, 0, 1 ) );
	const idVec3 lane  = starting ? origin + right * clearance : ride.spawnArgs.GetVector( "pilotPassLane" );
	const idVec3 merge = origin + right * ( ( lane - origin ) * right ) + forward * Max( gap * 0.25f, clearance * 2 );
	trace_t		 sweep;
	gameLocal.TraceBounds( &ride, sweep, origin, merge, bounds, MASK_MONSTERSOLID, &ride );
	if ( sweep.fraction < 1 ) {
		return false;
	}
	gameLocal.TraceBounds( &ride, sweep, merge, merge + forward * clearance * 2, bounds, MASK_MONSTERSOLID, &ride );
	if ( sweep.fraction < 1 ) {
		return false;
	}
	if ( starting ) {
		ride.spawnArgs.SetInt( "pilotPass", gameLocal.GetSpawnId( other ) );
		ride.spawnArgs.SetVector( "pilotPassForward", forward );
		ride.spawnArgs.SetVector( "pilotPassLane", lane );
		if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "pilotPass %d %s past=%s lane=%s\n", gameLocal.time, ride.GetName( ), other->GetName( ),
							  lane.ToString( 1 ) );
		}
	}
	direction = merge - origin;
	direction.Normalize( );
	return true;
}

// Test the occupied vehicle hull. The pilot's walking AAS does not guarantee clearance for the bike.
static bool PilotAvoidObstacles( rvVehicle &ride, idEntity &target, idVec3 &direction ) {
	const idVec3 origin	   = ride.GetPhysics( )->GetOrigin( );
	const idVec3 goal	   = target.GetPhysics( )->GetOrigin( );
	idVec3		 ahead	   = goal - origin;
	ahead.z				   = 0;
	// Beyond CM_MAX_TRACE_DIST the native sweep returns a zero normal.
	// Keep the full destination for the navigation query.
	ahead.Truncate( CM_MAX_TRACE_DIST - 1.0f );
	const idBounds &bounds = ride.GetPhysics( )->GetBounds( );
	trace_t			wall;
	gameLocal.TraceBounds( &ride, wall, origin, origin + ahead, bounds, MASK_SOLID, &ride );
	// The narrower opponent can stand closer to a wall than the bike's
	// center. Contact with the wall behind an already reached target is
	// not an obstruction between the pilot and that target.
	const idVec3 planarTarget( goal.x, goal.y, origin.z );
	if ( wall.fraction >= 1.0f || wall.c.entityNum == target.entityNumber || wall.c.normal.z > 0.7f ||
		 bounds.Translate( wall.endpos ).ContainsPoint( planarTarget ) ) {
		ride.spawnArgs.Delete( "pilotAvoidSide" );
		return false;
	}
	// AAS routes around static obstacles, including successive blind corners.
	// The actual hover hull still has to clear the next leg. Use local
	// steering for traffic or an obstacle absent from the compiled map.
	idVec3 waypoint;
	if ( static_cast<jkxMount &>( ride ).RouteToGoal( goal, waypoint ) ) {
		idVec3 leg = waypoint - origin;
		leg.z	   = 0;
		leg.Truncate( CM_MAX_TRACE_DIST - 1.0f );
		trace_t path;
		gameLocal.TraceBounds( &ride, path, origin, origin + leg, bounds, MASK_SOLID, &ride );
		if ( path.fraction >= 1.0f && leg.Normalize( ) > 0 ) {
			ride.spawnArgs.Delete( "pilotAvoidSide" );
			direction = leg;
			return true;
		}
	}
	idVec3 tangent = wall.c.normal.Cross( idVec3( 0, 0, 1 ) );
	if ( !tangent.Normalize( ) ) {
		return false;
	}
	const float	 width	   = Max( bounds.Size( ).x, bounds.Size( ).y );
	const int	 preferred = ride.spawnArgs.GetInt( "pilotAvoidSide" );
	const int	 first	   = preferred ? preferred : ( tangent * direction < 0 ? -1 : 1 );
	const idVec3 approach  = wall.endpos + wall.c.normal * width;
	for ( int i = 1; i <= 16; ++i ) {
		for ( int side = 0; side < 2; ++side ) {
			const int	 sign = side ? -first : first;
			const idVec3 turn = approach + tangent * ( width * i * sign );
			trace_t		 path;
			gameLocal.TraceBounds( &ride, path, origin, turn, bounds, MASK_SOLID, &ride );
			if ( path.fraction < 1.0f ) {
				continue;
			}
			gameLocal.TraceBounds( &ride, path, turn, turn - wall.c.normal * ( width * 3.0f ), bounds, MASK_SOLID,
								   &ride );
			if ( path.fraction < 1.0f ) {
				continue;
			}
			if ( preferred != sign ) {
				ride.spawnArgs.SetInt( "pilotAvoidSide", sign );
				if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "avoid %d %s via %s\n", gameLocal.time, ride.GetName( ), turn.ToString( 1 ) );
				}
			}
			direction = turn - origin;
			direction.Normalize( );
			return true;
		}
	}
	direction.Zero( );
	return true;
}

// A pilot may draw the blaster independently of the infantry loadout.
void jkxNPC::FinishPilotSidearm( ) {
	if ( !spawnArgs.FindKey( "pilotSide" ) ) {
		return;
	}
	spawnArgs.Delete( "pilotSide" );
	spawnArgs.Delete( "pilotShotUntil" );
	for ( int i = 0; i < attachments.Num( ); ++i ) {
		idEntity *item = attachments[ i ].ent.GetEntity( );
		if ( item && item->spawnArgs.GetBool( "weapon_attachment" ) &&
			 !idStr::Icmp( item->spawnArgs.GetString( "muzzle_attack" ), "e11" ) ) {
			item->Hide( );
		}
	}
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
	// LRTest uses the opponent's projected heading in the horizontal plane.
	// EnemyAngles clears roll even when the target is banking.
	const idVec3 enemyLeft = idAngles( 0, targetAxis[ 0 ].ToYaw( ), 0 ).ToMat3( )[ 1 ];
	const float	 enemySide = aim * enemyLeft;
	if ( flank ) {
		direction += enemyLeft * ( enemySide > 0 ? -60.0f : 60.0f );
	}
	const float distance	= direction.Normalize( );
	const float aimDistance = aim.Normalize( );
	const float accuracy = aim * ride.GetAxis( )[ 0 ];
	if ( !flank && gameLocal.time >= spawnArgs.GetInt( "flankAttackCheck" ) ) {
		spawnArgs.SetInt( "flankAttackCheck", gameLocal.time + 1000 + gameLocal.random.RandomInt( 2001 ) );
		if ( distance < 4000 && !gameLocal.random.RandomInt( 2 ) ) {
			spawnArgs.SetInt( "pilotFlankUntil", gameLocal.time + 8000 + gameLocal.random.RandomInt( 6001 ) );
		}
	}
	if ( mounted ) {
		static_cast<jkxMount &>( ride ).PilotFlyBy( *this, distance, enemySpeed, forward * ride.GetAxis( )[ 0 ] );
	}
	usercmd_t cmd = { };
	const bool enemySlideBreak =
		mounted && ( target->spawnArgs.GetInt( "ramFrames" ) || target->spawnArgs.GetBool( "slideBraking" ) );
	const int previousHold = spawnArgs.GetInt( "minHoldDirectionTime" );
	const int hold		   = jkx::PilotHoldDirection( gameLocal.time, previousHold, enemySlideBreak );
	if ( hold != previousHold ) {
		spawnArgs.SetInt( "minHoldDirectionTime", hold );
		if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "pilotHold %d %s until=%d yaw=%.1f\n", gameLocal.time, GetName( ), hold,
							  ride.GetAxis( ).ToAngles( ).yaw );
		}
	}
	// Raven's SP BUTTON_VEH_SPEED is an AI command, not a human input or network flag.
	if ( hold ) {
		ride.spawnArgs.Delete( "pilotSpeed" );
		cmd.forwardmove = 127;
		direction		= ride.GetAxis( )[ 0 ];
	} else if ( flank ) {
		const bool	turbo	= static_cast<jkxMount &>( ride ).TurboTime( ) > gameLocal.time;
		const float desired = jkx::PilotFlankSpeed( ride.spawnArgs.GetFloat( "veh_speedMax" ), turbo, distance,
													enemySpeed, direction * ride.GetAxis( )[ 0 ] );
		ride.spawnArgs.SetFloat( "pilotSpeed", desired );
		if ( distance < 1000.0f ) {
			direction.Lerp( direction, forward, 1.0f - distance / 1000.0f );
			if ( gameLocal.time >= spawnArgs.GetInt( "ramCheck" ) ) {
				spawnArgs.SetInt( "ramCheck", gameLocal.time + 1000 + gameLocal.random.RandomInt( 2001 ) );
				if ( distance < 150 && !gameLocal.random.RandomInt( 3 ) ) {
					static_cast<jkxMount &>( ride ).StartStrafeRam( enemySide < 0 );
				}
			}
		}
	} else {
		ride.spawnArgs.Delete( "pilotSpeed" );
	}
	if ( !flank && jkx::PilotAccelerate( distance, enemySpeed, accuracy, mounted ) ) {
		cmd.forwardmove = 127;
	}
	if ( !hold && ( flank ? distance > 2500 || static_cast<jkxMount *>( target )->TurboTime( ) > gameLocal.time
						  : jkx::PilotTurbo( distance, enemySpeed ) ) ) {
		cmd.buttons |= BUTTON_ZOOM;
	}
	jkx::pilotAttack_t attack = jkx::PilotAttack( aimDistance, accuracy );
	if ( attack == jkx::pilotAttack_t::FORWARD ) {
		cmd.buttons |= BUTTON_ATTACK;
	}
	const bool avoiding = PilotAvoidObstacles( ride, *target, direction );
	if ( avoiding ) {
		attack				  = jkx::pilotAttack_t::NONE;
		const float alignment = Max( 0.0f, direction * ride.GetAxis( )[ 0 ] );
		ride.spawnArgs.SetFloat( "pilotSpeed", alignment * ride.spawnArgs.GetFloat( "veh_speedMax" ) );
		cmd.buttons		= 0;
		cmd.forwardmove = 0;
		if ( direction == vec3_origin ) {
			direction = ride.GetAxis( )[ 0 ];
		}
	}
	jkxMount *leader  = NULL;
	float	  limit	  = 0;
	idEntity *traffic = PilotCrossingTraffic( static_cast<jkxMount &>( ride ), *target, leader, limit );
	if ( leader ) {
		const int leaderId = gameLocal.GetSpawnId( leader );
		if ( ride.spawnArgs.GetBool( "trace_vehicle" ) && ride.spawnArgs.GetInt( "pilotLeader" ) != leaderId ) {
			gameLocal.Printf( "pilotQueue %d %s behind=%s limit=%.1f\n", gameLocal.time, ride.GetName( ),
							  leader->GetName( ), limit );
		}
		ride.spawnArgs.SetInt( "pilotLeader", leaderId );
		ride.spawnArgs.SetFloat( "pilotSpeedLimit", limit );
		attack		= jkx::pilotAttack_t::NONE;
		cmd.buttons = 0;
	} else {
		ride.spawnArgs.Delete( "pilotLeader" );
		ride.spawnArgs.Delete( "pilotSpeedLimit" );
	}
	const bool passing = !avoiding && !hold && !ride.spawnArgs.GetInt( "ramFrames" ) &&
						 !ride.spawnArgs.GetBool( "vehFlying" ) &&
						 PilotPassOpposing( ride, *target, traffic, direction );
	if ( passing ) {
		traffic			= NULL;
		attack			= jkx::pilotAttack_t::NONE;
		cmd.buttons		= 0;
		cmd.forwardmove = 127;
		ride.spawnArgs.Delete( "pilotSpeed" );
	} else if ( ride.spawnArgs.FindKey( "pilotPass" ) ) {
		ride.spawnArgs.Delete( "pilotPass" );
		ride.spawnArgs.Delete( "pilotPassForward" );
		ride.spawnArgs.Delete( "pilotPassLane" );
	}
	if ( traffic ) {
		attack			= jkx::pilotAttack_t::NONE;
		cmd.buttons		= 0;
		cmd.forwardmove = 0;
		if ( !ride.spawnArgs.GetBool( "pilotYield" ) && ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "pilotYield %d %s to=%s origin=%s\n", gameLocal.time, ride.GetName( ),
							  traffic->GetName( ), origin.ToString( 1 ) );
		}
		ride.spawnArgs.SetBool( "pilotYield", true );
	} else {
		ride.spawnArgs.Delete( "pilotYield" );
	}
	const float alignment = direction.ToVec2( ) * ride.GetAxis( )[ 0 ].ToVec2( );
	if ( !traffic &&
		 jkx::PilotBrakeForTurn( alignment, hold != 0, flank, avoiding, ride.spawnArgs.GetBool( "vehFlying" ),
								 ride.spawnArgs.GetInt( "ramFrames" ) != 0 ) ) {
		cmd.buttons &= ~BUTTON_ZOOM;
		cmd.forwardmove = 0;
		if ( !ride.spawnArgs.GetBool( "pilotBrake" ) && ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
			gameLocal.Printf( "pilotBrake %d %s alignment=%.2f speed=%.1f\n", gameLocal.time, ride.GetName( ),
							  alignment, static_cast<jkxMount &>( ride ).Speed( ) );
		}
		ride.spawnArgs.SetBool( "pilotBrake", true );
	} else {
		ride.spawnArgs.Delete( "pilotBrake" );
	}
	// Route the lateral attack through the infantry weapon. The vehicle
	// receives no primary fire button and no artificial strafe command.
	const bool ready = gameLocal.time >= ride.spawnArgs.GetInt( "boardingUntil" ) && ride.IsShootingEnabled( ) &&
					   health > 0 && !spawnArgs.GetBool( "weapon_none" ) && !spawnArgs.GetBool( "no_ranged_fire" );
	if ( ready && ( attack == jkx::pilotAttack_t::AIM_SIDE || attack == jkx::pilotAttack_t::FIRE_SIDE ) ) {
		const int side = enemySide < 0 ? 1 : -1;
		if ( spawnArgs.FindKey( "pilotSide" ) || EnsureWeaponAttachment( "e11" ) ) {
			if ( gameLocal.time >= spawnArgs.GetInt( "pilotShotUntil" ) ) {
				spawnArgs.SetInt( "pilotSide", side );
			}
			if ( attack == jkx::pilotAttack_t::FIRE_SIDE && gameLocal.time >= spawnArgs.GetInt( "pilotShotUntil" ) &&
				 Attack( "e11", INVALID_JOINT, &opponent, vec3_origin ) ) {
				const int refire = jkxWeaponFire::Profile( *this, jkx::weapon_t::WP_BLASTER, false ).fireTime;
				spawnArgs.SetInt( "pilotShotUntil", gameLocal.time + refire );
				if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "pilotShot %d %s side=%d alignment=%.3f refire=%d\n", gameLocal.time, GetName( ),
									  side, accuracy, refire );
				}
			}
		}
	} else if ( !ready || gameLocal.time >= spawnArgs.GetInt( "pilotShotUntil" ) ) {
		FinishPilotSidearm( );
	}
	// NPC_UpdateAngles excludes mounted pilots from the infantry aim multiplier.
	const idAngles desired = direction.ToAngles( );
	idAngles	   facing  = ride.GetAxis( ).ToAngles( );
	const float	   turn	   = ( 60.0f + 3.0f * spawnArgs.GetFloat( "yawSpeed", "90" ) ) * MS2SEC( gameLocal.GetMSec( ) );
	facing.yaw += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( desired.yaw, facing.yaw ) );
	facing.pitch += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( desired.pitch, facing.pitch ) );
	vehicleController.SetInput( cmd, facing );
}

// Raven Pilot_Update_Enemy. Ownership can change during approach.
void jkxNPC::PilotUpdateEnemy( idEntity &opponent, rvVehicle &ride ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "pilotRemoveTime" ) ) {
		spawnArgs.SetInt( "pilotRemoveTime", now + 20000 );
	}
	if ( now >= spawnArgs.GetInt( "nextPilotCheckEnemyTime" ) ) {
		spawnArgs.SetInt( "nextPilotCheckEnemyTime", now + 1000 + gameLocal.random.RandomInt( 1001 ) );
		const idVec3 origin	 = GetPhysics( )->GetOrigin( );
		const idVec3 end	 = opponent.GetPhysics( )->GetOrigin( );
		bool		 visible = ( end - origin ).LengthSqr( ) <= Square( 1000.0f );
		if ( !visible ) {
			trace_t	  sight;
			idEntity *pass = IsInVehicle( ) ? static_cast<idEntity *>( &ride ) : this;
			gameLocal.TracePoint( this, sight, origin, end, MASK_SHOT_RENDERMODEL, pass );
			idEntity *hit = sight.fraction < 1.0f ? gameLocal.entities[ sight.c.entityNum ] : NULL;
			visible		  = sight.fraction == 1.0f || hit == &opponent;
			if ( !visible && opponent.IsType( idActor::Type ) ) {
				idActor &actor = static_cast<idActor &>( opponent );
				visible		   = actor.IsInVehicle( ) && hit == actor.GetVehicleController( ).GetVehicle( );
			}
		}
		if ( visible ) {
			spawnArgs.SetInt( "pilotRemoveTime", now + 20000 );
		}
	}
	if ( now < spawnArgs.GetInt( "pilotRemoveTime" ) ) {
		return;
	}
	const bool owned = IsInVehicle( ) && vehicleController.GetVehicle( ) == &ride;
	if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "pilot %d %s lost contact %s owned=%d\n", now, GetName( ), ride.GetName( ), owned );
	}
	if ( owned ) {
		ExitVehicle( true );
		ride.PostEventMS( &EV_Remove, 0 );
	}
	PostEventMS( &EV_Remove, 0 );
}

bool jkxNPC::PilotMasterUpdate( ) {
	if ( !spawnArgs.GetBool( "pilot" ) || spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ) {
		return false;
	}
	idEntity *opponent = enemy.ent.GetEntity( );
	if ( IsInVehicle( ) ) {
		rvVehicle *ride = vehicleController.GetVehicle( );
		if ( !ride->IsType( jkxMount::Type ) ) {
			return false;
		}
		if ( !opponent || opponent->health <= 0 ) {
			const bool	 confused = !opponent && gameLocal.time < spawnArgs.GetInt( "mind_trick_until" );
			const idVec3 velocity = ride->GetPhysics( )->GetLinearVelocity( );
			if ( ExitVehicle( true ) && confused ) {
				idVec3		 direction = velocity;
				const float	 magnitude = direction.Normalize( );
				const float	 maximum   = ride->spawnArgs.GetFloat( "veh_speedMax" );
				const idVec3 runaway =
					magnitude < maximum && idMath::Fabs( direction.z ) < 0.25f ? direction * maximum : velocity;
				static_cast<jkxMount *>( ride )->AbandonSpeeder( this, runaway * 1.25f );
			}
			spawnArgs.Delete( "minHoldDirectionTime" );
			spawnArgs.Delete( "pilotVehicle" );
			return true;
		}
		PilotSteerVehicle( *ride, *opponent );
		idAnimatedEntity::Think( );
		PilotUpdateEnemy( *opponent, *ride );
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
	// Raven Pilot_MasterUpdate yields to normal combat when no ride is available.
	// Release only the old approach goal. An unrelated movement order may still be active.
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
			PilotUpdateEnemy( *opponent, *closest );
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
	PilotUpdateEnemy( *opponent, *closest );
	return true;
}

// SpeederNPC.cpp AnimateRiders releases the old pilot at the end of the throwee clip.
bool jkxNPC::PilotThrown( ) {
	idEntity *master  = GetBindMaster( );
	jkxMount *ride	  = master && master->IsType( jkxMount::Type ) ? static_cast<jkxMount *>( master ) : NULL;
	idActor	 *driver  = ride ? ride->GetPosition( 0 )->GetDriver( ) : NULL;
	const int current = driver ? gameLocal.GetSpawnId( driver ) : 0;
	// SpeederNPC::AnimateRiders releases on the throwee timer, independent
	// of the displaced pilot's combat target. Older saves have only the seat.
	const int  boarder = spawnArgs.FindKey( "throwPilotDriver" ) ? spawnArgs.GetInt( "throwPilotDriver" ) : current;
	const bool active  = jkx::TransferDriverJK3( boarder, current, driver != NULL ) && driver->health > 0 &&
						 ride->health > 0 && health > 0 && !aifl.scripted && !gameLocal.inCinematic;
	if ( active && gameLocal.time < spawnArgs.GetInt( "throwPilotUntil" ) ) {
		idAnimatedEntity::Think( );
		return true;
	}
	spawnArgs.Delete( "throwPilotUntil" );
	spawnArgs.Delete( "throwPilotDriver" );
	if ( ride ) {
		Unbind( );
	}
	GetPhysics( )->SetContents( spawnArgs.GetInt( "throwPilotContents" ) );
	spawnArgs.Delete( "throwPilotContents" );
	if ( !active ) {
		return false;
	}
	if ( driver->IsType( idPlayer::Type ) ) {
		const int count = driver->spawnArgs.GetInt( "matrixThrows" );
		idRandom  visual( gameLocal.framenum ^ ( entityNumber << 8 ) );
		if ( !visual.RandomInt( count + 1 ) ) {
			driver->spawnArgs.SetInt( "matrixThrows", count + 1 );
			jkx::FocusMatrixJK3SP( *static_cast<idPlayer *>( driver ), *this );
		}
	}
	idVec3		direction = -ride->GetPhysics( )->GetLinearVelocity( );
	const float speed	  = direction.Normalize( );
	direction.z += 0.3f;
	// Killed resolves the death clip synchronously. Keep the profile default
	// intact for subsequent damage if the pilot survives the throw.
	const bool	backward = animator.GetAnim( "BOTH_DEATHBACKWARD1" ) != 0;
	const bool	hadDeath = spawnArgs.FindKey( "death_anim" ) != NULL;
	const idStr death	 = spawnArgs.GetString( "death_anim" );
	if ( backward ) {
		spawnArgs.Set( "death_anim", "BOTH_DEATHBACKWARD1" );
	}
	// Academy SpeederNPC kills the displaced pilot without entering
	// G_RagDoll. Let the authored backward throw finish on its own.
	const int priorRagTime = spawnArgs.GetInt( "noRagTime" );
	spawnArgs.SetInt( "noRagTime", -1 );
	Damage( driver, driver, direction, "damage_moverCrush", 1000.0f, INVALID_JOINT );
	if ( health > 0 ) {
		spawnArgs.SetInt( "noRagTime", priorRagTime );
	}
	if ( backward ) {
		if ( hadDeath ) {
			spawnArgs.Set( "death_anim", death );
		} else {
			spawnArgs.Delete( "death_anim" );
		}
	}
	GetPhysics( )->SetLinearVelocity( direction * ( speed / 10.0f ) );
	if ( ride->spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "pilotThrown %d %s ride=%s health=%d\n", gameLocal.time, GetName( ), ride->GetName( ),
						  health );
	}
	return true;
}
