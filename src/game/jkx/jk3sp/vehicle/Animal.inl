#include "Animal.h"

static void VehicleShiftSound( jkxMount &ride );

static bool AnimalBuckingJK3SP( idAnimator &animator, idDict &args ) {
	const int		   buck = animator.GetAnim( "BOTH_VT_BUCK" );
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_ALL );
	if ( buck && legs->AnimNum( ) == buck ) {
		if ( legs->GetEndTime( ) > gameLocal.time ) {
			return true;
		}
		args.Delete( "vehBucking" );
	} else if ( buck && args.GetBool( "vehBucking" ) ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, buck, gameLocal.time, 500 );
		return true;
	}
	return false;
}

void jkxMount::ProcessAnimalJK3SP( const rvVehiclePosition &seat ) {
	const usercmd_t &cmd		= seat.mInputCmd;
	const int		 now		= gameLocal.time;
	const float		 seconds	= MS2SEC( gameLocal.GetMSec( ) );
	const float		 modifier	= seconds * 60.0f;
	const float		 maximum	= spawnArgs.GetFloat( "veh_speedMax" );
	const float		 turboSpeed = spawnArgs.GetFloat( "veh_turboSpeed" );
	const int		 duration	= spawnArgs.GetInt( "veh_turboDuration" );
	const bool		 walking	= !( cmd.buttons & BUTTON_RUN );
	// PM_GroundTraceMissed probes past stair steps before suspending steering.
	// Q4's monster physics keeps the takeoff velocity while airborne.
	bool flying = spawnArgs.GetBool( "vehFlying" );
	if ( physicsObj.OnGround( ) ) {
		flying = false;
	} else if ( !flying && physicsObj.GetLinearVelocity( ).z <= 0.0f ) {
		const idVec3 origin = physicsObj.GetOrigin( );
		trace_t		 floor;
		gameLocal.TraceBounds( this, floor, origin, origin - idVec3( 0, 0, 64 ), physicsObj.GetBounds( ),
							   MASK_MONSTERSOLID, this );
		flying = floor.fraction >= 1.0f;
	}
	if ( flying != spawnArgs.GetBool( "vehFlying" ) ) {
		spawnArgs.SetBool( "vehFlying", flying );
	}
	const bool bucking = AnimalBuckingJK3SP( animator, spawnArgs );
	if ( bucking || flying || spawnArgs.GetBool( "vehCrashing" ) ) {
		speed = 0.0f;
	} else {
		const float previous = speed;
		if ( ( cmd.buttons & BUTTON_ZOOM ) &&
			 jkx::VehicleTurboReadyJK3( now, turboTime, spawnArgs.GetInt( "veh_turboRecharge" ), duration,
										turboSpeed ) ) {
			turboTime = now + duration;
			speed	  = turboSpeed;
			PlayMountSound( *this, "snd_soundTurbo", SND_CHANNEL_ITEM );
		}
		speed = jkx::AnimalSpeedJK3SP( speed, cmd.forwardmove, spawnArgs.GetFloat( "veh_acceleration" ) * modifier,
									   spawnArgs.GetFloat( "veh_decelIdle" ) * modifier,
									   spawnArgs.GetFloat( "veh_speedIdle" ), spawnArgs.GetFloat( "veh_speedMin" ),
									   maximum, turboSpeed, now, turboTime, walking );
		if ( now > turboTime && now > spawnArgs.GetInt( "vehSoundDebounce" ) && speed > maximum * 0.5f &&
			 ( previous < maximum * 0.5f || !gameLocal.random.RandomInt( 1001 ) ) ) {
			VehicleShiftSound( *this );
		}
		viewAngles.yaw = seat.mInputAngles.yaw;
		viewAxis	   = viewAngles.ToMat3( );
	}
	physicsObj.UseFlyMove( false );
	physicsObj.SetDelta( idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * speed * seconds );
	if ( !bucking ) {
		spawnArgs.Delete( "vehCrashing" );
		jkx::AnimalGaitJK3( animator, speed, maximum, walking, now < turboTime );
	}
}

// Academy AI_Animal.cpp. AAS walk reachabilities replace the waypoint neighbours.
static int AnimalNeighbor( idAAS &aas, int area ) {
	idList<int> neighbors;
	if ( area > 0 ) {
		for ( const idReachability *reach = aas.GetFile( )->GetArea( area ).reach; reach; reach = reach->next ) {
			if ( reach->travelType == TFL_WALK && reach->toAreaNum > 0 ) {
				neighbors.AddUnique( reach->toAreaNum );
			}
		}
	}
	return neighbors.Num( ) ? neighbors[ gameLocal.random.RandomInt( neighbors.Num( ) ) ] : 0;
}

jkxMount *jkxMount::AnimalUpdateLeader( ) {
	const idVec3 origin	  = physicsObj.GetOrigin( );
	const int	 self	  = gameLocal.GetSpawnId( this );
	const int	 old	  = spawnArgs.GetInt( "animalLeader" );
	int			 leaders  = 0;
	jkxMount	*closest  = NULL;
	jkxMount	*previous = NULL;
	float		 nearest  = 0.0f;
	// Self references form the pack list. Use spawn IDs so newly spawned
	// animals cannot inherit a removed leader's followers on slot reuse.
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == this || !ent->IsType( jkxMount::Type ) || ent->health <= 0 ||
			 idStr::Icmp( ent->spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
			continue;
		}
		jkxMount *other = static_cast<jkxMount *>( ent );
		if ( other->HasDrivers( ) || other->vfl.scripted ) {
			continue;
		}
		const int id = gameLocal.GetSpawnId( other );
		if ( id == old ) {
			previous = other;
		}
		if ( other->spawnArgs.GetInt( "animalLeader" ) != id ) {
			continue;
		}
		++leaders;
		const float range = ( other->physicsObj.GetOrigin( ) - origin ).LengthSqr( );
		if ( !closest || range < nearest ) {
			nearest = range;
			closest = other;
		}
	}
	// Check for a closer pack before retaining the old leader. If that
	// leader joined another pack, follow its new leader one link at a time.
	int selected = 0;
	if ( closest && jkx::JoinAnimalPack( nearest ) ) {
		selected = gameLocal.GetSpawnId( closest );
	} else if ( previous ) {
		selected = previous->spawnArgs.GetInt( "animalLeader" );
		if ( selected == old && jkx::LeaveAnimalPack( ( previous->physicsObj.GetOrigin( ) - origin ).LengthSqr( ) ) ) {
			selected = 0;
		}
	} else if ( jkx::CanLeadPack( leaders ) ) {
		selected = self;
	}
	spawnArgs.SetInt( "animalLeader", selected );
	idEntityPtr<jkxMount> leader;
	return selected != self && leader.SetSpawnId( selected ) ? leader.GetEntity( ) : NULL;
}

// STEER::FollowLeader stores one shared trailing point on the leader.
static idVec3 AnimalFollowPoint( jkxMount &leader, const idVec3 &origin, float radius, float leaderSpeed ) {
	const int remaining = leader.spawnArgs.GetInt( "followPosRecalcTime" ) - gameLocal.time;
	if ( remaining < 0 || ( leaderSpeed > 0 && remaining > 1000 ) ) {
		const idVec3 start	   = leader.GetPhysics( )->GetOrigin( );
		idVec3		 direction = start - origin;
		direction.Normalize( );
		trace_t trace;
		// FollowLeader probes the leader's step-height hull, ignoring
		// the herd itself. A point trace can place the follower in a wall.
		idBounds hull = leader.GetPhysics( )->GetBounds( );
		if ( hull[ 0 ].z + 18.0f < hull[ 1 ].z ) {
			hull[ 0 ].z += 18.0f;
		}
		const int	 mask = MASK_MONSTERSOLID & ~CONTENTS_BODY;
		const idVec3 end  = start - direction * ( 100.0f + radius );
		const bool	 inside =
			gameLocal.TraceBounds( &leader, trace, start, start, hull, mask | CONTENTS_AAS_SOLID, &leader );
		gameLocal.TraceBounds( &leader, trace, start, end, hull, inside ? mask : mask | CONTENTS_AAS_SOLID, &leader );
		if ( trace.fraction > 0.1f ) {
			leader.spawnArgs.SetVector( "followPos", trace.endpos + direction * radius );
		}
		const float scale = 1.0f - leaderSpeed / Max( 1.0f, Max( leaderSpeed, pm_speed.GetFloat( ) ) );
		const int	delay = 50 + gameLocal.random.RandomInt( 451 ) +
							int( scale * ( 3000 + gameLocal.random.RandomInt( 5001 ) ) ) + 8000 +
							gameLocal.random.RandomInt( 7001 );
		leader.spawnArgs.SetInt( "followPosRecalcTime", gameLocal.time + delay );
	}
	return leader.spawnArgs.FindKey( "followPos" ) ? leader.spawnArgs.GetVector( "followPos" ) : origin;
}

static idVec3 AnimalSeparation( jkxMount &actor, const idVec3 &origin, float radius ) {
	idEntity	*nearby[ MAX_GENTITIES ];
	const idVec3 range( radius + 60, radius + 60, radius * 2 );
	const int	 count = gameLocal.EntitiesTouchingBounds( &actor, idBounds( origin - range, origin + range ),
														   MASK_MONSTERSOLID, nearby, MAX_GENTITIES );
	idVec3		 steer = vec3_origin;
	int			 neighbors = 0;
	for ( int i = 0; i < count && neighbors < 20; ++i ) {
		const idEntity *other = nearby[ i ];
		if ( other == &actor || other->health <= 0 ||
			 ( !other->IsType( idActor::Type ) && !other->IsType( jkxMount::Type ) ) ) {
			continue;
		}
		// Activate fills the neighbor list before Separation assigns
		// each pair to the lower entity number.
		++neighbors;
		if ( other->entityNumber < actor.entityNumber ) {
			continue;
		}
		const idVec3 delta = origin - other->GetPhysics( )->GetOrigin( );
		if ( delta.LengthSqr( ) > 1.0f ) {
			steer += delta * ( 40.0f / delta.LengthSqr( ) );
		}
	}
	steer.z = 0;
	return steer;
}

void jkxMount::AnimalDefault( ) {
	if ( AnimalBuckingJK3SP( animator, spawnArgs ) ) {
		speed = 0.0f;
		physicsObj.SetDelta( vec3_origin );
		return;
	}
	const int	 now	= gameLocal.time;
	const idVec3 origin = physicsObj.GetOrigin( );
	idAAS		*aas	= gameLocal.GetAAS( "aas32" );
	const int	 area	= aas ? aas->PointReachableAreaNum( origin, physicsObj.GetBounds( ), AREA_REACHABLE_WALK ) : 0;
	jkxMount	*leader = AnimalUpdateLeader( );
	idVec3		 goal	= origin;
	bool		 walk	= true;
	const float	 maximum = spawnArgs.GetFloat( "veh_speedMax" );
	float		 desired = maximum;
	const jkx::animalReaction_t reaction =
		jkx::AnimalReaction( now, spawnArgs.GetInt( "charmUntil" ), spawnArgs.GetInt( "mind_trick_until" ),
							 spawnArgs.GetInt( "investigateSoundDebounceTime" ) );
	if ( reaction != jkx::animalReaction_t::NORMAL ) {
		spawnArgs.Delete( "animalGoal" );
		spawnArgs.Delete( "investigateDebounceTime" );
		if ( reaction == jkx::animalReaction_t::APPROACH ) {
			goal = spawnArgs.GetVector( "investigateGoal" );
		} else if ( reaction == jkx::animalReaction_t::FLEE ) {
			idVec3 away = origin - spawnArgs.GetVector( "investigateGoal" );
			away.z		= 0;
			away.Normalize( );
			goal = origin + away * maximum;
			walk = false;
		}
	} else if ( leader ) {
		const float	 radius		 = physicsObj.GetBounds( ).GetRadius( );
		const float	 leaderSpeed = leader->physicsObj.GetLinearVelocity( ).Length( );
		// The range check samples the previous shared follow position.
		// A distant follower still paths back to a stationary leader.
		bool		 local = ( leader->spawnArgs.GetVector( "followPos" ) - origin ).LengthSqr( ) < Square( 1000.0f );
		const idVec3 follow		 = AnimalFollowPoint( *leader, origin, radius, leaderSpeed );
		int			 destination = 0;
		if ( !local && area ) {
			destination = aas->PointReachableAreaNum( follow, physicsObj.GetBounds( ), AREA_REACHABLE_WALK );
			for ( const idReachability *reach = aas->GetFile( )->GetArea( area ).reach; reach; reach = reach->next ) {
				if ( reach->travelType == TFL_WALK && reach->toAreaNum == destination ) {
					local = true;
					break;
				}
			}
		}
		idVec3		 seek		 = vec3_origin;
		if ( !local || now - leader->spawnArgs.GetInt( "animalLastMove" ) <= 500 ) {
			seek				 = follow - origin;
			seek.z				 = 0;
			const float distance = seek.Normalize( );
			seek *= Min( 1.0f, distance / 50.0f ) * ( leaderSpeed > 0 ? Min( 1.0f, leaderSpeed / maximum ) : 1.0f );
			if ( !local && area ) {
				aasPath_t path;
				if ( destination &&
					 aas->WalkPathToGoal( path, area, origin, destination, follow, TFL_WALK | TFL_AIR ) ) {
					seek = path.moveGoal - origin;
					seek.Normalize( );
				} else {
					seek.Zero( );
				}
			}
		}
		seek += AnimalSeparation( *this, origin, radius );
		desired = maximum * Min( 1.0f, seek.Normalize( ) );
		goal	= origin + seek * desired;
		walk	= desired <= maximum * 0.275f;
	} else if ( area ) {
		if ( now > spawnArgs.GetInt( "investigateDebounceTime" ) ) {
			const int  choice = gameLocal.random.RandomInt( 11 );
			const bool moving = choice < 9;
			spawnArgs.SetBool( "animalWalk", moving && !gameLocal.random.RandomInt( 2 ) );
			const int duration =
				moving ? 3000 + gameLocal.random.RandomInt( 7001 ) : 2000 + gameLocal.random.RandomInt( 4001 );
			spawnArgs.SetInt( "investigateDebounceTime", now + duration );
			const int next		  = choice < 8 ? AnimalNeighbor( *aas, area ) : 0;
			idVec3	  destination = next ? aas->AreaCenter( next ) : origin;
			if ( choice == 8 ) {
				destination += idAngles( 0, gameLocal.random.RandomInt( 360 ), 0 ).ToForward( ) * 256.0f;
			}
			spawnArgs.SetVector( "animalGoal", destination );
		}
		goal = spawnArgs.GetVector( "animalGoal" );
		walk = spawnArgs.GetBool( "animalWalk" );
	}
	idVec3 direction	 = goal - origin;
	direction.z			 = 0;
	const float distance = direction.Normalize( );
	const float seconds	 = MS2SEC( gameLocal.GetMSec( ) );
	speed				 = 0;
	if ( distance > 20.0f && area ) {
		const float turn = spawnArgs.GetFloat( "veh_turningSpeed" ) * 60.0f * seconds;
		viewAngles.yaw += idMath::ClampFloat( -turn, turn, idMath::AngleDelta( direction.ToYaw( ), viewAngles.yaw ) );
		viewAxis		   = viewAngles.ToMat3( );
		const idVec3 point = origin + viewAxis[ 0 ] * Min( distance, 48.0f );
		trace_t		 path;
		gameLocal.TraceBounds( this, path, origin, point, physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
		if ( path.fraction >= 1.0f && viewAxis[ 0 ] * direction > 0.7f ) {
			trace_t floor;
			gameLocal.TracePoint( this, floor, point + idVec3( 0, 0, 12 ), point - idVec3( 0, 0, 24 ), MASK_SOLID,
								  this );
			if ( floor.fraction < 1.0f && floor.c.normal.z >= 0.7f ) {
				speed =
					leader && reaction == jkx::animalReaction_t::NORMAL ? desired : maximum * ( walk ? 0.275f : 1.0f );
			}
		}
	}
	if ( physicsObj.GetLinearVelocity( ).LengthSqr( ) > Square( 5.0f ) ) {
		spawnArgs.SetInt( "animalLastMove", now );
	}
	physicsObj.SetDelta( viewAxis[ 0 ] * speed * seconds );
	spawnArgs.Delete( "vehCrashing" );
	jkx::AnimalGaitJK3( animator, speed, maximum, walk, now < turboTime );
	if ( spawnArgs.GetBool( "trace_vehicle" ) && now / 250 != ( now - gameLocal.GetMSec( ) ) / 250 ) {
		gameLocal.Printf( "herd %d %s leader=%s area=%d speed=%.1f origin=%s reaction=%d\n", now, GetName( ),
						  leader ? leader->GetName( ) : "-", area, speed, origin.ToString( 1 ), int( reaction ) );
	}
}
