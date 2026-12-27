#include "Mark.h"
#include "../../ai/DroidDeath.h"
#include "../../ai/MarkCombat.h"

namespace jkx {

static const char *MarkPartJK3MP( bool second, int part ) {
	if ( second ) {
		return va( "torso_canister%d", part + 1 );
	}
	return part == 0 ? "l_arm" : part == 1 ? "r_arm" : va( "torso_tube%d", part - 1 );
}

static bool MarkExplosionJK3MP( jkxNPC &actor, const char *socket ) {
	idVec3 origin;
	idMat3 axis;
	if ( !MarkSocket( actor, socket, origin, axis ) ) {
		return false;
	}
	gameLocal.PlayEffect( actor.spawnArgs, "fx_explode", origin, axis, false, vec3_origin, true );
	gameLocal.PlayEffect( actor.spawnArgs, "fx_smoke", origin, axis, false, vec3_origin, true );
	return true;
}
}

void jkxNPC::MarkSurfacesJK3MP( int mask ) {
	const bool second  = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
	mask			   = jkx::MarkMaskJK3MP( second, mask );
	const int previous = spawnArgs.GetInt( "markLost" );
	spawnArgs.SetInt( "markLost", mask );
	if ( !mask && gameLocal.isServer ) {
		spawnArgs.Delete( "markBurst" );
		spawnArgs.Delete( "markStance" );
		spawnArgs.Delete( "markBarrel" );
		spawnArgs.Delete( "markPods" );
	}
	for ( int i = 0; i < ( second ? 3 : 8 ); ++i ) {
		const int	bit		 = 1 << i;
		const idStr part	 = jkx::MarkPartJK3MP( second, i );
		const char *material = spawnArgs.GetString( va( "mtr_%s", part.c_str( ) ), part );
		if ( !mask && gameLocal.isServer ) {
			spawnArgs.Delete( va( "markDamage_%s", part.c_str( ) ) );
		}
		if ( mask & bit ) {
			HideSurface( material );
		} else if ( previous & bit ) {
			ShowSurface( material );
		}
	}
	UpdateVisuals( );
	if ( gameLocal.isServer && mask != previous ) {
		SendMarkSurfacesJK3MP( );
	}
}

void jkxNPC::MarkPainJK3MP( idEntity *inflictor, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isClient || health <= 0 ||
		 ( painDamageName && ( !idStr::Icmp( painDamageName, "damage_mark_canister" ) ||
							   !idStr::Icmp( painDamageName, "damage_mark_failure" ) ) ) ) {
		return;
	}
	const bool second = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
	if ( !second ) {
		StartSound( "snd_pain", SND_CHANNEL_ANY, 0, true, NULL );
	}
	idStr surface;
	if ( markContact ) {
		const idVec3 point = *markContact;
		markContact		   = NULL;
		const char *name   = jkx::MarkHitSurface( *this, point, dir );
		if ( name ) {
			surface = name;
		}
	} else if ( SaberDamageRegion( ) == jkx::HL_ARM_LT || SaberDamageRegion( ) == jkx::HL_ARM_RT ) {
		surface = SaberDamageRegion( ) == jkx::HL_ARM_LT ? "l_arm" : "r_arm";
	}
	if ( !second && !surface.Icmp( "torso_front" ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 4 ) && damage > 5 ) {
			jkx::MarkPose( *this, "BOTH_PAIN1", ANIMCHANNEL_ALL );
		}
	}
	const int lost = spawnArgs.GetInt( "markLost" );
	for ( int i = 0; i < ( second ? 3 : 8 ); ++i ) {
		if ( ( lost & ( 1 << i ) ) || surface.Icmp( jkx::MarkPartJK3MP( second, i ) ) ) {
			continue;
		}
		const idStr key	  = va( "markDamage_%s", surface.c_str( ) );
		const int	total = spawnArgs.GetInt( key ) + damage;
		spawnArgs.SetInt( key, total );
		if ( !jkx::MarkPartDestroyed( second, total ) ) {
			break;
		}
		const char *socket = second || i >= 2 ? surface.c_str( ) : i ? "flash4" : "flash3";
		// Both pain handlers remove the surface even without an effect bolt.
		// Only a bolted Mark II canister increments the destroyed pod count.
		const bool bolted = jkx::MarkExplosionJK3MP( *this, socket );
		const int mask = lost | ( 1 << i );
		MarkSurfacesJK3MP( mask );
		if ( !second && i >= 2 ) {
			jkx::MarkPose( *this, "BOTH_PAIN1", ANIMCHANNEL_ALL );
		}
		if ( second && bolted ) {
			spawnArgs.SetInt( "markPods", spawnArgs.GetInt( "markPods" ) + 1 );
		}
		break;
	}
	// Mark II plays pain after detaching the pod, before the failure hit.
	if ( second ) {
		StartSound( "snd_pain", SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( jkx::MarkBrokenJK3MP( second, spawnArgs.GetInt( "markLost" ), spawnArgs.GetInt( "markPods" ) > 0 ) ) {
		Damage( gameLocal.world, gameLocal.world, vec3_origin, second ? "damage_mark_canister" : "damage_mark_failure",
				health, INVALID_JOINT );
	}
}

void jkxNPC::MarkDeathJK3MP( ) {
	spawnArgs.SetBool( "sentry_shielded", false );
	const bool second = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
	// Mark1_die is unassigned in codemp. Use the actual native death
	// pose, not a second death roll or a fixed corpse firing window.
	const char *death = spawnArgs.GetString( "death_anim" );
	if ( !second && *death && !af.IsActive( ) && !IsHidden( ) && !fl.quickBurn &&
		 !spawnArgs.GetInt( "death_anim_index" ) ) {
		const int clip = animator.GetAnim( death );
		if ( clip > 0 ) {
			spawnArgs.SetInt( "death_anim_index", clip );
		}
	}
	jkx::MarkDeathFX( *this, viewAxis[ 1 ], second );
}

void jkxNPC::MarkDyingJK3MP( ) {
	const int now  = gameLocal.time;
	const int clip = spawnArgs.GetInt( "death_anim_index" );
	if ( gameLocal.isClient || IsHidden( ) || idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark1" ) || !clip ||
		 animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ||
		 animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( ) <= now || now < spawnArgs.GetInt( "markDeathThink" ) ) {
		return;
	}
	idEntityPtr<idEntity> key;
	if ( key.SetSpawnId( spawnArgs.GetInt( "corpseKeyItem" ) ) && key.GetEntity( ) &&
		 key->spawnArgs.GetInt( "corpse_key" ) == gameLocal.GetSpawnId( this ) && !key->IsHidden( ) ) {
		return;
	}
	spawnArgs.SetInt( "markDeathThink", now + 100 );
	const int mask = spawnArgs.GetInt( "markLost" );
	if ( jkx::TimerDone( spawnArgs, "dyingExplosion", now ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 3 ) ) {
			const idStr flash = va( "flash%d", 8 + jk2::RandomInteger( gameLocal.random, 3 ) );
			jkx::MarkExplosionJK3MP( *this, flash );
		} else {
			const int	part = 2 + jk2::RandomInteger( gameLocal.random, 6 );
			const idStr tube = jkx::MarkPartJK3MP( false, part );
			jkx::MarkExplosionJK3MP( *this, tube );
			MarkSurfacesJK3MP( mask | ( 1 << part ) );
		}
		spawnArgs.SetInt( "dyingExplosion", now + 300 + jk2::RandomInteger( gameLocal.random, 701 ) );
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( !( mask & ( 1 << i ) ) &&
			 jkx::MarkCorpseShotJK3MP( i != 0, mask, 1 + jk2::RandomInteger( gameLocal.random, i ? 10 : 5 ) ) ) {
			jkx::MarkFire( *this, NULL, false, i != 0, true );
		}
	}
}

// The Academy release disabled the Mark behavior sets. OpenJK connects
// these controllers to the enemy team and preserves their distinct timers.
void jkxNPC::MarkBehaviorJK3MP( ) {
	const int  now	  = gameLocal.time;
	const bool second = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
	if ( !GetEnemy( ) ) {
		const bool look = spawnArgs.GetBool( "look_for_enemies", "1" );
		if ( look && InfantryPatrolJK3MP( ) ) {
			if ( !second ) {
				StartSound( "snd_wakeup", SND_CHANNEL_ANY, 0, true, NULL );
			}
			return;
		}
		UpdateGoalJK3MP( );
		if ( move.goalEntity ) {
			move.fl.running = false;
		}
		if ( !look && !second ) {
			jkx::MarkPose( *this, "BOTH_SLEEP1", ANIMCHANNEL_ALL );
		} else if ( look && second && jkx::TimerDone( spawnArgs, "patrolNoise", now ) ) {
			spawnArgs.SetInt( "patrolNoise", now + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		}
		return;
	}
	if ( !second ) {
		jkx::MarkAttackNoise( *this );
		if ( GetEnemy( )->health < 1 || !CheckEnemyJK3MP( false ) ) {
			ClearEnemy( );
			return;
		}
	}
	idEntity	*target	  = GetEnemy( );
	const idVec3 goal	  = jkx::ArenaSenseOrigin( *target );
	const idVec3 eyes	  = jk2::ActorHeadSpot( *this );
	const int	 distance = int( jkx::OutcastActorOrigin( *this ).Dist2XY( goal ) );
	TurnToward( goal );
	const bool clear =
		FacingIdeal( ) && ( jkx::ClearSightJK3MP( *this, *target, eyes, goal, 3 ) ||
							( target->IsType( idActor::Type ) &&
							  jkx::ClearSightJK3MP( *this, *target, eyes,
													jk2::ActorHeadSpot( static_cast<idActor &>( *target ) ), 3 ) ) );
	const bool ready = jkx::TimerDone( spawnArgs, "attackDelay", now );
	if ( !second ) {
		const int  lost	  = spawnArgs.GetInt( "markLost" );
		const bool rocket = jkx::MarkRocket( lost & 1, lost & 2, distance );
		if ( clear && !ready && !rocket ) {
			jkx::MarkEndBurst( *this );
		}
		if ( !clear || jkx::MarkAdvanceJK3MP( distance, ready ) ) {
			MoveToEnemy( );
			return;
		}
		StopMove( MOVE_STATUS_DONE );
		if ( !ready ) {
			return;
		}
		if ( rocket ) {
			spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			jkx::MarkPose( *this, "BOTH_ATTACK2", ANIMCHANNEL_TORSO );
			jkx::MarkFire( *this, target, false, true, false );
			return;
		}
		const int count = spawnArgs.GetInt( "markBurst" ) + 1;
		if ( jkx::MarkBurstPause( count, 1 + jk2::RandomInteger( gameLocal.random, 5 ) ) ) {
			jkx::MarkEndBurst( *this );
			spawnArgs.SetInt( "markBurst", 0 );
			spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			return;
		}
		spawnArgs.SetInt( "markBurst", count );
		if ( jkx::TimerStart( spawnArgs, "attackDelay2", now, 50 ) ) {
			jkx::MarkFire( *this, target, false, false, false );
			jkx::MarkPose( *this, "BOTH_ATTACK1", ANIMCHANNEL_ALL );
		}
		return;
	}

	const jkx::markStance_t stance = static_cast<jkx::markStance_t>( spawnArgs.GetInt( "markStance" ) );
	const jkx::markAction_t action =
		jkx::MarkAttack( stance, clear, distance, jkx::TimerDone( spawnArgs, "downTime", now ),
						 jkx::TimerDone( spawnArgs, "runTime", now ) );
	const bool up = stance == jkx::markStance_t::UP;
	const jkx::markAction_t blaster = jkx::MarkBlasterAction( action, stance, clear, ready );
	if ( action == jkx::markAction_t::HUNT || ( blaster == jkx::markAction_t::HUNT && up ) ) {
		MoveToEnemy( );
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	switch ( action ) {
		case jkx::markAction_t::GET_UP:
			spawnArgs.SetInt( "markStance", int( jkx::markStance_t::RISING ) );
			jkx::MarkPose( *this, "BOTH_RUN1STOP", ANIMCHANNEL_ALL );
			spawnArgs.SetInt( "runTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 5001 ) );
			break;
		case jkx::markAction_t::RISE:
			spawnArgs.SetBool( "sentry_shielded", false );
			if ( jkx::MarkPose( *this, "BOTH_RUN1START", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetInt( "markStance", int( jkx::markStance_t::UP ) );
			}
			break;
		case jkx::markAction_t::LOWER:
			spawnArgs.SetInt( "markStance", int( jkx::markStance_t::DROPPING ) );
			break;
		case jkx::markAction_t::DROP:
			// Reroll until the transition finishes, even if the enemy moves.
			spawnArgs.SetInt( "downTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 6001 ) );
			if ( jkx::MarkPose( *this, "BOTH_RUN1STOP", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetBool( "sentry_shielded", true );
				spawnArgs.SetInt( "markStance", int( jkx::markStance_t::DOWN ) );
			}
			break;
		case jkx::markAction_t::FIRE:
			if ( !up ) {
				spawnArgs.SetBool( "sentry_shielded", true );
			}
			break;
		default:
			break;
	}
	if ( blaster == jkx::markAction_t::HUNT ) {
		MoveToEnemy( );
	} else if ( blaster == jkx::markAction_t::FIRE ) {
		jkx::MarkSecondBlaster( *this, target, up );
	}
}
