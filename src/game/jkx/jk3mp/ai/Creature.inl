// Copyright (C) 2026 JKX
#include "../../gamesys/Timer.h"

static float CreatureDrawJK3MP( ) {
	return jk2::RandomFloat( gameLocal.random, 0, 1 );
}

void jkxNPC::CreatureContactJK3MP( bool mine, int damage ) {
	// Both MP attacks trace forward from currentOrigin, even on a rig
	// with a mouth bolt. The first object in the way takes the blow.
	const idVec3 forward = idAngles( lookAng.pitch, move.current_yaw, 0 ).ToForward( );
	const idVec3 start	 = jkx::OutcastActorOrigin( *this );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, start, start + forward * 54.0f, MASK_SHOT_BOUNDINGBOX, this );
	const bool contact = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_NONE;
	if ( contact && trace.c.entityNum != ENTITYNUM_WORLD ) {
		idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
		if ( hit && hit->fl.takedamage ) {
			hit->Damage( this, this, forward, "academy_melee_damage", float( damage ), INVALID_JOINT );
		}
	}
	if ( mine ) {
		// MineMonster_TryDamage counts even world contact as a bite.
		const int	sample = 1 + jk2::RandomInteger( gameLocal.random, 4 );
		const idStr key	   = va( contact ? "snd_bite%d" : "snd_miss%d", sample );
		if ( *spawnArgs.GetString( key ) ) {
			StartSound( key, SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
}

void jkxNPC::CreatureAttackJK3MP( bool mine, float height ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		const jkx::mineAttack_t strike = jkx::CreatureStrikeJK3MP( mine, height, CreatureDrawJK3MP );
		spawnArgs.SetInt( "attacking", now + strike.duration );
		jkx::PlayClipJK3MP( animator, strike.animation );
		spawnArgs.SetInt( !mine					? "attack_dmg"
						  : strike.damage == 10 ? "attack2_dmg"
												: "attack1_dmg",
						  now + strike.impact );
	} else if ( jkx::TimerDone2( spawnArgs, mine ? "attack1_dmg" : "attack_dmg", now, true ) ) {
		CreatureContactJK3MP( mine, 5 );
	} else if ( mine && jkx::TimerDone2( spawnArgs, "attack2_dmg", now, true ) ) {
		CreatureContactJK3MP( true, 10 );
	}
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
}

bool jkxNPC::HoldCreatureGoalJK3MP( ) const {
	// Howler_Idle issues no movement. Keep the existing Q4 goal available
	// when the actor resumes its patrol or a script takes control.
	if ( aifl.scripted || !jkx::CreatureIdleHoldsGoalJK3MP(
							  !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "minemonster" ),
							  spawnArgs.GetBool( "look_for_enemies", "1" ), enemy.ent.GetEntity( ) != NULL ) ) {
		return false;
	}
	return jkx::IsProbeOrder( spawnArgs.GetString( "behavior" ) ) &&
		   jkx::ArenaSpecialist( *this, ForcedMarch( ) ) == jkx::specialistMP_t::Creature;
}

bool jkxNPC::CreatureBehaviorJK3MP( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	mine = !idStr::Icmp( kind, "minemonster" );
	if ( !mine && idStr::Icmp( kind, "howler" ) ) {
		return false;
	}
	// ArenaSpecialist already checks weapon, forced march and team.
	// These two sets intercept exactly the same orders as the probe.
	if ( !jkx::IsProbeOrder( spawnArgs.GetString( "behavior" ) ) ) {
		return false;
	}
	const int	 now	= gameLocal.time;
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	idEntity	*target = GetEnemy( );
	if ( target && ( target->health <= 0 || target->fl.notarget || target->GetInstance( ) != GetInstance( ) ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	if ( !target ) {
		if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			// Only the Mine Monster follows an idle navigation goal.
			if ( mine ) {
				UpdateGoalJK3MP( );
				if ( move.goalEntity ) {
					move.fl.running = true;
				}
			}
			return true;
		}
		spawnArgs.Delete( "creatureWaiting" );
		UpdateGoalJK3MP( );
		if ( move.goalEntity ) {
			move.fl.running = true;
		} else if ( jkx::TimerDone( spawnArgs, "patrolTime", now ) ) {
			spawnArgs.SetInt( "patrolTime", now + int( jk2::RandomFloat( gameLocal.random, 0, 10000 ) ) );
		}
		// Raven's FIXME applies to both patrols. Only slot zero gets
		// this proximity shortcut before the ordinary enemy search.
		idEntity *first = gameLocal.entities[ 0 ];
		if ( first && first->IsType( idPlayer::Type ) && first->GetInstance( ) == GetInstance( ) &&
			 jkx::CreatureNoticesJK3MP( mine, ( jkx::ArenaSenseOrigin( *first ) - origin ).LengthSqr( ) ) ) {
			SetEnemy( first );
		}
		if ( !CheckEnemyJK3MP( ) && mine ) {
			UpdateGoalJK3MP( );
		}
		return true;
	}
	const idVec3 spot = jkx::ArenaSenseOrigin( *target );
	const idVec3 eyes = jk2::ActorHeadSpot( *this );
	const bool	 visible =
		jkx::ClearSightJK3MP( *this, *target, eyes, spot, 3 ) ||
		( target->IsType( idActor::Type ) &&
		  jkx::ClearSightJK3MP( *this, *target, eyes, jk2::ActorHeadSpot( static_cast<idActor &>( *target ) ), 3 ) );
	if ( visible ) {
		UpdateGoalJK3MP( );
	}
	// FaceEnemy is a Q4 orientation request, not a pending Raven goal.
	// NAV_HitNavGoal uses an unflagged box overlap at goalRadius 128.
	const bool	 goal	 = move.moveCommand != MOVE_FACE_ENEMY && move.goalEntity &&
						   ( move.goalEntity.GetEntity( ) != target ||
							 !physicsObj.GetAbsBounds( ).IntersectsBounds( idBounds( spot, spot ).Expand( 128 ) ) );
	const idVec3 delta	 = spot - origin;
	const bool	 waiting = spawnArgs.GetBool( "creatureWaiting" );
	const jkx::creatureActionMP_t action =
		jkx::CreatureActionJK3MP( mine, visible, goal, delta.x * delta.x + delta.y * delta.y, waiting,
								  jkx::TimerDone( spawnArgs, "attacking", now ) );
	if ( action == jkx::creatureActionMP_t::Hunt ) {
		MoveToEnemy( );
		move.fl.running = true;
		return true;
	}
	TurnToward( spot );
	if ( action == jkx::creatureActionMP_t::Advance ) {
		if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			spawnArgs.Delete( "creatureWaiting" );
		} else if ( !waiting ) {
			MoveToEnemy( );
			move.fl.running = true;
		}
	} else {
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		FaceEnemy( );
		CreatureAttackJK3MP( mine, delta.z );
	}
	return true;
}
