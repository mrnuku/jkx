// Campaign AI_Mark1 and AI_Mark2 share weapon sockets, pursuit and
// component damage. The second model trades the rocket arm for a shield stance.
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "Mark.h"
#include "Capture.h"
#include "Motor.inl"
#include "MarkPolicy.h"
#include "MarkCombat.h"
#include "../mp/DamageContact.h"
#include "../OutcastRandom.h"
#include "../gamesys/Timer.h"

CLASS_DECLARATION( jkxNPC, jkxMark )
END_CLASS

CLASS_STATES_DECLARATION( jkxMark )
STATE( "State_Combat", jkxMark::State_Mark )
END_CLASS_STATES

bool jkxMark::Second( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" );
}

void jkxMark::Spawn( ) {
	if ( !Second( ) && !gameLocal.isMultiplayer ) {
		fl.noknockback = true;
		spawnArgs.SetBool( "sentry_shielded", true );
	}
}

bool jkxMark::ExplodePart( const char *surface, const char *socket ) {
	idVec3 point;
	idMat3 axis;
	const bool bolted = jkx::MarkSocket( *this, socket, point, axis );
	if ( bolted ) {
		gameLocal.PlayEffect( spawnArgs, "fx_explode", point, axis );
		gameLocal.PlayEffect( spawnArgs, "fx_smoke", point, axis );
	}
	if ( surface ) {
		spawnArgs.SetBool( va( "lost_%s", surface ), true );
		HideSurface( spawnArgs.GetString( va( "mtr_%s", surface ), surface ) );
		UpdateVisuals( );
	}
	return bolted;
}

bool jkxMark::HitPart( const char *surface, int damage ) {
	if ( !surface || !*surface || spawnArgs.GetBool( va( "lost_%s", surface ) ) ) {
		return false;
	}
	const bool second = Second( );
	if ( !second && !idStr::Icmp( surface, "torso_front" ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 4 ) && damage > 5 ) {
			jkx::MarkPose( *this, "BOTH_PAIN1", ANIMCHANNEL_ALL );
		}
		return false;
	}
	const bool left	 = !second && !idStr::Icmp( surface, "l_arm" );
	const bool right = !second && !idStr::Icmp( surface, "r_arm" );
	if ( !left && !right ) {
		const char *prefix = second ? "torso_canister" : "torso_tube";
		const int	length = idStr::Length( prefix );
		if ( idStr::Icmpn( surface, prefix, length ) || surface[ length ] < '1' ||
			 surface[ length ] > ( second ? '3' : '6' ) || surface[ length + 1 ] ) {
			return false;
		}
	}
	const idStr key	  = va( "markDamage_%s", surface );
	const int	total = spawnArgs.GetInt( key ) + damage;
	spawnArgs.SetInt( key, total );
	if ( !jkx::MarkPartDestroyed( second, total ) ) {
		return false;
	}
	const bool bolted = ExplodePart( surface, left ? "flash3" : right ? "flash4" : surface );
	if ( !second && !left && !right ) {
		jkx::MarkPose( *this, "BOTH_PAIN1", ANIMCHANNEL_ALL );
	}
	return jkx::MarkTerminalHit( second, bolted, spawnArgs.GetBool( "lost_l_arm" ), spawnArgs.GetBool( "lost_r_arm" ) );
}

bool jkx::DamageMarkContact( idEntity &victim, idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
							 const char *damageDefName, float scale, int location, const idVec3 &point ) {
	if ( !victim.IsType( jkxNPC::Type ) ) {
		return false;
	}
	jkxNPC &actor = static_cast<jkxNPC &>( victim );
	if ( gameLocal.isMultiplayer ? !IsMarkJK3MP( actor ) : !actor.IsType( jkxMark::Type ) ) {
		return false;
	}
	// The G2 surface belongs to this damage call. A nested failure hit
	// must not inherit the pod location that triggered it.
	idEntityPtr<jkxNPC> self( &actor );
	const idVec3	   *previous = actor.markContact;
	actor.markContact			 = &point;
	actor.Damage( inflictor, attacker, dir, damageDefName, scale, location );
	if ( self.GetEntity( ) ) {
		actor.markContact = previous;
	}
	return true;
}

bool jkxMark::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const idVec3 *contact = markContact;
	markContact			  = NULL;
	const bool pain		  = jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	// A protection may absorb some of a failure hit. Do not count it as
	// another component strike, even when inside an active saber trace.
	if ( gameLocal.isMultiplayer || health <= 0 ||
		 ( painDamageName && ( !idStr::Icmp( painDamageName, "damage_mark_canister" ) ||
							   !idStr::Icmp( painDamageName, "damage_mark_failure" ) ) ) ) {
		return pain;
	}
	const bool second = Second( );
	if ( !second ) {
		StartSound( "snd_pain", SND_CHANNEL_BODY, 0, false, NULL );
	}
	bool terminal = false;
	if ( contact ) {
		terminal = HitPart( jkx::MarkHitSurface( *this, *contact, dir ), damage );
	} else if ( !second && ( SaberDamageRegion( ) == jkx::HL_ARM_LT || SaberDamageRegion( ) == jkx::HL_ARM_RT ) ) {
		terminal = HitPart( SaberDamageRegion( ) == jkx::HL_ARM_LT ? "l_arm" : "r_arm", damage );
	}
	// Mark II plays its pain cue after losing the pod, before self-damage.
	if ( second ) {
		StartSound( "snd_pain", SND_CHANNEL_BODY, 0, false, NULL );
	}
	// Both pain handlers test the accumulated damage state on every hit.
	// A scripted guard can absorb the first self-damage without repairing
	// either weapon. Mark II counts only pods with a resolved bolt.
	if ( second && terminal ) {
		spawnArgs.SetInt( "markPods", spawnArgs.GetInt( "markPods" ) + 1 );
	}
	if ( jkx::MarkTerminalHit( second, spawnArgs.GetInt( "markPods" ) > 0, spawnArgs.GetBool( "lost_l_arm" ),
							   spawnArgs.GetBool( "lost_r_arm" ) ) ) {
		Damage( gameLocal.world, gameLocal.world, vec3_origin, second ? "damage_mark_canister" : "damage_mark_failure",
				health, INVALID_JOINT );
	}
	return pain;
}

void jkxMark::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !aifl.dead || gameLocal.isMultiplayer || Second( ) ) {
		jkxNPC::Killed( inflictor, attacker, damage, dir, location );
		return;
	}
	// A second lethal hit on a Mark I wreck triggers DeathFX immediately.
	// It must not replay scoring, callbacks or the original inventory drop.
	if ( !IsHidden( ) && fl.takedamage &&
		 jkx::MarkDeathExplosion( sniperDamage, spawnArgs.FindKey( "disintegrate_time" ) != NULL ) ) {
		jkx::MarkDeathFX( *this, viewAxis[ 1 ], false );
		fl.takedamage = false;
		GetPhysics( )->SetContents( 0 );
		Hide( );
		PostEventMS( &EV_Remove, 100 );
	}
}

void jkxMark::OnDeath( ) {
	jkxNPC::OnDeath( );
	spawnArgs.SetBool( "sentry_shielded", false );
	// player_die calls DeathFX on the original death too. Only the
	// subsequent corpse hit removes Mark I before the fall finishes.
	jkx::MarkDeathFX( *this, viewAxis[ 1 ], Second( ) );
	if ( Second( ) ) {
		return;
	}
	const idStr sound = spawnArgs.GetString( jk2::RandomInteger( gameLocal.random, 2 ) ? "snd_death2" : "snd_death1" );
	spawnArgs.Set( "snd_death", sound );
	spawnArgs.Set( "death_anim", jkx::MarkSecondDeathPose( 1 + jk2::RandomInteger( gameLocal.random, 10 ) )
									 ? "BOTH_DEATH2"
									 : "BOTH_DEATH1" );
}

void jkxMark::Dying( ) {
	const int now  = gameLocal.time;
	const int clip = spawnArgs.GetInt( "death_anim_index" );
	if ( !clip || animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ||
		 animator.CurrentAnim( ANIMCHANNEL_ALL )->GetEndTime( ) <= now || now < spawnArgs.GetInt( "markDeathThink" ) ) {
		return;
	}
	const int			  id = gameLocal.GetSpawnId( this );
	idEntityPtr<idEntity> key;
	const bool			  carrying = key.SetSpawnId( spawnArgs.GetInt( "corpseKeyItem" ) ) && key.GetEntity( ) &&
									 key->spawnArgs.GetInt( "corpse_key" ) == id && !key->IsHidden( );
	const bool			  academy  = AcademyBehavior( );
	idEntityPtr<idEntity> holder;
	const bool held = academy && ( jkx::CapturedJK3( *this ) ||
								   ( holder.SetSpawnId( spawnArgs.GetInt( "heldByClient" ) ) && holder.GetEntity( ) &&
									 holder->spawnArgs.GetInt( "heldClient" ) == id ) );
	if ( !jkx::MarkDyingSP( academy, carrying, academy && idThread::ActorRunning( id ), IsInVehicle( ), held ) ) {
		return;
	}
	spawnArgs.SetInt( "markDeathThink", now + 100 );
	if ( jkx::TimerDone( spawnArgs, "dyingExplosion", now ) ) {
		if ( !jk2::RandomInteger( gameLocal.random, 3 ) ) {
			const idStr flash = va( "flash%d", 8 + jk2::RandomInteger( gameLocal.random, 3 ) );
			ExplodePart( NULL, flash );
		} else {
			const idStr tube = va( "torso_tube%d", 1 + jk2::RandomInteger( gameLocal.random, 6 ) );
			ExplodePart( tube, tube );
		}
		spawnArgs.SetInt( "dyingExplosion", now + 300 + jk2::RandomInteger( gameLocal.random, 701 ) );
	}
	if ( !spawnArgs.GetBool( "lost_l_arm" ) && !jk2::RandomInteger( gameLocal.random, 5 ) ) {
		jkx::MarkFire( *this, NULL, false, false, true );
	}
	if ( !spawnArgs.GetBool( "lost_r_arm" ) && !jk2::RandomInteger( gameLocal.random, 10 ) ) {
		jkx::MarkFire( *this, NULL, false, true, true );
	}
}

void jkxMark::Think( ) {
	jkxNPC::Think( );
	if ( !gameLocal.isMultiplayer && Second( ) && spawnArgs.FindKey( "snd_motor" ) ) {
		jkx::UpdateMotorLoop( *this, jkx::MovingLoop( health > 0 && !IsFrozenSolid( ), move.fl.moving, false, false ) );
	}
	if ( !gameLocal.isMultiplayer && aifl.dead && !IsHidden( ) && !Second( ) ) {
		Dying( );
	}
}

bool jkxMark::CheckActions( ) {
	// State_Mark owns firing cadence. Scripted actions still use the NPC receiver.
	return ( aifl.scripted || spawnArgs.GetBool( "force_fire" ) ) && jkxNPC::CheckActions( );
}

void jkxMark::Hunt( ) {
	if ( move.moveCommand != MOVE_TO_ENEMY || !move.fl.moving ) {
		MoveToEnemy( );
	}
	TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
}

void jkxMark::AttackFirst( bool clear, int distance ) {
	if ( !clear ) {
		Hunt( );
		return;
	}
	const int now = gameLocal.time;
	const bool rocket =
		jkx::MarkRocket( spawnArgs.GetBool( "lost_l_arm" ), spawnArgs.GetBool( "lost_r_arm" ), distance );
	if ( !jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		if ( !rocket ) {
			jkx::MarkEndBurst( *this );
		}
		if ( distance > 128 * 128 ) {
			Hunt( );
		} else {
			StopMove( MOVE_STATUS_DONE );
		}
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	if ( rocket ) {
		spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		jkx::MarkPose( *this, "BOTH_ATTACK2", ANIMCHANNEL_TORSO );
		jkx::MarkFire( *this, enemy.ent.GetEntity( ), Second( ), true, false );
		return;
	}
	const int burst = spawnArgs.GetInt( "markBurst" ) + 1;
	if ( jkx::MarkBurstPause( burst, 1 + jk2::RandomInteger( gameLocal.random, 5 ) ) ) {
		jkx::MarkEndBurst( *this );
		spawnArgs.SetInt( "markBurst", 0 );
		spawnArgs.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		return;
	}
	spawnArgs.SetInt( "markBurst", burst );
	if ( jkx::TimerStart( spawnArgs, "attackDelay2", now, 50 ) ) {
		jkx::MarkFire( *this, enemy.ent.GetEntity( ), Second( ), false, false );
		jkx::MarkPose( *this, "BOTH_ATTACK1", ANIMCHANNEL_ALL );
	}
}

void jkxMark::AttackSecond( bool clear, int distance ) {
	const int				now	   = gameLocal.time;
	const jkx::markStance_t stance = static_cast<jkx::markStance_t>( spawnArgs.GetInt( "markStance" ) );
	const jkx::markAction_t action =
		jkx::MarkAttack( stance, clear, distance, jkx::TimerDone( spawnArgs, "downTime", now ),
						 jkx::TimerDone( spawnArgs, "runTime", now ) );
	if ( action == jkx::markAction_t::HUNT ) {
		Hunt( );
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	switch ( action ) {
		case jkx::markAction_t::GET_UP:
			spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::RISING ) );
			jkx::MarkPose( *this, "BOTH_RUN1STOP", ANIMCHANNEL_ALL );
			spawnArgs.SetInt( "runTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 5001 ) );
			break;
		case jkx::markAction_t::RISE:
			spawnArgs.SetBool( "sentry_shielded", false );
			if ( jkx::MarkPose( *this, "BOTH_RUN1START", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::UP ) );
			}
			break;
		case jkx::markAction_t::LOWER:
			spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::DROPPING ) );
			break;
		case jkx::markAction_t::DROP:
			// Refresh on each dropping tick. The last roll delays standing
			// when the enemy keeps moving in and out of sight.
			spawnArgs.SetInt( "downTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 6001 ) );
			if ( jkx::MarkPose( *this, "BOTH_RUN1STOP", ANIMCHANNEL_ALL ) ) {
				spawnArgs.SetBool( "sentry_shielded", true );
				spawnArgs.SetInt( "markStance", static_cast<int>( jkx::markStance_t::DOWN ) );
			}
			break;
		default:
			break;
	}
	const jkx::markAction_t blaster =
		jkx::MarkBlasterAction( action, stance, clear, jkx::TimerDone( spawnArgs, "attackDelay", now ) );
	if ( blaster == jkx::markAction_t::HUNT ) {
		Hunt( );
	} else if ( blaster == jkx::markAction_t::FIRE ) {
		jkx::MarkSecondBlaster( *this, enemy.ent.GetEntity( ), stance == jkx::markStance_t::UP );
	}
}

stateResult_t jkxMark::State_Mark( const stateParms_t &parms ) {
	if ( gameLocal.isMultiplayer || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "markThink" ) || IsFrozenSolid( ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.SetInt( "markThink", gameLocal.time + 100 );
	if ( enemy.ent && !Second( ) ) {
		jkx::MarkAttackNoise( *this );
	}
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		ClearEnemy( );
		if ( !Second( ) ) {
			return SRESULT_WAIT;
		}
	}
	if ( !enemy.ent ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			if ( CheckPlayerTeamStealth( ) ) {
				if ( !Second( ) ) {
					StartSound( "snd_wakeup", SND_CHANNEL_BODY, 0, false, NULL );
				}
				return SRESULT_WAIT;
			}
			// Mark2_Patrol arms patrolNoise even though it plays no sound.
			if ( Second( ) && jkx::TimerDone( spawnArgs, "patrolNoise", gameLocal.time ) ) {
				spawnArgs.SetInt( "patrolNoise", gameLocal.time + 2000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
			}
		} else if ( !Second( ) ) {
			jkx::MarkPose( *this, "BOTH_SLEEP1", ANIMCHANNEL_ALL );
		}
		if ( move.fl.moving ) {
			move.fl.idealRunning = false;
		}
		return SRESULT_WAIT;
	}
	if ( !Second( ) ) {
		ReconsiderPlayerSP( );
		if ( !enemy.ent ) {
			return SRESULT_WAIT;
		}
	}
	idEntity	*target = enemy.ent.GetEntity( );
	const idVec3 goal	= target->GetPhysics( )->GetOrigin( );
	TurnToward( goal );
	const bool visible	= target->IsType( idActor::Type ) ? TargetVisibleSP( *static_cast<idActor *>( target ), false )
														  : enemy.fl.visible;
	const int  distance = static_cast<int>( GetPhysics( )->GetOrigin( ).Dist2XY( goal ) );
	if ( Second( ) ) {
		AttackSecond( visible && FacingIdeal( ), distance );
	} else {
		AttackFirst( visible && FacingIdeal( ), distance );
	}
	return SRESULT_WAIT;
}
