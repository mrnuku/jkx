// Copyright (C) 2026 JKX
#include "Steering.h"
#include "Behavior.h"

#include "NPCSpawn.h"

static idCVar d_patched( "d_patched", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT, "use Academy patched navigation" );

namespace jkx {

bool UnlockedDoorJK3MP( idEntity *obstacle ) {
	if ( !obstacle || !obstacle->IsType( idDoor::Type ) ) {
		return false;
	}
	idDoor	   &door = DoorMaster( *static_cast<idDoor *>( obstacle ) );
	const char *name = door.spawnArgs.GetString( "source_targetname" );
	if ( !*name ) {
		return !door.IsLocked( ) && !door.health && !door.spawnArgs.GetBool( "inactive" ) &&
			   DoorTriggerAllowsJK3MP( door.HasDoorTrigger( ), door.DoorTriggerEnabled( ),
									   door.spawnArgs.GetInt( "triggerLockCount" ) ) &&
			   !door.spawnArgs.GetBool( "player_use_brush" ) && !door.spawnArgs.GetBool( "force_activate" );
	}
	// G_EntIsUnlockedDoor only recognizes an active trigger_multiple in
	// the arena, including its second target. Campaigns also allow once.
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		const idDict &args = ent->spawnArgs;
		if ( ent->GetInstance( ) == door.GetInstance( ) && !args.GetBool( "inactive" ) &&
			 !idStr::Icmp( args.GetString( "source_classname", args.GetString( "source_class" ) ),
						   "trigger_multiple" ) &&
			 ( !idStr::Icmp( args.GetString( "source_target" ), name ) ||
			   !idStr::Icmp( DoorTriggerTarget2( args ), name ) ) ) {
			return true;
		}
	}
	return false;
}

static bool ClearPathToGoalJK3MP( jkxNPC &actor, const idVec3 &end, idEntity *goal, idEntity *&blocker ) {
	const idPhysics &body	= *actor.GetPhysics( );
	const idVec3	 offset = end - body.GetOrigin( );
	const int		 mask	= ( body.GetClipMask( ) & ~CONTENTS_BODY ) | CONTENTS_AAS_SOLID;
	trace_t			 trace;
	const float		 fraction = TraceAhead( actor, trace, end, mask, true );
	if ( fraction >= 1 ) {
		return true;
	}
	blocker			   = gameLocal.GetTraceEntity( trace );
	const idVec3 &maxs = body.GetBounds( )[ 1 ];
	// Only NPC_ClearPathToGoal retries the near-end tolerance for a
	// high flying goal. NAV_CheckAhead itself keeps the 48-unit limit.
	if ( CheckAhead( fraction, offset.z, offset.Length( ), Max( maxs.x, maxs.y ), UnlockedDoorJK3MP( blocker ),
					 goal && actor.FlyingCreature( ) ) ) {
		return true;
	}
	return goal && ( actor.FlyingCreature( ) || idMath::Fabs( offset.z ) <= 48 ) &&
		   ( goal->spawnArgs.FindKey( "navgoal_half_width" ) || goal->spawnArgs.FindKey( "navgoal_radius" ) ) &&
		   jkxNPC::NavGoalOverlapsAt( body, *goal, trace.endpos );
}

}

// The original NPC_GetMoveDirection is still used by the flying hunters.
// NAV_MoveToGoal tries the closest point on the edge before the start node.
static bool FlightWaypointJK3MP( jkxNPC &actor, idEntity &target, idVec3 &step, idVec3 &path ) {
	idVec3 start;
	if ( !jkx::FlightHopJK3MP( actor, target, start, step ) ) {
		return false;
	}
	idEntity *hit = NULL;
	if ( !jkx::ClearPathToGoalJK3MP( actor, step, NULL, hit ) ) {
		const idVec3 edge  = step - start;
		const float	 along = ( actor.GetPhysics( )->GetOrigin( ) - start ) * edge;
		step			   = start + edge * jkx::FlightProjectionJK3MP( along, edge.LengthSqr( ) );
		if ( !jkx::ClearPathToGoalJK3MP( actor, step, NULL, hit ) ) {
			step = start;
		}
	}
	path = start - step;
	path.Normalize( );
	return true;
}

static bool FlightCanyonJK3MP( jkxNPC &actor, const idVec3 &center, const idVec3 &path, float radius ) {
	// PerpendicularVector chooses the least aligned coordinate axis.
	int axis = 0;
	for ( int i = 1; i < 3; ++i ) {
		if ( idMath::Fabs( path[ i ] ) < idMath::Fabs( path[ axis ] ) ) {
			axis = i;
		}
	}
	idVec3 side = path.Cross( mat3_identity[ axis ] );
	if ( side.Normalize( ) == 0 ) {
		return false;
	}
	const idPhysics &body = *actor.GetPhysics( );
	int				 mask = body.GetClipMask( ) | CONTENTS_AAS_SOLID;
	for ( int sign = 1; sign >= -1; sign -= 2 ) {
		const idVec3 point = center + side * ( radius * sign );
		trace_t		 trace;
		if ( !gameLocal.TraceBounds( &actor, trace, point, point, body.GetBounds( ), mask, &actor ) ) {
			return false;
		}
		if ( trace.c.contents & CONTENTS_AAS_SOLID ) {
			mask &= ~CONTENTS_AAS_SOLID;
			if ( !gameLocal.TraceBounds( &actor, trace, point, point, body.GetBounds( ), mask, &actor ) ) {
				return false;
			}
		}
	}
	return true;
}

bool jkxNPC::FlightRouteJK3MP( idEntity &target, idVec3 &direction ) {
	const idVec3 origin = physicsObj.GetOrigin( );
	const idVec3 goal	= jkx::ArenaSenseOrigin( target );
	idVec3		 step	= goal;
	idVec3		 path	= goal - origin;
	path.Normalize( );
	idEntity  *hit	 = NULL;
	const bool macro = !jkx::ClearPathToGoalJK3MP( *this, goal, &target, hit );
	if ( macro && !FlightWaypointJK3MP( *this, target, step, path ) ) {
		TurnToward( goal );
		return false;
	}
	direction			   = step - origin;
	const float	  distance = Min( direction.Normalize( ), 128.f );
	trace_t		  trace;
	const float	  fraction = jkx::TraceAhead( *this, trace, origin + direction * distance, CONTENTS_BODY, true );
	const idVec3 &maxs	   = physicsObj.GetBounds( )[ 1 ];
	if ( jkx::CheckAhead( fraction, direction.z * distance, distance, Max( maxs.x, maxs.y ), false, false ) ) {
		return true;
	}
	idEntity *blocker = gameLocal.GetTraceEntity( trace );
	if ( !blocker || blocker == &target ) {
		return true;
	}
	const idVec3 point	 = jkx::ArenaSenseOrigin( *blocker );
	idVec3		 blocked = point - origin;
	const float	 length	 = blocked.Normalize( );
	const float	 radius	 = jkx::AvoidRadius( *this ) + jkx::AvoidRadius( *blocker );
	const bool	 occupied =
		!blocker->IsType( idItem::Type ) && blocker->GetPhysics( )->GetAbsBounds( ).Expand( 12 ).ContainsPoint( goal );
	if ( occupied && distance > 64 ) {
		return true;
	}
	if ( !occupied && !( blocker->IsType( idPlayer::Type ) && FlightCanyonJK3MP( *this, point, path, radius ) ) ) {
		// NAV_Bypass tries opposite a crossing actor, then alternating
		// full and half arcs. NAVNEW's held sidestep does not apply.
		idVec3 velocity = blocker->GetPhysics( )->GetLinearVelocity( );
		if ( blocker->IsType( idActor::Type ) && velocity.Normalize( ) > 0 &&
			 jkx::FlightCrossingJK3MP( velocity * blocked ) &&
			 jkx::ClearPathToGoalJK3MP( *this, origin - velocity * length, NULL, hit ) ) {
			direction = -velocity;
			return true;
		}
		const float arc = jkx::SidestepArc( length, radius );
		for ( int i = 0; i < 4; ++i ) {
			const float	 yaw  = blocked.ToYaw( ) + jkx::FlightArcJK3MP( arc, blocked * -viewAxis[ 1 ], i );
			const idVec3 side = idAngles( 0, yaw, 0 ).ToForward( );
			if ( jkx::ClearPathToGoalJK3MP( *this, origin + side * length, NULL, hit ) ) {
				direction = side;
				return true;
			}
		}
		if ( blocker->IsType( jkxNPC::Type ) && static_cast<jkxNPC *>( blocker )->move.obstacle.GetEntity( ) == this ) {
			return true;
		}
	}
	TurnToward( point );
	// A failed bypass retries the graph only if this was a direct step.
	// Already on a macro route, Raven keeps the chosen direction.
	if ( !macro ) {
		if ( !FlightWaypointJK3MP( *this, target, step, path ) ) {
			TurnToward( goal );
			return false;
		}
		direction = step - origin;
		direction.Normalize( );
	}
	return true;
}

bool jkxNPC::MoveDirectionJK3MP( const idVec3 &destination, idEntity *goal, idVec3 &seek ) {
	jediBlockedGoalJK3MP			= NULL;
	move.obstacle					= NULL;
	move.fl.blocked					= false;
	move.fl.obstacleInPath = false;
	const idVec3	   origin		= physicsObj.GetOrigin( );
	const idVec3	   intermediate = destination;
	const bool		   alternate	= d_altRoutes.GetBool( );
	jkx::arenaRoute_t &route		= routeJK3MP;
	if ( route.instance != GetInstance( ) ) {
		route		   = jkx::arenaRoute_t( );
		route.instance = GetInstance( );
	}
	const int target = goal ? gameLocal.GetSpawnId( goal ) : -1;
	if ( route.target != target || ( !goal && move.moveDest != routeGoalJK3MP ) ) {
		route.target   = target;
		routeGoalJK3MP = move.moveDest;
		route.to	   = -1;
		route.toUntil  = 0;
	}
	if ( alternate && route.checkFailed && route.checkFailed < gameLocal.time ) {
		route.checkFailed = 0;
		for ( int &failed : route.failed ) {
			if ( !failed ) {
				continue;
			}
			// A failed node only remembers a body blockage. Release it if a
			// wall now intervenes or if the body moved away.
			idVec3	feet;
			trace_t trace;
			if ( !jkx::SearchPositionJK3MP( *this, failed - 1, feet ) ||
				 !jkx::ClearRouteStep( *this, origin, feet, false ) ||
				 jkx::TraceAhead( *this, trace, feet, CONTENTS_BODY, false ) >= 1 ) {
				failed = 0;
			} else if ( !route.checkFailed ) {
				route.checkFailed = gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 1001 );
			}
		}
	}

	// NPC_GetMoveDirectionAltRoute tests the actual goal first. An AAS
	// intermediate point must not turn a macro route into a direct move.
	seek				= move.moveDest;
	idEntity *blocker	= NULL;
	bool	  routed =
		( jediMacroJK3MP && goal && goal == GetEnemy( ) ) || !jkx::ClearPathToGoalJK3MP( *this, seek, goal, blocker );
	bool	  localStep = false;
	bool	  authored	= false;
	bool	  clear		= false;
	for ( ;; ) {
		if ( routed && !localStep ) {
			route.next						= -1;
			const jkx::routeResult_t result = jkx::FollowRouteJK3MP( *this, move.moveDest, goal, route, seek );
			authored						= result == jkx::routeResult_t::Step;
			if ( !authored ) {
				if ( result == jkx::routeResult_t::Blocked || intermediate == move.moveDest || intermediate == origin ||
					 !jkx::ClearPathToGoalJK3MP( *this, intermediate, NULL, blocker ) ) {
					break;
				}
				seek = intermediate;
			}
		}
		idVec3		  direction = seek - origin;
		const float	  distance	= Min( direction.Normalize( ), 128.0f );
		trace_t		  trace;
		const float	  fraction = jkx::TraceAhead( *this, trace, origin + direction * distance, CONTENTS_BODY, true );
		const idVec3 &maxs	   = physicsObj.GetBounds( )[ 1 ];
		if ( jkx::CheckAhead( fraction, direction.z * distance, distance, Max( maxs.x, maxs.y ), false, false ) ) {
			blockedMovesJK3MP = 0;
			clear			  = true;
			break;
		}
		blocker = gameLocal.GetTraceEntity( trace );
		if ( !blocker ) {
			break;
		}
		if ( blocker == goal ) {
			clear = true;
			break;
		}
		const bool exhausted = blockedMovesJK3MP > jkx::BlockedLimit( routed, alternate );
		// CheckObstacleAvoidance can run more often than an NPC command.
		if ( gameLocal.time >= blockedCheckJK3MP && ( !exhausted || d_patched.GetBool( ) ) ) {
			blockedCheckJK3MP = gameLocal.time + jkx::NPC_BEGIN_MS;
			++blockedMovesJK3MP;
		}
		const bool occupied =
			goal && distance <= 64 && !blocker->IsType( idItem::Type ) &&
			blocker->GetPhysics( )->GetAbsBounds( ).Expand( 12 ).ContainsPoint( jkx::ArenaSenseOrigin( *goal ) );
		if ( !exhausted && !occupied &&
			 jkx::Bypass( *this, *blocker, jkx::ArenaSenseOrigin( *blocker ), direction, sidestepHoldJK3MP,
						  sidestepRightJK3MP, seek ) ) {
			clear = true;
			break;
		}
		if ( !routed && alternate ) {
			routed = true;
			continue;
		}
		// NAVNEW tries our own clear node once before declaring failure.
		if ( authored && jkx::RetryRouteJK3MP( alternate, route.from, route.next ) &&
			 jkx::SearchPositionJK3MP( *this, route.from, seek ) ) {
			if ( d_patched.GetBool( ) ) {
				jkx::FailRouteEdgeJK3MP( *this, goal, route.from, route.next );
			}
			route.next = route.from;
			localStep  = true;
			continue;
		}
		if ( authored && alternate && route.next == route.from ) {
			route.Fail( gameLocal.time );
		}
		break;
	}
	jediLastMacroJK3MP = routed && goal && goal == GetEnemy( );
	if ( !clear ) {
		if ( goal && ( goal == GetEnemy( ) || goal == GetLeader( ) ) &&
			 ( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER ||
			   !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" ) ) ) {
			jediBlockedGoalJK3MP = goal;
			jediBlockedDestJK3MP = seek + ( jkx::OutcastActorOrigin( *this ) - origin );
		}
		move.obstacle		   = blocker;
		move.fl.obstacleInPath = blocker != NULL;
		move.fl.blocked		   = true;
		seek				   = origin;
		return false;
	}
	if ( authored && route.fromUntil < gameLocal.time ) {
		route.fromUntil = gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 1001 );
		jkx::RememberRouteJK3MP( *this, route );
	}
	return true;
}

namespace jkx {

static bool ArenaAstromech( const char *kind ) {
	return !idStr::Icmp( kind, "r5d2" ) || !idStr::Icmp( kind, "r2d2" );
}

static bool ArenaGroundDroid( const char *kind ) {
	// NPC_RunBehavior sends protocol units through the ordinary default set.
	return ArenaAstromech( kind ) || !idStr::Icmp( kind, "gonk" ) || !idStr::Icmp( kind, "mouse" );
}

static droidOrder_t ArenaDroidOrder( const jkxNPC &actor ) {
	const idDict &args = actor.spawnArgs;
	if ( !ArenaGroundDroid( args.GetString( "npc_class" ) ) ||
		 jkxWeaponFire::Equipped( actor ) == weapon_t::WP_SABER ) {
		return droidOrder_t::Other;
	}
	const char *behavior = args.GetString( "behavior" );
	const bool	ordinary = !*behavior || !idStr::Icmp( behavior, "bs_default" ) ||
						   !idStr::Icmp( behavior, "bs_stand_guard" ) || !idStr::Icmp( behavior, "bs_patrol" );
	return DroidOrderJK3MP( ArenaNPCSide( actor ) == npcTeamMP_t::Neutral, ordinary, args.GetBool( "headOff" ),
							args.GetInt( "roam", "-1" ), gameLocal.time, args.GetBool( "look_for_enemies", "1" ),
							args.GetBool( "mouseBackCommand" ), args.GetBool( "mouseSpinCommand" ) );
}

} // namespace jkx

bool jkxNPC::DirectGaitJK3MP( ) const {
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || !jediCommandJK3MP || health <= 0 ||
		 aifl.scripted || aifl.pain || aifl.action || move.fl.disabled || move.moveType != MOVETYPE_ANIM ||
		 WaitingForOrder( ) ) {
		return false;
	}
	const idEntity *focus = jediFocusJK3MP.GetEntity( );
	return focus && jkx::DirectFocusJK3MP( focus == enemy.ent.GetEntity( ), focus == GetLeader( ),
										   focus == move.goalEntity.GetEntity( ) );
}

bool jkxNPC::MovingLegsJK3MP( ) const {
	return jkx::MovingLegsJK3MP( DirectGaitJK3MP( ), move.fl.moving, jediForwardJK3MP, jediRightJK3MP );
}

void jkxNPC::UpdateGaitJK3MP( idVec3 &delta ) {
	if ( health > 0 &&
		 ( spawnArgs.GetInt( "takingPain" ) >= gameLocal.time || spawnArgs.GetInt( "rageTime" ) >= gameLocal.time ||
		   spawnArgs.GetInt( "dodgeUntil" ) > gameLocal.time ||
		   ( spawnArgs.GetInt( "weaponUntil" ) > gameLocal.time &&
			 jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_ROCKET_LAUNCHER ) ) ) {
		delta.Zero( );
		return;
	}
	if ( health > 0 && !WaitingForOrder( ) && jkx::ArenaGroundDroid( spawnArgs.GetString( "npc_class" ) ) ) {
		const jkx::droidOrder_t order = jkx::ArenaDroidOrder( *this );
		const int				forward =
			jkx::DroidForwardJK3MP( order, move.goalEntity.GetEntity( ) != NULL, spawnArgs.GetInt( "droidForward" ) );
		if ( forward || order == jkx::droidOrder_t::Headless || order == jkx::droidOrder_t::Spin ) {
			delta.Set( spawnArgs.GetFloat( "run_speed", "250" ) * ( forward / 127.0f ) * MS2SEC( gameLocal.GetMSec( ) ),
					   0, 0 );
			return;
		}
	}
	if ( DirectGaitJK3MP( ) ) {
		JediGaitJK3MP( delta );
		return;
	}
	if ( health <= 0 || !move.fl.allowAnimMove || !move.fl.moving || move.moveType != MOVETYPE_ANIM ||
		 ( move.moveCommand != MOVE_TO_ENEMY && move.moveCommand != MOVE_TO_ENTITY &&
		   move.moveCommand != MOVE_TO_POSITION && move.moveCommand != MOVE_TO_POSITION_DIRECT ) ) {
		return;
	}
	if ( HoldCreatureGoalJK3MP( ) ) {
		move.lastMoveTime = gameLocal.time;
		delta.Zero( );
		return;
	}
	// Arena NPC clips have no baked stride. The server translates Raven's
	// movement command into the local delta consumed by GetAnimMoveDelta.
	idVec3 direction = move.seekPos - physicsObj.GetOrigin( );
	direction.z		 = 0;
	if ( move.fl.blocked || !CanMove( ) || direction.Normalize( ) == 0.0f ) {
		delta.Zero( );
		return;
	}
	UpdateMoveIntent( delta );
	if ( jediRetreatJK3MP && ( ( move.moveCommand == MOVE_TO_ENEMY && move.goalEntity == enemy.ent ) ||
							   ( move.moveCommand == MOVE_TO_ENTITY && leader && move.goalEntity == leader ) ) ) {
		// Jedi_Move reverses the chosen route's horizontal movement after navigation.
		delta.x = -delta.x;
		delta.y = -delta.y;
	}
}

// NPC_BSIdle keeps the current goal and requests walking even after a
// patrol. Native steering updates facing without choosing another enemy.
void jkxNPC::IdleJK3MP( ) {
	UpdateGoalJK3MP( );
	move.fl.running = false;
}

void jkxNPC::UpdateGoalJK3MP( ) {
	idEntity *goal = move.goalEntity.GetEntity( );
	if ( activeGoalJK3MP.GetSpawnId( ) && !activeGoalJK3MP.GetEntity( ) ) {
		// Freed goals pop exactly once. Never follow a recycled entity slot.
		activeGoalJK3MP = jkx::ClearGoal( *this );
		if ( activeGoalJK3MP ) {
			MoveToEntity( activeGoalJK3MP.GetEntity( ) );
		} else if ( !goal && move.moveCommand == MOVE_TO_ENTITY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return;
	}
	if ( goal && goal != activeGoalJK3MP.GetEntity( ) ) {
		activeGoalJK3MP = goal;
		spawnArgs.SetInt( "goalTime", gameLocal.time );
		blockedMovesJK3MP = 0;
	}
	if ( goal && move.moveCommand == MOVE_TO_ENTITY && ReachedGoal( *goal ) ) {
		StopMove( MOVE_STATUS_DONE );
		activeGoalJK3MP = jkx::ClearGoal( *this );
		if ( activeGoalJK3MP ) {
			MoveToEntity( activeGoalJK3MP.GetEntity( ) );
		}
		return;
	}

	// Wampa_Move and Rancor_Move assign the enemy directly. NPC_SetGoal
	// deliberately rejects clients and isn't the combat movement path.
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( WaitingForOrder( ) || !jkx::ArenaBeast( kind ) || aifl.scripted || aifl.action || aifl.pain || !CanMove( ) ||
		 !spawnArgs.GetBool( "chaseEnemies", "1" ) || ( goal && move.moveCommand != MOVE_TO_ENEMY ) ) {
		return;
	}
	idEntity  *target = GetEnemy( );
	const bool rancor = !idStr::Icmp( kind, "rancor" );
	if ( target && target->health > 0 ) {
		const idVec3 delta = jkx::ArenaSenseOrigin( *target ) - jkx::OutcastActorOrigin( *this );
		if ( jkx::AdvanceCreatureJK3MP( rancor, physicsObj.GetBounds( )[ 1 ].x, delta.LengthSqr( ) ) ) {
			if ( !MoveToEnemy( ) && rancor ) {
				lookForNewEnemyJK3MP = 0;
			}
			return;
		}
	}
	if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
		activeGoalJK3MP = jkx::ClearGoal( *this );
	}
}
