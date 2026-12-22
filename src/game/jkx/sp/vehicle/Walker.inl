#include "WalkerOrder.h"

// Raven SP AI_Atst.cpp, wp_atst.cpp and G_DriveATST. Q4 owns both movement and projectile flight.
const char *jkxMount::ExitWeapon( ) const {
	if ( !spawnArgs.GetBool( "legacy_walker" ) ) {
		return NULL;
	}
	return GetGameTitle( ) == jkx::GAME_JK2 ? "weapon_bryar" : "weapon_e11";
}

void jkxMount::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
					   float damageScale, int location ) {
	const int before = health;
	rvVehicleAnimated::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( !spawnArgs.GetBool( "legacy_walker" ) || health <= 0 || before <= health || location < 0 ) {
		return;
	}
	for ( int index = 3; index <= 4; ++index ) {
		const jointHandle_t joint = animator.GetJointHandle( spawnArgs.GetString( va( "muzzle%dBone0", index ) ) );
		if ( location == joint ) {
			const idStr key = va( "armDamage%d", index );
			const int	previous = spawnArgs.GetInt( key );
			const int	total	 = previous + before - health;
			spawnArgs.SetInt( key, total );
			if ( previous <= 40 && total > 40 && renderEntity.hModel ) {
				// GLM component names survive conversion. A material mask could hide unrelated panels.
				const char *surface = index == 3 ? "head_concussion_charger" : "head_light_blaster_cann";
				for ( int i = 0; i < 32; ++i ) {
					const char *name = renderEntity.hModel->GetHitSurfaceName( i );
					if ( !name ) {
						break;
					}
					if ( !idStr::Icmp( name, surface ) ) {
						renderEntity.suppressSurfaceMask |= 1u << i;
						UpdateVisuals( );
						if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
							gameLocal.Printf( "component %d %s hidden=%s total=%d mask=%x\n", gameLocal.time,
											  GetName( ), surface, total, renderEntity.suppressSurfaceMask );
						}
						break;
					}
				}
			}
		}
	}
}

bool jkxMount::FireATST( idEntity *owner, int index, const idVec3 &aim ) {
	// AI_Atst selects its own surviving side weapon. The player checks the actual bolt.
	if ( !index || ( owner != this && spawnArgs.GetInt( va( "armDamage%d", index ) ) > 40 ) || owner->health <= 0 ) {
		return false;
	}
	const bool npc	 = owner == this;
	const idStr name  = jkx::WalkerShotSP( index, npc );
	idVec3 muzzle;
	if ( !LaunchShot( owner, index, name, aim, npc ? &aim : NULL, muzzle ) ) {
		return false;
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "walkerShot %d %s %s muzzle=%d origin=%s\n", gameLocal.time, GetName( ), name.c_str( ), index,
						  muzzle.ToString( 1 ) );
	}
	return true;
}

// Both SP behavior sets walk to assigned markers during patrol and idle.
// A pending task belongs to one marker instance, even if a name is reused.
void jkxMount::Event_StartNavGoal( const char *goalName ) {
	idEntity *goal = jkxNPC::FindNavGoal( *this, goalName );
	if ( !spawnArgs.GetBool( "autonomous" ) || health <= 0 || !goal ) {
		gameLocal.Warning( "JKX_NAVGOAL_INVALID %s: '%s'", GetName( ), goalName );
		idThread::ReturnInt( -1 );
		return;
	}
	spawnArgs.Set( "walkerGoalName", goalName );
	spawnArgs.SetInt( "walkerGoal", gameLocal.GetSpawnId( goal ) );
	spawnArgs.SetInt( "walkerGoalStatus",
					  jkxNPC::NavGoalOverlapsAt( physicsObj, *goal, physicsObj.GetOrigin( ) ) ? 1 : 0 );
	spawnArgs.Delete( "walkerDistance" );
	Event_NavGoalStatus( goalName );
}

void jkxMount::Event_NavGoalStatus( const char *goalName ) {
	const bool current = health > 0 && !idStr::Icmp( spawnArgs.GetString( "walkerGoalName" ), goalName );
	idThread::ReturnInt( current ? spawnArgs.GetInt( "walkerGoalStatus", "-1" ) : -1 );
}

void jkxMount::ATSTPatrol( ) {
	usercmd_t cmd = { };
	if ( spawnArgs.GetInt( "walkerGoalStatus", "-1" ) ) {
		DriveATST( cmd, viewAngles );
		return;
	}
	idEntityPtr<idEntity> marker;
	marker.SetSpawnId( spawnArgs.GetInt( "walkerGoal" ) );
	idEntity	*goal	= marker.GetEntity( );
	const idVec3 origin = physicsObj.GetOrigin( );
	int			 status = -1;
	if ( goal && jkxNPC::NavGoalOverlapsAt( physicsObj, *goal, origin ) ) {
		status = 1;
	} else if ( goal ) {
		const idVec3 destination = goal->GetPhysics( )->GetOrigin( );
		idVec3		 waypoint	 = destination;
		RouteToGoal( destination, waypoint );
		const idVec3 delta	  = waypoint - origin;
		const float	 distance = delta.ToVec2( ).Length( );
		// Track progress along the corridor even when a detour initially
		// increases straight-line distance to the marker.
		if ( !spawnArgs.FindKey( "walkerDistance" ) || distance < spawnArgs.GetFloat( "walkerDistance" ) - 1.0f ||
			 ( waypoint - spawnArgs.GetVector( "walkerWaypoint" ) ).LengthSqr( ) > Square( 8.0f ) ) {
			spawnArgs.SetVector( "walkerWaypoint", waypoint );
			spawnArgs.SetFloat( "walkerDistance", distance );
			spawnArgs.SetInt( "walkerProgress", gameLocal.time );
		}
		const float timeout = ai_scriptedMoveTimeout.GetFloat( );
		if ( timeout <= 0 || gameLocal.time - spawnArgs.GetInt( "walkerProgress" ) < SEC2MS( timeout ) ) {
			if ( distance > 0 ) {
				cmd.forwardmove = 127;
			}
			DriveATST( cmd, distance > 0 ? delta.ToAngles( ) : viewAngles );
			return;
		}
	}
	spawnArgs.SetInt( "walkerGoalStatus", status );
	DriveATST( cmd, viewAngles );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "walkerGoal %d %s %s status=%d origin=%s\n", gameLocal.time, GetName( ),
						  spawnArgs.GetString( "walkerGoalName" ), status, origin.ToString( 1 ) );
	}
}

void jkxMount::ATSTAttack( ) {
	idEntityPtr<idActor> enemy;
	enemy.SetSpawnId( spawnArgs.GetInt( "walkerEnemy" ) );
	const idVec3 origin = physicsObj.GetOrigin( );
	const idVec3 eye	= origin + idVec3( 0, 0, 180 );
	const int	 team	= spawnArgs.GetInt( "team" );
	idActor		*target = enemy.GetEntity( );
	if ( !target || target->health <= 0 || target->IsHidden( ) || target->fl.notarget || target->team == team ) {
		target = NULL;
	}
	const jkx::walkerOrder_t order = jkx::WalkerOrderSP( target != NULL, spawnArgs.GetBool( "look_for_enemies", "1" ),
														 spawnArgs.GetBool( "chaseEnemies", "1" ) );
	usercmd_t				 cmd   = { };
	if ( !target ) {
		if ( order == jkx::walkerOrder_t::Patrol && gameLocal.time >= spawnArgs.GetInt( "nextScan" ) ) {
			spawnArgs.SetInt( "nextScan", gameLocal.time + 250 );
			const float range = Square( spawnArgs.GetFloat( "visrange", "4096" ) );
			// NPC_CheckPlayerTeamStealth stops at the first qualifying client
			// in entity order, even when another candidate is closer.
			for ( int i = 0; i < gameLocal.num_entities; ++i ) {
				idEntity *ent = gameLocal.entities[ i ];
				if ( !ent || !ent->IsType( idActor::Type ) || ent->health <= 0 || ent->IsHidden( ) ||
					 ent->fl.notarget || !ent->fl.takedamage ) {
					continue;
				}
				idActor	   *actor	 = static_cast<idActor *>( ent );
				const float distance = ( actor->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( );
				if ( actor->team == team || distance >= range ) {
					continue;
				}
				trace_t sight;
				gameLocal.TracePoint( this, sight, eye, actor->GetEyePosition( ), MASK_OPAQUE, this );
				if ( sight.fraction == 1 || sight.c.entityNum == actor->entityNumber ) {
					target = actor;
					break;
				}
			}
			spawnArgs.SetInt( "walkerEnemy", target ? gameLocal.GetSpawnId( target ) : 0 );
			if ( target ) {
				// Patrol consumes this command. Attack and hunt start on the next one.
				DriveATST( cmd, viewAngles );
				return;
			}
		}
		ATSTPatrol( );
		return;
	}
	// Do not count time spent fighting against the no-progress timeout.
	if ( !spawnArgs.GetInt( "walkerGoalStatus", "-1" ) ) {
		spawnArgs.Delete( "walkerDistance" );
	}
	const idVec3 aim   = target->GetEyePosition( );
	const idVec3 delta = aim - eye;
	const float	 range = delta.ToVec2( ).LengthSqr( );
	trace_t		 sight;
	gameLocal.TracePoint( this, sight, eye, aim, MASK_OPAQUE, this );
	const bool visible = sight.fraction == 1 || sight.c.entityNum == target->entityNumber;
	idVec3	   heading = delta;
	if ( order == jkx::walkerOrder_t::Hunt ) {
		cmd.forwardmove = 127;
		idVec3 waypoint;
		if ( RouteToGoal( target->GetPhysics( )->GetOrigin( ), waypoint ) ) {
			heading = waypoint - origin;
		}
	}
	DriveATST( cmd, heading.ToAngles( ) );
	if ( !visible ) {
		return;
	}
	const bool blaster = spawnArgs.GetInt( "armDamage4" ) <= 40;
	const bool charger = spawnArgs.GetInt( "armDamage3" ) <= 40;
	const bool alt	   = range > Square( 640.0f ) && blaster && charger && gameLocal.random.RandomInt( 2 );
	const int  index   = jkx::ATSTMuzzle( range, blaster, charger, alt );
	if ( index && gameLocal.time >= spawnArgs.GetInt( "atkDelay" ) && FireATST( this, index, aim ) ) {
		spawnArgs.SetInt( "atkDelay", gameLocal.time + 500 + gameLocal.random.RandomInt( 2501 ) );
	}
}
