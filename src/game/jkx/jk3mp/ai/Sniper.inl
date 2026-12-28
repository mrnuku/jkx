// Copyright (C) 2026 JKX
#include "Sniper.h"
#include "../../ai/Marksman.h"

namespace jkx {

// The Q4 movement axis is yaw-only. The ordinary NPC_UpdateAngles
// consumer also needs the specialist's pitch until the next decision.
static bool SpecialistWatchPointJK3MP( jkxNPC &self, idVec3 &point ) {
	if ( self.health <= 0 || self.aifl.scripted ||
		 !idStr::Icmp( self.spawnArgs.GetString( "behavior" ), "bs_cinematic" ) ||
		 self.spawnArgs.GetInt( "specialistAimUntil" ) <= gameLocal.time ) {
		return false;
	}
	point = self.spawnArgs.GetVector( "specialistAim" );
	return true;
}

static bool SpecialistSightJK3MP( jkxNPC &self, idEntity &target, const idVec3 &from ) {
	return ClearSightJK3MP( self, target, from, ArenaSenseOrigin( target ), 3 ) ||
		   ( target.IsType( idActor::Type ) &&
			 ClearSightJK3MP( self, target, from, jk2::ActorHeadSpot( static_cast<idActor &>( target ) ), 3 ) );
}

} // namespace jkx

bool jkxNPC::SpecialistPointJK3MP( idEntity &target ) {
	const bool	 nearest  = spawnArgs.GetBool( "cover_nearest" );
	const int	 waypoint = nearest ? jkx::SearchNodeJK3MP( *this ) : -1;
	const bool	 thermal  = jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_THERMAL;
	const idVec3 origin	  = jkx::OutcastActorOrigin( *this );
	const idVec3 spot	  = jkx::ArenaSenseOrigin( target );
	const float	 range	  = spawnArgs.GetFloat( "vis_range", "1024" );
	// The MP collector preserves entity order. Only CP_NEAREST compares
	// route costs, and it suppresses the horizontal fallback altogether.
	for ( int pass = 0; pass < ( nearest ? 1 : 2 ); ++pass ) {
		idEntity *best = NULL;
		idVec3	  goal;
		int		  bestCost = jk2::InfiniteWaypointCost;
		int		  bestArea = 0;
		for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
			if ( point->GetInstance( ) != GetInstance( ) || !point->spawnArgs.GetBool( "combat_point" ) ||
				 ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
				continue;
			}
			const idVec3 at	   = point->GetPhysics( )->GetOrigin( );
			const idVec3 delta = at - spot;
			if ( !jkx::SpecialistCollectJK3MP( thermal, pass != 0, ( at - origin ).LengthSqr( ), delta.LengthSqr( ),
											   delta.ToVec2( ).LengthSqr( ), range ) ||
				 !jkx::SpecialistSightJK3MP( *this, target, at ) ) {
				continue;
			}
			int	   cost;
			int	   area;
			idVec3 destination;
			if ( !RouteToFreePoint( *point, destination, area, cost ) ) {
				continue;
			}
			const int  node	  = point->spawnArgs.GetInt( "combat_waypoint", "-1" );
			const bool ranked = waypoint >= 0 && node >= 0;
			if ( ranked ) {
				cost = jkx::CombatRouteCostJK3MP( *this, waypoint, node );
				if ( cost >= bestCost ) {
					continue;
				}
				bestCost = cost;
			}
			best	 = point;
			goal	 = destination;
			bestArea = area;
			if ( !ranked ) {
				break;
			}
		}
		if ( best && StartMove( MOVE_TO_POSITION, goal, bestArea, best, NULL, 8 ) ) {
			if ( jkx::ReserveCombatPoint( *this, *best, &target ) ) {
				spawnArgs.Delete( "cp_arrived" );
				return true;
			}
			StopMove( MOVE_STATUS_DONE );
		}
	}
	return false;
}

void jkxNPC::SpecialistPatrolJK3MP( bool sniper ) {
	const int now = gameLocal.time;
	if ( sniper ) {
		spawnArgs.SetInt( "count", 0 );
	}
	if ( spawnArgs.GetInt( "mind_trick_until" ) < now ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && InfantryPatrolJK3MP( ) ) {
			return;
		}
		if ( !spawnArgs.GetBool( "ignore_alerts" ) ) {
			const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::SUSPICIOUS );
			if ( DangerJK3MP( event ) ) {
				return;
			}
			if ( event && event->id != spawnArgs.GetInt( "lastAlertID", "-1" ) ) {
				spawnArgs.SetInt( "lastAlertID", event->id );
				if ( event->level == jkx::alertLevel_t::DISCOVERED ) {
					// LOOK controls the initial stealth scan, not an ally's report.
					idEntityPtr<idEntity> owner;
					owner.SetSpawnId( event->ownerSpawnId );
					idEntity *target = owner.GetEntity( );
					if ( target && target->IsType( idActor::Type ) && target->health >= 0 &&
						 jkx::ArenaNPCSide( *target ) == jkx::ArenaNPCSide( *this, true ) && SetEnemy( target ) ) {
						const int scale = jkx::SpecialistDelayScale( sniper, spawnArgs.GetInt( "aim", "3" ) );
						spawnArgs.SetInt( "attackDelay", now + DecisionDelay( scale * 100, scale * 500 ) );
					}
				} else {
					int delay = DecisionDelay( 500, 1000 );
					if ( event->level == jkx::alertLevel_t::SUSPICIOUS ) {
						delay += DecisionDelay( 500, 2500 );
					}
					spawnArgs.SetVector( "investigateGoal", event->position );
					spawnArgs.SetInt( "specialistLookUntil", now + delay );
				}
			}
			if ( spawnArgs.GetInt( "specialistLookUntil" ) > now ) {
				const idVec3 look = spawnArgs.GetVector( "investigateGoal" );
				spawnArgs.SetVector( "specialistAim", look );
				spawnArgs.SetInt( "specialistAimUntil", nextSenseJK3MP );
				TurnToward( look );
				return;
			}
		}
	}
	UpdateGoalJK3MP( );
	if ( move.goalEntity ) {
		move.fl.running = false;
	}
}

namespace jkx {

static bool SniperTraceJK3MP( jkxNPC &self, idEntity &target, const idVec3 &muzzle, const idVec3 &end ) {
	trace_t trace;
	gameLocal.TracePoint( &self, trace, muzzle, end, MASK_SHOT_BOUNDINGBOX, &self );
	idEntity  *hit	   = trace.fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
	const bool hostile = hit && hit->IsType( idActor::Type ) && ArenaNPCSide( *hit ) == ArenaNPCSide( self, true );
	return hit &&
		   SpecialistShot( hit == &target, hostile, GlassBrushJK3MP( *hit ), hit->fl.takedamage, hit->health, true );
}

static void SniperHistoryJK3MP( idDict &args, idEntity &target ) {
	// The source shifts 2400 ms of samples in 100 ms steps. A circular
	// index gives the same history without rewriting 24 dictionary keys.
	const int index = ( args.GetInt( "lagIndex", "-1" ) + 1 ) % 24;
	idVec3	  head	= target.IsType( idActor::Type ) ? jk2::ActorHeadSpot( static_cast<idActor &>( target ) )
													 : ArenaSenseOrigin( target );
	head.z -= jk2::RandomFloat( gameLocal.random, 2, 16 );
	args.SetInt( "lagIndex", index );
	args.SetVector( va( "enemyLaggedPos%d", index ), head );
}

static idVec3 SniperFaceJK3MP( jkxNPC &self, idEntity &target, const idVec3 &muzzle, float distanceSq, int aim,
							   bool ready, bool visible, const idVec3 &fallback ) {
	idDict		   &args   = self.spawnArgs;
	idVec3			point  = ArenaSenseOrigin( target );
	const idBounds &bounds = target.GetPhysics( )->GetBounds( );
	const float		top	   = bounds[ 1 ].z - bounds[ 0 ].z - 24;
	if ( distanceSq <= 256 * 256 || aim >= 5 ) {
		point.z += jk2::RandomFloat( gameLocal.random, 0, top );
		return point;
	}
	const int count = args.GetInt( "count" );
	if ( !SniperMiss( aim, count, distanceSq ) ) {
		const int lag = SniperLagSteps( aim, g_npcspskill.GetInteger( ) );
		return args.GetVector( va( "enemyLaggedPos%d", ( args.GetInt( "lagIndex" ) + 24 - lag ) % 24 ) );
	}
	if ( !ready ) {
		return visible ? point : fallback;
	}
	// The miss is cumulative. Raven leaves aimError set once a lateral
	// offset is attempted, and counts one shot even after ten failed tries.
	const idMat3 axis	 = ( point - muzzle ).ToAngles( ).ToMat3( );
	bool		 lateral = false;
	for ( int i = 0; i < 10; ++i ) {
		if ( !jk2::RandomInteger( gameLocal.random, 2 ) ) {
			lateral			   = true;
			const float extent = jk2::RandomInteger( gameLocal.random, 2 ) ? -24.0f : top;
			point -= axis[ 1 ] * extent * jk2::RandomFloat( gameLocal.random, 1.5f, 4.0f );
		}
		if ( !lateral || !jk2::RandomInteger( gameLocal.random, 2 ) ) {
			const float extent = jk2::RandomInteger( gameLocal.random, 2 ) ? -24.0f : top;
			point += axis[ 2 ] * extent * jk2::RandomFloat( gameLocal.random, 1.5f, 4.0f );
		}
		if ( !SniperTraceJK3MP( self, target, muzzle, point ) ) {
			break;
		}
	}
	args.SetInt( "count", count + 1 );
	return point;
}

} // namespace jkx

void jkxNPC::SniperBehaviorJK3MP( ) {
	if ( !GetEnemy( ) ) {
		SpecialistPatrolJK3MP( true );
		return;
	}
	const int now = gameLocal.time;
	if ( painTime > now ) {
		return;
	}
	if ( !CheckEnemyJK3MP( false ) ) {
		ClearEnemy( false );
		SpecialistPatrolJK3MP( true );
		return;
	}
	if ( jkx::TimerDone( spawnArgs, "flee", now ) &&
		 DangerJK3MP( jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DANGER, false ) ) ) {
		return;
	}
	idEntity *target = GetEnemy( );
	if ( !target ) {
		SpecialistPatrolJK3MP( true );
		return;
	}
	const idVec3		origin	   = jkx::OutcastActorOrigin( *this );
	const idVec3		spot	   = jkx::ArenaSenseOrigin( *target );
	const float			distanceSq = ( spot - origin ).LengthSqr( );
	const bool			alternate  = spawnArgs.GetBool( "alt_fire" );
	const jkx::weapon_t weapon	   = jkxWeaponFire::Equipped( *this );
	if ( weapon == jkx::weapon_t::WP_DISRUPTOR ) {
		bool direct = false;
		if ( alternate && distanceSq < 128 * 128 ) {
			// Test the opponent's route to the shooter with its own hull.
			const idPhysics *other = target->GetPhysics( );
			trace_t			 trace;
			gameLocal.TraceBounds( this, trace, other->GetOrigin( ), origin + other->GetOrigin( ) - spot,
								   other->GetBounds( ), other->GetClipMask( ), target );
			direct = trace.fraction > 0 && ( trace.fraction == 1 || trace.c.entityNum == entityNumber );
		}
		const int mode = jkx::SniperModeJK3MP( alternate, distanceSq, direct );
		if ( mode ) {
			// NPC_ChangeWeapon is empty in codemp. Do not clear queued shots.
			spawnArgs.SetBool( "alt_fire", mode > 0 );
			return;
		}
	}

	jkx::SniperHistoryJK3MP( spawnArgs, *target );
	const idVec3 eyes	 = jk2::ActorHeadSpot( *this );
	const idMat3 facing	 = idAngles( lookAng.pitch, move.current_yaw, 0 ).ToMat3( );
	const idVec3 muzzle	 = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, facing );
	const bool	 visible = jkx::SpecialistSightJK3MP( *this, *target, eyes );
	bool		 clear	 = false;
	if ( visible ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		spawnArgs.SetVector( "enemyLastSeenLocation", spot );
		// Check the current aim before selecting the next sample or a miss.
		clear = distanceSq < Square( RangedWeaponDistance( ) ) &&
				jkx::SniperTraceJK3MP( *this, *target, muzzle, muzzle + facing[ 0 ] * 8192 );
	}
	const int  seen	 = spawnArgs.GetInt( "enemyLastSeenTime" );
	const bool chase = spawnArgs.GetBool( "chaseEnemies", "1" );
	if ( !clear &&
		 jkx::SpecialistRelocate( chase, move.goalEntity && move.goalEntity != target,
								  !jkx::TimerDone( spawnArgs, "duck", now ),
								  !jkx::TimerDone( spawnArgs, "roamTime", now ), now - seen ) &&
		 SpecialistPointJK3MP( *target ) ) {
		spawnArgs.Delete( "duck" );
		spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 1000, 3000 ) );
	}

	bool face	= visible;
	using State = jk2::squadState_t;
	if ( !chase && move.goalEntity == target ) {
		StopMove( MOVE_STATUS_DONE );
	} else {
		if ( chase && spawnArgs.GetInt( "squadState" ) == int( State::RETREAT ) ) {
			if ( jkx::TimerDone( spawnArgs, "flee", now ) ) {
				jkx::OrderJK3MP( *this, State::IDLE );
			} else {
				face = false;
			}
		}
		SpecialistArrivalJK3MP( visible, distanceSq, true );
	}
	const State state = static_cast<State>( spawnArgs.GetInt( "squadState" ) );
	const bool	runner =
		jkx::InfantryRunnerJK3MP( state == State::SCOUT, state == State::RETREAT, state == State::TRANSITION );
	const int aim	= spawnArgs.GetInt( "aim", "3" );
	idVec3	  point = spot;
	bool	  shoot = clear;
	if ( jkx::SniperFollowShotJK3MP( clear, runner, physicsObj.GetLinearVelocity( ) == vec3_origin ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 2 ) && jkx::SniperSuppress( aim, now, seen ) ) {
			point = spawnArgs.GetVector( "enemyLastSeenLocation" );
			shoot = point != vec3_origin;
		} else if ( jkx::SniperResetJK3MP( now, seen ) ) {
			spawnArgs.SetInt( "count", 0 );
		}
	}

	bool moving = move.fl.moving && move.goalEntity;
	if ( moving && move.startTime < now ) {
		const bool collision = physicsObj.GetMoveResult( ) == MM_BLOCKED;
		idEntity  *blocker	 = collision ? physicsObj.GetSlideMoveEntity( ) : move.obstacle.GetEntity( );
		if ( ( collision && blocker == target ) || move.fl.blocked || move.fl.goalUnreachable ) {
			if ( blocker == target || !chase || move.goalEntity != target || !SpecialistPointJK3MP( *target ) ) {
				jkx::FailCombatPoint( *this );
				StopMove( MOVE_STATUS_DONE );
			}
			moving = false;
		}
	}
	if ( moving ) {
		spawnArgs.Delete( "duck" );
	}
	const bool duck = jkx::SpecialistCrouch( true, moving, !jkx::TimerDone( spawnArgs, "duck", now ),
											 !jkx::TimerDone( spawnArgs, "watch", now ) );
	if ( duck != spawnArgs.GetBool( "infantryDuck" ) ) {
		SetCombatPointCrouch( duck );
		spawnArgs.SetBool( "infantryDuck", duck );
	}
	const bool ready = jkx::TimerDone( spawnArgs, "attackDelay", now );
	const bool due	 = now >= spawnArgs.GetInt( "shotTime" );
	if ( face ) {
		point = jkx::SniperFaceJK3MP( *this, *target, muzzle, distanceSq, aim, shoot && ready && due, visible, point );
	} else if ( moving ) {
		TurnToward( move.moveDest );
		return;
	}
	if ( face || shoot ) {
		const idVec3 look = eyes + ( point - muzzle );
		spawnArgs.SetVector( "specialistAim", look );
		spawnArgs.SetInt( "specialistAimUntil", nextSenseJK3MP );
		TurnToward( look );
	}
	if ( !shoot || !ready || spawnArgs.GetBool( "dontFire" ) || jkx::ProtectedTargetJK3MP( *this, *target ) ) {
		return;
	}
	if ( due && now >= spawnArgs.GetInt( "weaponUntil" ) ) {
		jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
		CheckAttackScript( );
		if ( GetEnemy( ) != target || health <= 0 || target->health <= 0 ||
			 weapon != jkxWeaponFire::Equipped( *this ) ) {
			return;
		}
		ShootInfantryJK3MP( weapon, alternate, false, eyes, muzzle, point );
	}
	// The hide roll is outside the attack-button check. Even a queued
	// shot can start a fresh watch interval when attackDelay runs out.
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( !( flags & 2 ) && jkx::SniperHideJK3MP( flags, jk2::RandomInteger( gameLocal.random, 2 ) ) ) {
		const int duration = DecisionDelay( 2000, 5000 );
		spawnArgs.SetInt( "duck", now + duration );
		spawnArgs.SetInt( "watch", now + 500 );
		spawnArgs.SetInt( "attackDelay", now + duration + DecisionDelay( 500, 2000 ) );
	} else {
		spawnArgs.SetInt( "attackDelay", spawnArgs.GetInt( "shotTime" ) );
	}
}
