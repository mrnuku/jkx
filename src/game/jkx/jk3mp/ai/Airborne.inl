#include "Airborne.h"
#include "../../ai/ProbeCombat.h"
#include "../../ai/Motor.inl"

namespace jkx {

static void ProbePoseJK3MP( jkxNPC &actor, bool pain ) {
	idAnimator &animator = *actor.GetAnimator( );
	const int	clip	 = animator.GetAnim( pain ? "BOTH_PAIN1" : "BOTH_RUN1" );
	if ( !clip ) {
		return;
	}
	const idAnimBlend *current = animator.CurrentAnim( ANIMCHANNEL_ALL );
	if ( pain ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	} else if ( current->AnimNum( ) != clip && ( current->GetEndTime( ) <= gameLocal.time ||
												 current->AnimNum( ) != animator.GetAnim( "BOTH_PAIN1" ) ) ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
}

static void ProbeTalkJK3MP( jkxNPC &actor, bool engaged ) {
	idDict	 &args = actor.spawnArgs;
	const int now  = gameLocal.time;
	// ImperialProbe_Attack keeps patrolNoise due until the anger cry
	// expires. Neither a sample nor a new interval is drawn while blocked.
	if ( !ProbeChatterDue( engaged, TimerDone( args, "patrolNoise", now ), TimerDone( args, "angerNoise", now ) ) ) {
		return;
	}
	actor.StartSound( va( "snd_talk%d", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ), SND_CHANNEL_ANY, 0, true,
					  NULL );
	args.SetInt( "patrolNoise",
				 now + ( engaged ? 4000 : 2000 ) + jk2::RandomInteger( gameLocal.random, engaged ? 6001 : 2001 ) );
}

static void AirborneHeightJK3MP( jkxNPC &actor, idEntity *goal, idEntity *target, bool remote ) {
	idVec3 velocity = actor.GetPhysics( )->GetLinearVelocity( );
	velocity.x		= ProbeDecay( velocity.x );
	velocity.y		= ProbeDecay( velocity.y );
	const float z	= actor.GetPhysics( )->GetOrigin( ).z;
	if ( remote ) {
		// Remote_MaintainHeight damps the old vertical velocity even on
		// the tick that chooses a fresh height above an enemy.
		velocity.z = ProbeGoalDecay( velocity.z, 0 );
		if ( target && TimerDone( actor.spawnArgs, "heightChange", gameLocal.time ) ) {
			actor.spawnArgs.SetInt( "heightChange",
									gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			const idVec3 spot		= ArenaSenseOrigin( *target );
			const int	 limit		= Max( 0, int( target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - spot.z ) + 8 );
			const float	 difference = spot.z + jk2::RandomInteger( gameLocal.random, limit + 1 ) - z;
			if ( idMath::Fabs( difference ) > 2 ) {
				velocity.z = RemoteHeight( velocity.z, difference, true );
				actor.StartSound( "snd_remote_hiss", SND_CHANNEL_ANY, 0, true, NULL );
			}
		} else if ( !target && goal ) {
			velocity.z = RemoteHeight( velocity.z, ArenaSenseOrigin( *goal ).z - z, false );
		}
	} else if ( target ) {
		velocity.z = ProbeCombatHeight( velocity.z, ArenaSenseOrigin( *target ).z - z );
	} else {
		velocity.z = goal ? ProbeGoalDecay( velocity.z, ArenaSenseOrigin( *goal ).z - z ) : ProbeDecay( velocity.z );
	}
	actor.GetPhysics( )->SetLinearVelocity( velocity );
}

} // namespace jkx

void jkxNPC::AirbornePainJK3MP( idEntity *attacker, bool remote, int damage, bool pulse ) {
	if ( gameLocal.isClient || health <= 0 ) {
		return;
	}
	if ( remote ) {
		// Remote_Pain ignores the ordinary strafe cooldown.
		idVec3 velocity = physicsObj.GetLinearVelocity( );
		jkx::ProbeStrafe( *this, viewAxis[ 1 ], velocity, "standTime", true );
		physicsObj.SetLinearVelocity( velocity );
		return;
	}

	viewAxis		   = idAngles( 0, spawnArgs.GetFloat( "lastPathYaw" ), 0 ).ToMat3( );
	const bool primary = !pulse && painDamageName && !idStr::Icmp( painDamageName, "demp2_damage" );
	if ( health < 30 || primary || pulse ) {
		const idVec3 origin = physicsObj.GetOrigin( );
		trace_t		 floor;
		gameLocal.TracePoint( this, floor, origin, origin - idVec3( 0, 0, 128 ), MASK_SOLID, this );
		if ( !jkx::ProbeDrops( health, primary, pulse, floor.fraction ) ) {
			return;
		}
		if ( ( primary || pulse ) && attacker ) {
			jkx::ProbePoseJK3MP( *this, true );
			idVec3 away = origin - jkx::ArenaSenseOrigin( *attacker );
			away.Normalize( );
			physicsObj.SetLinearVelocity( physicsObj.GetLinearVelocity( ) + away * 550 - idVec3( 0, 0, 127 ) );
		}
		// Codemp leaves the old separate-head and gravity conversion disabled.
		spawnArgs.SetBool( "probe_drop", true );
		spawnArgs.SetInt( "shockedUntil", gameLocal.time + 3000 );
		SendBodyPowerJK3MP( -1 );
		return;
	}
	const float chance =
		jk2::NPCPainChance( jk2::painSource_t::ORDINARY, false, false, false, !GetEnemy( ), 0,
							g_npcspskill.GetInteger( ), health, spawnArgs.GetInt( "max_health" ), damage );
	if ( jk2::RandomFloat( gameLocal.random, 0, 1 ) < chance ) {
		jkx::ProbePoseJK3MP( *this, true );
	}
}

void jkxNPC::AirborneBehaviorJK3MP( bool remote ) {
	const int	 now	= gameLocal.time;
	idEntity	*target = GetEnemy( );
	const bool	 look	= spawnArgs.GetBool( "look_for_enemies", "1" ) && !combat.fl.ignoreEnemies;
	const idVec3 origin = physicsObj.GetOrigin( );
	if ( !remote && jkx::ProbeWaitForDrop( target != NULL, look, spawnArgs.GetBool( "probe_drop" ) ) ) {
		TurnToward( move.ideal_yaw + 25.0f );
		trace_t impact;
		gameLocal.TracePoint( this, impact, origin, origin - idVec3( 0, 0, 32 ), MASK_SOLID, this );
		if ( impact.fraction < 1 ) {
			Damage( gameLocal.world, gameLocal.world, vec3_origin, "damage_probe_impact", 1.0f, INVALID_JOINT );
		}
		return;
	}
	if ( target && remote && jkx::TimerDone( spawnArgs, "spin", now ) ) {
		spawnArgs.SetInt( "spin", now + 250 + jk2::RandomInteger( gameLocal.random, 1251 ) );
		TurnToward( move.ideal_yaw + jk2::RandomInteger( gameLocal.random, 401 ) - 200 );
	}

	idEntityPtr<idEntity> previous;
	idEntity			 *goal = move.goalEntity.GetEntity( );
	if ( !goal && previous.SetSpawnId( spawnArgs.GetInt( "lastGoalEntity" ) ) ) {
		goal = previous.GetEntity( );
	}
	jkx::AirborneHeightJK3MP( *this, goal, target, remote );
	if ( !target ) {
		// Remote_Patrol has no stealth scan. Its opponent comes from
		// an existing assignment or pain, even with LOOK enabled.
		if ( !remote && look ) {
			if ( InfantryPatrolJK3MP( ) ) {
				return;
			}
			if ( GetEnemy( ) ) {
				StartSound( "snd_anger", SND_CHANNEL_ANY, 0, true, NULL );
				spawnArgs.SetInt( "angerNoise", now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
				return;
			}
			jkx::ProbePoseJK3MP( *this, false );
			jkx::ProbeTalkJK3MP( *this, false );
		}
		UpdateGoalJK3MP( );
		if ( move.goalEntity ) {
			move.fl.running = false;
		}
		return;
	}

	if ( !remote ) {
		jkx::ProbeTalkJK3MP( *this, true );
	}
	if ( !CheckEnemyJK3MP( false ) || !GetEnemy( ) ) {
		ClearEnemy( );
		jkx::AirborneHeightJK3MP( *this, goal, NULL, remote );
		UpdateGoalJK3MP( );
		return;
	}
	target = GetEnemy( );
	if ( !remote ) {
		jkx::ProbePoseJK3MP( *this, false );
	}
	const idVec3 eyes = jk2::ActorHeadSpot( *this );
	const idVec3 spot = jkx::ArenaSenseOrigin( *target );
	const bool	 visible =
		jkx::ClearSightJK3MP( *this, *target, eyes, spot, 3 ) ||
		( target->IsType( idActor::Type ) &&
		  jkx::ClearSightJK3MP( *this, *target, eyes, jk2::ActorHeadSpot( *static_cast<idActor *>( target ) ), 3 ) );
	const int				 skill = g_npcspskill.GetInteger( );
	const float				 ideal = remote ? jkx::RemoteIdealSquared( jk2::RandomFloat( gameLocal.random, 0, 1 ) ) : 0;
	const jkx::probeRanged_t ranged = jkx::ProbeRanged( visible, spawnArgs.GetBool( "chaseEnemies", "1" ),
														jkx::TimerDone( spawnArgs, "attackDelay", now ), remote );
	if ( ranged.face ) {
		TurnToward( spot );
	}
	if ( ranged.fire && target->IsType( idActor::Type ) ) {
		jkx::ProbeFire( *this, *static_cast<idActor *>( target ), skill, remote );
	}
	if ( !ranged.hunt ) {
		return;
	}
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	if ( jkx::AirborneStrafe( visible, now, spawnArgs.GetInt( "standTime" ) ) ) {
		// Even a blocked strafe consumes this decision.
		jkx::ProbeStrafe( *this, viewAxis[ 1 ], velocity, "standTime", remote );
		physicsObj.SetLinearVelocity( velocity );
		return;
	}

	const float horizontal = origin.Dist2XY( spot );
	const int	thrust	   = remote								? jkx::RemoteThrust( horizontal, ideal, visible, skill )
							 : jkx::ProbeAdvances( horizontal ) ? 10 + 5 * skill
																: 0;
	if ( !thrust ) {
		return;
	}
	idVec3 direction = spot - origin;
	if ( jkx::AirborneRouteJK3MP( remote, visible, horizontal ) ) {
		// NPC_GetMoveDirection supplies the next step only. Preserve an
		// existing patrol destination while querying the pursuit route.
		const idVec3 destination = move.moveDest;
		move.moveDest			 = target->GetPhysics( )->GetOrigin( );
		idVec3	   next;
		const bool routed = MoveDirectionJK3MP( move.moveDest, target, next );
		move.moveDest	  = destination;
		if ( !routed ) {
			TurnToward( spot );
			return;
		}
		direction = next - origin;
		spawnArgs.SetFloat( "lastPathYaw", direction.ToYaw( ) );
	}
	direction.Normalize( );
	physicsObj.SetLinearVelocity( velocity + direction * thrust );
}

bool jkxNPC::AirborneMoveJK3MP( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	if ( ( idStr::Icmp( kind, "remote" ) && idStr::Icmp( kind, "probe" ) && idStr::Icmp( kind, "seeker" ) &&
		   !IsType( jkxSentry::Type ) && !IsType( jkxInterrogator::Type ) ) ||
		 gameLocal.isClient || health <= 0 || IsHidden( ) || aifl.scripted || !CanMove( ) || legsAnim.Disabled( ) ||
		 move.moveCommand == MOVE_SLIDE_TO_POSITION ) {
		return false;
	}
	const jkx::specialistMP_t role	 = jkx::ArenaSpecialist( *this, ForcedMarch( ) );
	const bool				  remote = role == jkx::specialistMP_t::Remote;
	if ( !remote && role != jkx::specialistMP_t::Sentry && role != jkx::specialistMP_t::Interrogator &&
		 role != jkx::specialistMP_t::Seeker &&
		 ( role != jkx::specialistMP_t::Probe || !jkx::IsProbeOrder( spawnArgs.GetString( "behavior" ) ) ) ) {
		return false;
	}

	idVec3	   velocity = physicsObj.GetLinearVelocity( );
	const bool patrol =
		!GetEnemy( ) && move.fl.moving &&
		( remote || !spawnArgs.GetBool( "probe_drop" ) || spawnArgs.GetBool( "look_for_enemies", "1" ) );
	if ( patrol ) {
		idVec3 seek;
		if ( GetMovePos( seek ) ) {
			CheckObstacleAvoidance( seek, move.seekPos );
		} else {
			move.seekPos = seek;
		}
		if ( !move.fl.blocked && move.fl.moving ) {
			const idVec3 travel = move.seekPos - physicsObj.GetOrigin( );
			const bool	 combatMove =
				jkx::CombatMove( move.idealDirection != MOVEDIR_FORWARD, move.moveCommand == MOVE_TO_ENEMY,
								 move.goalEntity.GetSpawnId( ), spawnArgs.GetInt( "watch_target_id" ) );
			if ( travel.ToVec2( ).LengthSqr( ) > 0 ) {
				spawnArgs.SetFloat( "lastPathYaw", travel.ToYaw( ) );
				if ( !combatMove ) {
					TurnToward( move.seekPos );
				}
			}
			// NPC_ApplyScriptFlags applies SCF_RUNNING after patrol requests a walk.
			move.speed			 = jkx::GaitSpeed( spawnArgs, move.fl.noWalk );
			const float vertical = velocity.z;
			if ( move.speed > 0 ) {
				FlySeekGoal( velocity, move.seekPos );
				AdjustFlySpeed( velocity );
			}
			velocity.z = jkx::AirborneRouteHeightJK3MP( vertical, travel.z, combatMove );
		}
	}
	velocity += move.addVelocity;
	move.addVelocity.Zero( );
	physicsObj.SetLinearVelocity( velocity );
	if ( role == jkx::specialistMP_t::Probe ) {
		jkx::UpdateMotorLoop( *this, jkx::MovingLoop( true, patrol, true, velocity.LengthSqr( ) > 0 ), "probe_motor",
							  "snd_probe_hover" );
	}
	return true;
}
