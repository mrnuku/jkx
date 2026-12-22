#include "../../gamesys/Timer.h"

void jkxNPC::CreatureContactJK3MP( bool mine, int damage ) {
	// Both MP attacks trace forward from currentOrigin, even on a rig
	// with a mouth bolt. The first object in the way takes the blow.
	const idVec3 start = jkx::OutcastActorOrigin( *this );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, start, start + viewAxis[ 0 ] * 54.0f, MASK_SHOT_BOUNDINGBOX, this );
	const bool contact = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_NONE;
	if ( contact && trace.c.entityNum != ENTITYNUM_WORLD ) {
		idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
		if ( hit && hit->fl.takedamage ) {
			hit->Damage( this, this, viewAxis[ 0 ], "academy_melee_damage", float( damage ), INVALID_JOINT );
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
		// Preserve the conditional random draws for elevated targets.
		const bool high		   = mine && ( ( height > 10 && jk2::RandomFloat( gameLocal.random, 0, 1 ) > 0.1f ) ||
										   jk2::RandomFloat( gameLocal.random, 0, 1 ) > 0.8f );
		const bool shortStrike = mine && !high && jk2::RandomFloat( gameLocal.random, 0, 1 ) > 0.5f;
		const bool heavy	   = shortStrike && jk2::RandomFloat( gameLocal.random, 0, 1 ) > 0.8f;
		const jkx::creatureStrike_t strike = jkx::CreatureStrikeJK3MP( mine, high, shortStrike, heavy );
		const int					extra  = !mine || high ? int( jk2::RandomFloat( gameLocal.random, 0, 200 ) ) : 0;
		spawnArgs.SetInt( "attacking", now + strike.duration + extra );
		jkx::PlayClipJK3MP( animator, strike.clip );
		spawnArgs.SetInt( !mine ? "attack_dmg" : strike.heavy ? "attack2_dmg" : "attack1_dmg", now + strike.delay );
	} else if ( jkx::TimerDone2( spawnArgs, mine ? "attack1_dmg" : "attack_dmg", now, true ) ) {
		CreatureContactJK3MP( mine, 5 );
	} else if ( mine && jkx::TimerDone2( spawnArgs, "attack2_dmg", now, true ) ) {
		CreatureContactJK3MP( true, 10 );
	}
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
}

bool jkxNPC::CreatureBehaviorJK3MP( ) {
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	mine = !idStr::Icmp( kind, "minemonster" );
	if ( !mine && idStr::Icmp( kind, "howler" ) ) {
		return false;
	}
	const char *order	 = spawnArgs.GetString( "behavior" );
	const bool	standard = !*order || !idStr::Icmp( order, "bs_default" ) || !idStr::Icmp( order, "bs_stand_guard" ) ||
						   !idStr::Icmp( order, "bs_patrol" ) || !idStr::Icmp( order, "bs_stand_and_shoot" ) ||
						   !idStr::Icmp( order, "bs_hunt_and_kill" );
	if ( !jkx::CreatureBehaviorJK3MP( jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy, ForcedMarch( ),
									  jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER, standard ) ) {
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
			}
			return true;
		}
		spawnArgs.Delete( "creatureWaiting" );
		UpdateGoalJK3MP( );
		if ( !move.goalEntity && jkx::TimerDone( spawnArgs, "patrolTime", now ) ) {
			spawnArgs.SetInt( "patrolTime", now + int( jk2::RandomFloat( gameLocal.random, 0, 10000 ) ) );
		}
		// Raven's FIXME applies to both patrols. Only slot zero gets
		// this proximity shortcut before the ordinary enemy search.
		idEntity *first = gameLocal.entities[ 0 ];
		if ( first && first->IsType( idPlayer::Type ) && first->GetInstance( ) == GetInstance( ) &&
			 ( jkx::ArenaSenseOrigin( *first ) - origin ).LengthSqr( ) < 256 * 256 ) {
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
	// An unflagged goalRadius of 128 is a box overlap in NAV_HitNavGoal.
	if ( !visible || ( move.goalEntity &&
					   ( move.goalEntity.GetEntity( ) != target ||
						 !physicsObj.GetAbsBounds( ).IntersectsBounds( idBounds( spot, spot ).Expand( 128 ) ) ) ) ) {
		MoveToEnemy( );
		return true;
	}
	TurnToward( spot );
	const idVec3 delta	 = spot - origin;
	const bool	 waiting = spawnArgs.GetBool( "creatureWaiting" );
	if ( jkx::CreatureAdvanceJK3MP( delta.x * delta.x + delta.y * delta.y, waiting,
									jkx::TimerDone( spawnArgs, "attacking", now ) ) ) {
		if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			spawnArgs.Delete( "creatureWaiting" );
		} else if ( !waiting ) {
			MoveToEnemy( );
		}
	} else {
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		CreatureAttackJK3MP( mine, delta.z );
	}
	return true;
}
