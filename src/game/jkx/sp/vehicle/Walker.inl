// Copyright (C) 2026 JKX
#include "WalkerOrder.h"
#include "../script/TargetName.h"
#include "../../script/Behavior.h"
#include "../../script/MoveTask.h"
#include "../../../ai/AI_Manager.h"
#include "../ai/Perception.h"
#include "../ai/Sight.h"
#include "../../ai/AlertEvents.h"
#include "../../ai/Jedi.h"
#include "../../ai/SightGrid.h"
#include "../../ai/StormtrooperTactics.h"
#include "../../force/Powers.h"
#include "../../force/Speed.h"
#include "../../gamesys/Timer.h"
#include "../../jk3sp/ai/Spawn.h"
#include "../../weapon/SaberBlade.h"

// Raven SP AI_Atst.cpp, wp_atst.cpp and G_DriveATST. Q4 owns both movement and projectile flight.
const char *jkxMount::ExitWeapon( ) const {
	if ( !spawnArgs.GetBool( "legacy_walker" ) ) {
		return NULL;
	}
	return GetGameTitle( ) == jkx::GAME_JK2 ? "weapon_bryar" : "weapon_e11";
}

void jkxMount::DamageWalkerArmsSP( int before, int location ) {
	for ( int index = 3; index <= 4; ++index ) {
		const jointHandle_t joint = animator.GetJointHandle( spawnArgs.GetString( va( "muzzle%dBone0", index ) ) );
		if ( location == joint ) {
			const idStr key		 = va( "armDamage%d", index );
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

void jkxMount::UpdateDriverATST( idActor &driver, int buttons, const idVec3 &aim ) {
	const bool			selected = spawnArgs.GetBool( "sideGuns" );
	bool				side	 = spawnArgs.GetBool( "walkerSideActive" );
	jkx::weaponSwitch_t change;
	change.phase	= static_cast<jkx::weaponSwitchPhase_t>( spawnArgs.GetInt( "walkerSwitchPhase" ) );
	change.deadline = spawnArgs.GetInt( "walkerSwitchUntil" );
	const jkx::weaponSwitchPhase_t previous = change.phase;
	const bool					   ready =
		jkx::WalkerBankReadySP( change, side, selected, gameLocal.time, spawnArgs.GetInt( "walkerShotUntil" ),
								GetGameTitle( ) == jkx::GAME_JK3 );
	if ( change.phase != previous ) {
		spawnArgs.SetBool( "walkerSideActive", side );
		spawnArgs.SetInt( "walkerSwitchPhase", static_cast<int>( change.phase ) );
		spawnArgs.SetInt( "walkerSwitchUntil", change.deadline );
	}
	if ( !ready || !( buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) || driver.health <= 0 ) {
		return;
	}
	const bool alternate = ( buttons & BUTTON_ZOOM ) != 0;
	if ( !jkx::ConsumeWalkerShotSP( driver, side, alternate ) ) {
		spawnArgs.SetInt( "walkerShotUntil", gameLocal.time + 500 );
		if ( driver.IsType( idPlayer::Type ) ) {
			// EV_NOAMMO runs the rider's normal selection debounce and bank toggle.
			static_cast<idPlayer &>( driver ).SelectReplacementSP( -1 );
		}
		return;
	}
	// PM_Weapon charges time and ammo before FireWeapon can discover that
	// the selected side cannon has been shot off.
	const idDict *data =
		jkx::ArsenalDataSP( jkx::GameVariant( GetGameTitle( ), false ), side ? "wp_atst_side" : "wp_atst_main" );
	const int delay	   = data ? Max( 0, data->GetInt( alternate ? "source_altfiretime" : "source_firetime" ) ) : -1;
	int		  interval = jkx::WalkerRefireSP( side, alternate, delay );
	if ( driver.IsType( idPlayer::Type ) ) {
		const float scale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
		interval =
			jkx::WalkerShotTimeSP( interval, scale, GetGameTitle( ) == jkx::GAME_JK3,
								   jkx::SpeedActive( gameLocal.time, driver.spawnArgs.GetInt( "force_speed_until" ) ),
								   jkx::ActiveRank( driver, jkx::campaignPower_t::Rage ) > 0,
								   driver.spawnArgs.GetBool( "script_player_locked" ) );
	}
	spawnArgs.SetInt( "walkerShotUntil", gameLocal.time + interval );
	FireATST( &driver, jkx::WalkerBarrelSP( side, alternate ), aim );
}

bool jkxMount::FireATST( idEntity *owner, int index, const idVec3 &aim ) {
	// AI_Atst selects its own surviving side weapon. The player checks the actual bolt.
	if ( !index || ( owner != this && spawnArgs.GetInt( va( "armDamage%d", index ) ) > 40 ) || owner->health <= 0 ) {
		return false;
	}
	const bool	npc	 = owner == this;
	const idStr name = jkx::WalkerShotSP( index, npc );
	idVec3		muzzle;
	if ( !LaunchShot( owner, index, name, aim, npc ? &aim : NULL, muzzle ) ) {
		return false;
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "walkerShot %d %s %s muzzle=%d origin=%s\n", gameLocal.time, GetName( ), name.c_str( ), index,
						  muzzle.ToString( 1 ) );
	}
	return true;
}

void jkxMount::Event_SetActor( const char *field, float value ) {
	if ( !gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" ) ) {
		if ( value && !animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		jkx::WriteAnimationHold( spawnArgs,
								 jkx::ReadAnimationHold( spawnArgs ).Set( gameLocal.time, int( value ), true, true ) );
		idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, true, true, true, true ) );
		return;
	}
	if ( gameLocal.isMultiplayer || !spawnArgs.GetBool( "autonomous" ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	}
	const bool enabled = value != 0;
	if ( !idStr::Icmp( field, "SET_BEHAVIOR_STATE" ) && ( value == 1 || value == 7 ) ) {
		spawnArgs.Set( "behavior", jkx::behaviorOrders[ int( value ) ] );
	} else if ( !idStr::Icmp( field, "SET_CHASE_ENEMIES" ) ) {
		spawnArgs.SetBool( "chaseEnemies", enabled );
	} else if ( !idStr::Icmp( field, "SET_LOOK_FOR_ENEMIES" ) ) {
		spawnArgs.SetBool( "look_for_enemies", enabled );
	} else if ( !idStr::Icmp( field, "SET_IGNOREENEMIES" ) ) {
		spawnArgs.SetBool( "walkerIgnoreEnemies", enabled );
	} else if ( !idStr::Icmp( field, "SET_IGNOREPAIN" ) ) {
		spawnArgs.SetBool( "ignore_pain", enabled );
	} else if ( !idStr::Icmp( field, "SET_IGNOREALERTS" ) ) {
		spawnArgs.SetBool( "ignore_alerts", enabled );
	} else if ( !idStr::Icmp( field, "SET_LOCKED_ENEMY" ) ) {
		spawnArgs.SetBool( "locked_enemy", enabled );
	} else if ( !idStr::Icmp( field, "SET_RUNNING" ) || !idStr::Icmp( field, "SET_WALKING" ) ) {
		const bool run = !idStr::Icmp( field, "SET_RUNNING" );
		spawnArgs.SetBool( run ? "walkerRun" : "walkerWalk", enabled );
		if ( enabled ) {
			spawnArgs.Delete( run ? "walkerWalk" : "walkerRun" );
		}
	} else if ( !idStr::Icmp( field, "SET_SHOOTDIST" ) ) {
		spawnArgs.SetFloat( "shootDistance", value );
	} else if ( !idStr::Icmp( field, "SET_USE_CP_NEAREST" ) ) {
		spawnArgs.SetBool( "use_cp_nearest", enabled );
	} else if ( enabled || ( idStr::Icmp( field, "SET_LOCKYAW_OFF" ) && idStr::Icmp( field, "SET_CROUCHED" ) ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	}
	idThread::ReturnInt( 1 );
}

void jkxMount::Event_SetNamedEnemy( const char *target ) {
	if ( gameLocal.isMultiplayer || !spawnArgs.GetBool( "autonomous" ) || health <= 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( !idStr::Icmp( target, "null" ) || !idStr::Icmp( target, "none" ) ) {
		if ( GetGameTitle( ) != jkx::GAME_JK3 || !spawnArgs.GetBool( "locked_enemy" ) ) {
			spawnArgs.Delete( "walkerEnemy" );
		}
	} else {
		// Q3_SetEnemy also accepts an authored damageable mover.
		idEntity *entity = jkx::FindScriptTargetSP( *this, target );
		if ( entity && entity != this && !entity->fl.notarget && entity->health > 0 ) {
			spawnArgs.SetInt( "walkerEnemy", gameLocal.GetSpawnId( entity ) );
		} else {
			gameLocal.Warning( "JKX_ENEMY_INVALID on '%s' (target '%s')", GetName( ), target );
		}
	}
	idThread::ReturnInt( 1 );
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
	// A second order to the same marker supersedes the first join.
	jkx::AssignMoveTask( spawnArgs );
	spawnArgs.Set( "navgoal_task", goalName );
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

void jkxMount::ATSTPatrol( const idVec3 *aim ) {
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
			if ( aim ? !spawnArgs.GetBool( "walkerWalk" ) : spawnArgs.GetBool( "walkerRun" ) ) {
				cmd.buttons |= BUTTON_RUN;
			}
			if ( aim ) {
				DriveATST( cmd, aim->ToAngles( ) );
				idVec3 direction( delta.x, delta.y, 0 );
				direction.Normalize( );
				physicsObj.SetDelta( direction * speed * MS2SEC( gameLocal.GetMSec( ) ) );
			} else {
				DriveATST( cmd, distance > 0 ? delta.ToAngles( ) : viewAngles );
			}
			return;
		}
	}
	spawnArgs.SetInt( "walkerGoalStatus", status );
	DriveATST( cmd, aim ? aim->ToAngles( ) : viewAngles );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "walkerGoal %d %s %s status=%d origin=%s\n", gameLocal.time, GetName( ),
						  spawnArgs.GetString( "walkerGoalName" ), status, origin.ToString( 1 ) );
	}
}

static bool WalkerOpponentSP( jkxMount &walker, idActor *actor, bool academy ) {
	if ( !actor || actor == &walker || actor->GetInstance( ) != walker.GetInstance( ) || actor->health <= 0 ||
		 actor->IsHidden( ) || actor->fl.notarget || actor->team == walker.team ) {
		return false;
	}
	// Only client-backed targets participate. An empty drivable AT-ST is a
	// prop, whereas a ridden one represents the pilot after G_DriveATST.
	if ( actor->IsType( rvVehicle::Type ) && !actor->spawnArgs.GetBool( "autonomous" ) &&
		 !static_cast<rvVehicle *>( actor )->HasDrivers( ) ) {
		return false;
	}
	const int sought = walker.team == AITEAM_MARINE ? AITEAM_STROGG : AITEAM_MARINE;
	if ( actor->team == sought ) {
		return true;
	}
	if ( !academy || !actor->IsType( idAI::Type ) ) {
		return false;
	}
	// Academy NPC_ValidEnemy also recognizes a rampaging Rancor or Wampa.
	const char *kind = actor->spawnArgs.GetString( "npc_class" );
	return static_cast<idAI *>( actor )->GetEnemy( ) &&
		   ( !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "wampa" ) );
}

static bool WalkerClearSightSP( jkxMount &walker, idActor &target, const idVec3 &eye ) {
	const idVec3 spots[] = { jkx::OutcastActorOrigin( target ), jk2::ActorHeadSpot( target ) };
	for ( const idVec3 &spot : spots ) {
		if ( jkx::ClearSightSegmentSP( walker, eye, spot, target ) ) {
			return true;
		}
	}
	return false;
}

static bool WalkerNoticeSP( jkxMount &walker, idActor &actor, bool academy, const idVec3 &eye, const idVec3 &forward,
							float range, float hfov, float vfov ) {
	const float distance = ( actor.GetPhysics( )->GetOrigin( ) - walker.GetPhysics( )->GetOrigin( ) ).Length( );
	const bool	flying	 = actor.IsType( jkxJedi::Type ) ? static_cast<jkxJedi &>( actor ).SaberInFlight( )
														 : actor.spawnArgs.GetBool( "saber_inflight" );
	const bool	blade	 = jkx::HasActiveSaber( actor ) && !flying;
	if ( jkx::CloseNoticeSP( academy, actor.IsCrouching( ), blade, true, distance ) ) {
		return true;
	}
	if ( range <= 0 || distance > range || hfov <= 0 || vfov <= 0 ||
		 !jk2::ActorInFOV( walker, actor, forward, hfov, vfov ) || !WalkerClearSightSP( walker, actor, eye ) ) {
		return false;
	}
	if ( !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "atst" ) ||
		 actor.spawnArgs.GetBool( "legacy_walker" ) ) {
		return true;
	}
	idVec3 top				= actor.GetPhysics( )->GetOrigin( );
	top.z					= actor.GetPhysics( )->GetAbsBounds( )[ 1 ].z - 4.0f;
	const idAngles bearing	= ( top - eye ).ToAngles( );
	const idAngles facing	= forward.ToAngles( );
	const float	   yaw		= idMath::Fabs( idMath::AngleDelta( bearing.yaw, facing.yaw ) );
	const float	   pitch	= idMath::Fabs( idMath::AngleDelta( bearing.pitch, facing.pitch ) );
	const int	   contents = gameLocal.clip[ walker.GetInstance( ) ]->PointContents( top );
	const float	   loss		= jk2::TrooperVisibilityLoss(
		false, ( contents & CONTENTS_WATER ) != 0,
		( contents & CONTENTS_WATER ) &&
			( gameLocal.clip[ walker.GetInstance( ) ]->PointContents( eye ) & CONTENTS_WATER ),
		( contents & CONTENTS_FOG ) != 0 );
	const float light =
		jk2::DirectedLightLevel( jkx::OutcastActorOrigin( actor ) ) + ( blade ? 200.0f / 255.0f : 0.0f );
	const bool crouching =
		actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).usercmd.upmove < 0 : actor.IsCrouching( );
	const jk2::notice_t notice = jk2::RateTrooperSight(
		distance / range, Max( 0.0f, 1 - yaw / hfov ), Max( 0.0f, 1 - pitch / vfov ), light,
		actor.GetPhysics( )->GetLinearVelocity( ).Length( ) / 250.0f, jkx::SightTurn( actor ), loss, crouching );
	if ( notice == jk2::notice_t::CAUTIOUS && !walker.spawnArgs.GetBool( "ignore_alerts" ) ) {
		// Partial sightings only become recognition in the last half second.
		if ( jkx::TimerDone( walker.spawnArgs, "enemyLastVisible", gameLocal.time ) ) {
			walker.spawnArgs.SetInt( "enemyLastVisible", gameLocal.time + 4500 + gameLocal.random.RandomInt( 4001 ) );
			return false;
		}
		return jkx::WalkerSuspicionSP( gameLocal.time, walker.spawnArgs.GetInt( "enemyLastVisible" ) );
	}
	return notice == jk2::notice_t::REALIZED;
}

// NPC_CheckEnemyExt defaults to checkAlerts=false. A lost target runs
// NPC_FindNearestEnemy once before patrol resumes its ordered stealth scan.
static idActor *WalkerNearestEnemySP( jkxMount &walker, bool academy, const idVec3 &eye, const idVec3 &forward,
									  float range, float hfov, float vfov ) {
	if ( range <= 0 ) {
		return NULL;
	}
	const idVec3 origin = jkx::OutcastActorOrigin( walker );
	idEntity	*nearby[ 256 ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( &walker, idBounds( origin, origin ).Expand( range ), -1, nearby, 256 );
	float	 closest = idMath::INFINITY;
	idActor *best	 = NULL;
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = nearby[ i ];
		if ( !entity || !entity->IsType( idActor::Type ) ) {
			continue;
		}
		idActor *actor = static_cast<idActor *>( entity );
		if ( !WalkerOpponentSP( walker, actor, academy ) ) {
			continue;
		}
		const float distance = ( jkx::OutcastActorOrigin( *actor ) - origin ).LengthSqr( );
		if ( distance < closest && distance <= Square( range ) &&
			 jk2::ActorInFOV( walker, *actor, forward, hfov, vfov ) && WalkerClearSightSP( walker, *actor, eye ) ) {
			closest = distance;
			best	= actor;
		}
	}
	return best;
}

void jkxMount::ATSTAttack( ) {
	// NPC_BSCinematic follows the scripted marker even with a live enemy.
	if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_cinematic" ) ||
		 spawnArgs.GetBool( "walkerIgnoreEnemies" ) ) {
		ATSTPatrol( );
		return;
	}
	idEntityPtr<idEntity> enemy;
	enemy.SetSpawnId( spawnArgs.GetInt( "walkerEnemy" ) );
	const idVec3 origin	 = physicsObj.GetOrigin( );
	const idVec3 eye	 = idActor::GetEyePosition( );
	const bool	 academy = GetGameTitle( ) == jkx::GAME_JK3;
	const float	 hfov	 = spawnArgs.GetFloat( "hfov", "120" );
	const float	 vfov	 = spawnArgs.GetFloat( "vfov", "22" );
	idEntity	*target	 = enemy.GetEntity( );
	const int	 cull	 = gameLocal.world ? gameLocal.world->spawnArgs.GetInt( "distanceCull" ) : 0;
	const float	 visual	 = spawnArgs.GetFloat( "visrange", "1024" );
	const float	 range = jkx::WalkerSightRangeSP( academy, academy ? jkx::InitialVisrangeJK3( visual, cull ) : visual );
	if ( !target ||
		 ( target->IsType( idActor::Type ) ? !WalkerOpponentSP( *this, static_cast<idActor *>( target ), academy )
										   : target->health <= 0 || target->fl.notarget || target->IsHidden( ) ) ) {
		target = NULL;
		if ( spawnArgs.GetInt( "walkerEnemy" ) ) {
			spawnArgs.Delete( "locked_enemy" );
			target = WalkerNearestEnemySP( *this, academy, eye, viewAxis[ 0 ], range, hfov, vfov );
			spawnArgs.SetInt( "walkerEnemy", target ? gameLocal.GetSpawnId( target ) : 0 );
			if ( !target ) {
				spawnArgs.SetInt( "nextScan", gameLocal.time + 100 );
				DriveATST( usercmd_t{ }, viewAngles );
				return;
			}
		}
	} else {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player && player != target && WalkerOpponentSP( *this, player, academy ) &&
			 jkx::ReconsiderPlayerSP( academy, false, spawnArgs.GetBool( "locked_enemy" ), team == AITEAM_STROGG,
									  ( target->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ),
									  ( player->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ) ) &&
			 jk2::ActorInFOV( *this, *player, viewAxis[ 0 ], hfov, vfov ) ) {
			target = player;
			spawnArgs.SetInt( "walkerEnemy", gameLocal.GetSpawnId( target ) );
		}
	}
	const jkx::walkerOrder_t order = jkx::WalkerOrderSP( target != NULL, spawnArgs.GetBool( "look_for_enemies", "1" ),
														 spawnArgs.GetBool( "chaseEnemies", "1" ) );
	usercmd_t				 cmd   = { };
	if ( !target ) {
		if ( order == jkx::walkerOrder_t::Patrol && gameLocal.time >= spawnArgs.GetInt( "nextScan" ) ) {
			spawnArgs.SetInt( "nextScan", gameLocal.time + 100 );
			// NPC_CheckPlayerTeamStealth stops at the first qualifying client
			// in entity order, even when another candidate is closer.
			for ( int i = 0; i < gameLocal.num_entities; ++i ) {
				idEntity *ent = gameLocal.entities[ i ];
				if ( !ent || !ent->IsType( idActor::Type ) ) {
					continue;
				}
				idActor *actor = static_cast<idActor *>( ent );
				if ( WalkerOpponentSP( *this, actor, academy ) &&
					 WalkerNoticeSP( *this, *actor, academy, eye, viewAxis[ 0 ], range, hfov, vfov ) ) {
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
	idActor		*actor	 = target->IsType( idActor::Type ) ? static_cast<idActor *>( target ) : NULL;
	const idVec3 aim	 = actor ? actor->GetEyePosition( ) : target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idVec3 heading = aim - eye;
	if ( jkx::WalkerFollowsMarkerSP( order, spawnArgs.GetInt( "walkerGoalStatus", "-1" ) ) ) {
		ATSTPatrol( &heading );
	} else if ( order == jkx::walkerOrder_t::Hunt ) {
		cmd.forwardmove = 127;
		cmd.buttons |= BUTTON_RUN;
		// NPC_CheckCombatMove keeps facing the target while navigating a detour.
		DriveATST( cmd, heading.ToAngles( ) );
		idVec3		 waypoint;
		const idVec3 destination = target->GetPhysics( )->GetOrigin( );
		idVec3		 direction	 = ( RouteToGoal( destination, waypoint ) ? waypoint : destination ) - origin;
		direction.z				 = 0;
		direction.Normalize( );
		physicsObj.SetDelta( direction * speed * MS2SEC( gameLocal.GetMSec( ) ) );
	} else {
		// Holding fire position suspends any pending marker timeout.
		spawnArgs.Delete( "walkerDistance" );
		DriveATST( cmd, heading.ToAngles( ) );
	}
	// Keep native movement running between Raven behavior decisions. Do
	// not redraw the side bank or advance the firing timer on interim ticks.
	if ( gameLocal.time < spawnArgs.GetInt( "nextScan" ) ) {
		return;
	}
	spawnArgs.SetInt( "nextScan", gameLocal.time + 100 );
	const bool visible =
		actor ? WalkerClearSightSP( *this, *actor, eye ) : jkx::ClearSightSegmentSP( *this, eye, aim, *target );
	if ( !visible && order == jkx::walkerOrder_t::Hunt ) {
		return;
	}
	const float horizontal = ( target->GetPhysics( )->GetOrigin( ) - origin ).ToVec2( ).LengthSqr( );
	const float bankRange  = jkx::WalkerSideBankSP( horizontal ) ? horizontal : 0.0f;
	const bool	blaster	   = spawnArgs.GetInt( "armDamage4" ) <= 40;
	const bool	charger	   = spawnArgs.GetInt( "armDamage3" ) <= 40;
	const bool	alt		   = bankRange > Square( 640.0f ) && blaster && charger && gameLocal.random.RandomInt( 2 );
	const int	index	   = jkx::ATSTMuzzle( bankRange, blaster, charger, alt );
	// ATST_Ranged schedules recovery before the weapon command, even when
	// the destroyed side guns leave the walker with WP_NONE.
	if ( visible && jkx::TimerDone( spawnArgs, "atkDelay", gameLocal.time ) ) {
		spawnArgs.SetInt( "atkDelay", gameLocal.time + 500 + gameLocal.random.RandomInt( 2501 ) );
		FireATST( this, index, aim );
	}
}
