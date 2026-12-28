// Copyright (C) 2026 JKX
#include "Grenadier.h"
#include "../../ai/Marksman.h"

// Grenadier_CheckMoveState and Sniper_CheckMoveState differ only in the
// attack delay once a non-enemy goal has been reached. The local proposed
// squad change in the release was never committed except on retreat.
bool jkxNPC::SpecialistArrivalJK3MP( bool visible, float distanceSq, bool sniper ) {
	const int now		  = gameLocal.time;
	const int pointId	  = spawnArgs.GetInt( "cp_point" );
	idVec3	  destination = move.moveDest;
	idEntity *target	  = GetEnemy( );
	idEntity *point		  = NULL;
	if ( pointId ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( pointId );
		point = ref.GetEntity( );
		if ( !point || point->GetInstance( ) != GetInstance( ) || !jkx::OwnsCombatPoint( *this, *point ) || !target ||
			 spawnArgs.GetInt( "cp_enemy" ) != gameLocal.GetSpawnId( target ) ) {
			ReleaseCombatPoint( );
			if ( move.goalEntity.GetSpawnId( ) == pointId ) {
				StopMove( MOVE_STATUS_DONE );
			}
			return false;
		}
		if ( spawnArgs.GetBool( "cp_arrived" ) ) {
			return false;
		}
		if ( !CombatPointDestination( *point, destination ) ) {
			jkx::FailCombatPoint( *this );
			StopMove( MOVE_STATUS_DONE );
			return false;
		}
	} else if ( !move.goalEntity || move.goalEntity.GetEntity( ) == target || move.moveCommand == MOVE_TO_ENEMY ) {
		return false;
	}
	const jk2::squadState_t order = static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	if ( !jkx::SpecialistReachedJK3MP( ReachedPos( destination, MOVE_TO_POSITION, 16 ),
									   order == jk2::squadState_t::SCOUT, visible, distanceSq ) ) {
		spawnArgs.SetInt( "roamTime", now + DecisionDelay( 4000, 8000 ) );
		// Native StopMove clears the move command. A reserved point is still
		// the goal after a clear throw briefly stops pursuit.
		if ( point && move.goalEntity.GetSpawnId( ) != pointId ) {
			const int area = aas ? PointReachableAreaNum( destination ) : 0;
			if ( !( aas ? area != 0 : jkx::SquadRouteJK3MP( *this, destination, point ) ) ||
				 !StartMove( MOVE_TO_POSITION, destination, area, point, NULL, 8 ) ) {
				jkx::FailCombatPoint( *this );
			}
		}
		return false;
	}
	if ( point ) {
		spawnArgs.SetBool( "cp_arrived", true );
	}
	if ( order == jk2::squadState_t::RETREAT ) {
		spawnArgs.SetInt( "duck", now + jkx::SpecialistHide( true, spawnArgs.GetInt( "max_health" ), health ) );
		spawnArgs.SetInt( "hideTime", now + DecisionDelay( 3000, 7000 ) );
		spawnArgs.Delete( "flee" );
		jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
	} else if ( order == jk2::squadState_t::TRANSITION ) {
		spawnArgs.SetInt( "hideTime", now + DecisionDelay( 2000, 4000 ) );
	}
	StopMove( MOVE_STATUS_DONE );
	const int scale = jkx::SpecialistDelayScale( sniper, spawnArgs.GetInt( "aim", "3" ) );
	spawnArgs.SetInt( "attackDelay", now + DecisionDelay( scale * 50, scale * 100 ) );
	spawnArgs.SetInt( "roamTime", now + DecisionDelay( 1000, 4000 ) );
	return true;
}

bool jkxNPC::GrenadierMoveJK3MP( idEntity &target, bool visible, bool clear, float distanceSq, bool thermal,
								 bool &faceEnemy ) {
	const int  now	 = gameLocal.time;
	const bool chase = spawnArgs.GetBool( "chaseEnemies", "1" );
	if ( chase && spawnArgs.GetInt( "squadState" ) == int( jk2::squadState_t::RETREAT ) ) {
		if ( jkx::TimerDone( spawnArgs, "flee", now ) ) {
			jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
		} else {
			faceEnemy = false;
		}
	}
	if ( SpecialistArrivalJK3MP( visible, distanceSq, false ) ) {
		return false;
	}
	const float widths = physicsObj.GetBounds( )[ 1 ].x + target.GetPhysics( )->GetBounds( )[ 1 ].x;
	const bool	pursue =
		!move.goalEntity || move.moveCommand == MOVE_TO_ENEMY || move.goalEntity.GetEntity( ) == &target;
	if ( ( clear && ( thermal || jkx::GrenadierStop( distanceSq, widths ) ) ) || ( pursue && !chase ) ) {
		if ( move.fl.moving ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return false;
	}
	const bool collision = physicsObj.GetMoveResult( ) == MM_BLOCKED && move.fl.moving && move.startTime < now;
	idEntity  *blocker	 = collision ? physicsObj.GetSlideMoveEntity( ) : move.obstacle.GetEntity( );
	if ( ( collision || move.fl.blocked ) && blocker == &target ) {
		jkx::FailCombatPoint( *this );
		StopMove( MOVE_STATUS_DONE );
		return false;
	}
	if ( !move.fl.blocked && ( pursue ? MoveToEnemy( ) : move.fl.moving ) ) {
		return move.fl.moving;
	}
	if ( thermal && pursue && SpecialistPointJK3MP( target ) ) {
		return false;
	}
	jkx::FailCombatPoint( *this );
	StopMove( MOVE_STATUS_DONE );
	return false;
}

bool jkxNPC::GrenadierBehaviorJK3MP( ) {
	const int  now	  = gameLocal.time;
	const bool forced = spawnArgs.GetBool( "force_fire" );
	idEntity  *target = GetEnemy( );
	if ( forced ) {
		FireGrenadierJK3MP( target );
	}
	if ( target && painTime > now ) {
		return true;
	}
	if ( target && !CheckEnemyJK3MP( false ) ) {
		ClearEnemy( target->health <= 0 );
	}
	target = GetEnemy( );
	if ( !target ) {
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		SpecialistPatrolJK3MP( false );
		return true;
	}
	if ( jkx::TimerDone( spawnArgs, "flee", now ) &&
		 DangerJK3MP( jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DANGER, false ) ) ) {
		return true;
	}
	const jkx::weapon_t weapon	   = jkxWeaponFire::Equipped( *this );
	const bool			thermal	   = weapon == jkx::weapon_t::WP_THERMAL;
	const idVec3		spot	   = jkx::ArenaSenseOrigin( *target );
	const idVec3		origin	   = jkx::OutcastActorOrigin( *this );
	const idVec3		delta	   = spot - origin;
	const float			distanceSq = delta.LengthSqr( );
	const int			sabers	   = target->spawnArgs.GetInt( "mp_sabers" );
	const int			style	   = jkx::SaberPairStyleJK3MP( sabers & 15, ( sabers >> 4 ) & 15 );
	if ( jkx::GrenadierApproachJK3MP( thermal, distanceSq, jkx::HasActiveSaber( *target ),
									  target->spawnArgs.GetInt( "saberHolstered" ), style ) ) {
		// NPC_ChangeWeapon is empty on the Academy server. The close-range
		// check still re-enables pursuit if the opponent's hull can pass.
		idPhysics	*body  = target->GetPhysics( );
		const idVec3 start = origin + body->GetOrigin( ) - spot;
		trace_t		 path;
		gameLocal.TraceBounds( this, path, start, body->GetOrigin( ), body->GetBounds( ), body->GetClipMask( ), this );
		if ( path.fraction > 0 && ( path.fraction == 1 || path.c.entityNum == target->entityNumber ) ) {
			spawnArgs.SetBool( "chaseEnemies", true );
		}
	}
	const idVec3 eyes	 = jk2::ActorHeadSpot( *this );
	const bool	 visible = jkx::SpecialistSightJK3MP( *this, *target, eyes );
	bool		 clear	 = false;
	if ( visible ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		const idAngles facing  = viewAxis[ 0 ].ToAngles( );
		const idAngles towards = delta.ToAngles( );
		if ( jkx::GrenadierCone( !thermal, idMath::Fabs( idMath::AngleDelta( facing.yaw, towards.yaw ) ),
								 idMath::Fabs( idMath::AngleDelta( facing.pitch, towards.pitch ) ) ) ) {
			const bool inRange = jkx::GrenadierRangeJK3MP( thermal, distanceSq, delta.ToVec2( ).LengthSqr( ) );
			if ( !thermal ) {
				clear = inRange;
				if ( clear ) {
					spawnArgs.SetVector( "enemyLastSeenLocation", spot );
				}
			} else {
				// NPC_ShotEntity shortens the raised hand under a low ceiling.
				const idVec3 reach = idAngles( 0, facing.yaw, 0 ).ToForward( ) * 8 + idVec3( 0, 0, 24 );
				trace_t		 hand;
				gameLocal.TracePoint( this, hand, eyes, eyes + reach, MASK_SHOT_BOUNDINGBOX, this );
				trace_t trace;
				jkx::ShotEntityJK3MP( *this, trace, hand.endpos, *target, weapon );
				idEntity  *hit	   = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
										 ? gameLocal.entities[ trace.c.entityNum ]
										 : NULL;
				const bool hostile = hit && hit->IsType( idActor::Type ) &&
									 jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this, true );
				if ( jkx::SpecialistShot( hit == target, hostile, false, false, 0, false ) ) {
					spawnArgs.SetVector( "enemyLastSeenLocation", spot );
					clear = inRange;
					jkx::InfantryAimJK3MP( spawnArgs, clear ? 2 : 1, now, g_npcspskill.GetInteger( ) );
				}
			}
		}
	} else {
		jkx::InfantryAimJK3MP( spawnArgs, -1, now, g_npcspskill.GetInteger( ) );
	}
	bool	   faceEnemy = visible;
	const bool moving	 = GrenadierMoveJK3MP( *target, visible, clear, distanceSq, thermal, faceEnemy );
	if ( moving ) {
		spawnArgs.Delete( "duck" );
	}
	const bool crouch = jkx::SpecialistCrouch( false, moving, !jkx::TimerDone( spawnArgs, "duck", now ), false );
	if ( crouch != spawnArgs.GetBool( "infantryDuck" ) ) {
		SetCombatPointCrouch( crouch );
		spawnArgs.SetBool( "infantryDuck", crouch );
	}
	if ( faceEnemy ) {
		TurnToward( spot );
	} else if ( moving ) {
		TurnToward( move.moveDest );
	}
	if ( jkx::GrenadierFireJK3MP( clear, moving, faceEnemy, spawnArgs.GetBool( "dontFire" ), forced,
								  jkx::TimerDone( spawnArgs, "attackDelay", now ) ) ) {
		FireGrenadierJK3MP( target );
		spawnArgs.SetInt( "attackDelay", spawnArgs.GetInt( "shotTime" ) );
	}
	return true;
}
