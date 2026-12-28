// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Howler.h"
#include "../../jk3sp/ai/EffectLoop.inl"
#include "../../ai/HowlerPolicy.h"
#include "../../combat/BoltRange.h"
#include "../../weapon/SaberBlade.h"
#include "../../OutcastRandom.h"
#include "../../gamesys/Timer.h"

CLASS_DECLARATION( jkxNPC, jkxHowler )
END_CLASS

CLASS_STATES_DECLARATION( jkxHowler )
STATE( "State_Combat", jkxHowler::State_Howler )
END_CLASS_STATES

namespace {
int Draw( int low, int high ) {
	return low + jk2::RandomInteger( gameLocal.random, high - low + 1 );
}
}

#include "../../jk2sp/ai/Howler.inl"
#include "../../jk3sp/ai/Howler.inl"

void jkxHowler::TryDamage( bool tongue, int damage ) {
	// Both games trace from the entity origin, not the mouth, except
	// when Academy explicitly requests the animated tongue segment.
	const bool academy	 = AcademyBehavior( );
	idVec3	   start	 = jkx::OutcastActorOrigin( *this );
	idVec3	   direction = viewAxis[ 0 ];
	idVec3	   end		 = start + direction * ( academy ? 108.0f : 54.0f );
	if ( tongue ) {
		if ( !jkx::GetBoltPosition( *this, NULL, "Tongue01", start ) ||
			 !jkx::GetBoltPosition( *this, NULL, "Tongue08", end ) ) {
			return;
		}
		direction = end - start;
		direction.Normalize( );
		end += direction * 16;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, start, end, MASK_SHOT_BOUNDINGBOX, this );
	if ( trace.fraction < 1 ) {
		idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
		if ( hit && hit->fl.takedamage && ( !academy || !hit->IsType( Type ) ) ) {
			hit->Damage( this, this, direction, "damage_howler", damage, INVALID_JOINT );
		}
	}
}

void jkxHowler::Think( ) {
	if ( !AcademyBehavior( ) ) {
		if ( health <= 0 ) {
			spawnArgs.Delete( "attack_dmg" );
			spawnArgs.Delete( "patrolTime" );
		}
		jkxNPC::Think( );
		return;
	}
	if ( spawnArgs.GetInt( "jumpBackupTime" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 || health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
		   IsFrozenSolid( ) || !jkx::TimerDone( spawnArgs, "takingPain", gameLocal.time ) ) ) {
		spawnArgs.Delete( "jumpBackupTime" );
		spawnArgs.Delete( "jumpBackupTarget" );
		if ( !aifl.scripted && move.moveCommand == MOVE_OUT_OF_RANGE ) {
			StopMove( MOVE_STATUS_DONE );
		}
	}
	if ( !sonicInitialized ) {
		jkx::RestoreBoltLoopJK3SP( spawnArgs, "sonicEnd", "sonicNext" );
		sonicInitialized = true;
	}
	if ( ( spawnArgs.GetBool( "howling" ) || spawnArgs.GetInt( "sonicEnd" ) ) &&
		 ( health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ) ) {
		// The death state has already replaced the voice channel.
		if ( health <= 0 ) {
			spawnArgs.SetBool( "howling", false );
		}
		StopHowl( );
	} else if ( spawnArgs.GetInt( "sonicEnd" ) ) {
		// Finishing the gesture does not cancel the 4750 ms sonic
		// effect. Pain cancels future pulses, not particles already born.
		SonicPulse( );
	}
	if ( spawnArgs.GetBool( "howling" ) && gameLocal.time >= spawnArgs.GetInt( "attackEnd" ) ) {
		spawnArgs.SetBool( "howling", false );
	}
	jkxNPC::Think( );
}

void jkxHowler::PlayPainSound( int damage ) {
	if ( !AcademyBehavior( ) ) {
		return;
	}
	StopHowl( );
	StartSound( "snd_pain", SND_CHANNEL_VOICE, 0, false, NULL );
}

void jkxHowler::Gait( const char *name ) {
	const int anim = animator.GetAnim( name );
	if ( anim && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != anim ) {
		animator.CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 80 );
	}
}

void jkxHowler::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( !aifl.scripted && !CinematicOwnsBehavior( ) && CanMove( ) && AcademyBehavior( ) ) {
		if ( spawnArgs.GetInt( "howlerBackStep" ) > gameLocal.time ) {
			delta	= -viewAxis[ 0 ] * ( spawnArgs.GetFloat( "walk_speed" ) * MS2SEC( gameLocal.msec ) );
			delta.z = 0;
			return;
		}
		if ( !jkx::TimerDone( spawnArgs, "standing", gameLocal.time ) ) {
			delta.Zero( );
			return;
		}
	}
	if ( aifl.scripted || !move.fl.moving || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	// The Howler's GLA locomotion clips run in place. Follow Q4's steering result.
	idVec3 direction = move.seekPos - physicsObj.GetOrigin( );
	direction.z		 = 0;
	direction.Normalize( );
	const bool walk = AcademyBehavior( ) && jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) &&
					  ( ( !enemy.ent && jkx::TimerDone( spawnArgs, "running", gameLocal.time ) ) ||
						!jkx::TimerDone( spawnArgs, "retreating", gameLocal.time ) ||
						!jkx::TimerDone( spawnArgs, "walking", gameLocal.time ) );
	delta = direction * ( spawnArgs.GetFloat( walk ? "walk_speed" : "run_speed" ) * MS2SEC( gameLocal.msec ) );
}

void jkxHowler::Patrol( bool academy ) {
	const int now = gameLocal.time;
	if ( academy ) {
		SpeakHowler( );
		if ( jkx::TimerDone( spawnArgs, "aggressionDecay", now ) && spawnArgs.GetInt( "aggression", "3" ) > 0 ) {
			spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression", "3" ) - 1 );
			spawnArgs.SetInt( "aggressionDecay", now + 200 );
		}
		SelectGaitJK3( 0 );
	}
	if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && !combat.fl.ignoreEnemies ) {
		if ( !academy && !move.fl.moving && jkx::TimerDone( spawnArgs, "patrolTime", now ) ) {
			spawnArgs.SetInt( "patrolTime", now + int( jk2::RandomFloat( gameLocal.random, 0, 10000 ) ) );
		}
		if ( academy && move.fl.moving && physicsObj.OnGround( ) && jkx::TimerDone( spawnArgs, "standing", now ) &&
			 ( !Draw( 0, 100 ) || move.fl.blocked ) && TryJumpEdgeJK3( move.moveDest, move.goalEntity.GetEntity( ) ) ) {
			return;
		}
		// Both patrols notice the nearby player behind them before the
		// ordinary extended enemy scan. Only Academy opens with a howl.
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player && player->health > 0 && !player->fl.notarget && !player->IsHidden( ) && !player->noclip &&
			 player->team != team &&
			 jkx::HowlerNoticesPlayer(
				 ( player->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) ) ) {
			SetEnemy( player );
		}
		if ( CheckEnemySP( ) && academy ) {
			Attack( 0, true );
			return;
		}
	}
	if ( academy && !jkx::TimerDone( spawnArgs, "standing", now ) ) {
		Gait( "idle" );
	} else {
		Gait( move.fl.moving ? ( academy && jkx::TimerDone( spawnArgs, "running", now ) ? "walk" : "run" ) : "idle" );
	}
}

stateResult_t jkxHowler::State_Howler( const stateParms_t &parms ) {
	const bool academy = AcademyBehavior( );
	if ( ( !academy && ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 ) ) || aifl.scripted ||
		 CinematicOwnsBehavior( ) ) {
		return State_DefaultCombat( parms );
	}
	const int now = gameLocal.time;
	if ( health <= 0 || IsFrozenSolid( ) || now < spawnArgs.GetInt( "howlerThink" ) ) {
		return SRESULT_WAIT;
	}
	move.fl.allowAnimMove = true;
	spawnArgs.SetInt( "howlerThink", now + 100 );
	if ( academy ) {
		if ( !jkx::TimerDone( spawnArgs, "attacking", now ) ) {
			Attack( 0 );
			return SRESULT_WAIT;
		}
		if ( !jkx::TimerDone( spawnArgs, "takingPain", now ) || jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ||
			 UpdateJumpEdgeJK3( ) ) {
			return SRESULT_WAIT;
		}
	}
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		// Academy immediately looks for a better opponent but keeps the
		// corpse of the old one until it loses interest or the body goes.
		spawnArgs.Delete( "lookForNewEnemy" );
		const int death = enemy.ent->spawnArgs.GetInt( "deathTime" );
		if ( !academy || !death || !jkx::HowlerRetainJK3SP( now, death, Draw( 10000, 15000 ) ) ) {
			ClearEnemy( true );
		}
	}
	if ( !enemy.ent ) {
		Patrol( academy );
	} else if ( academy ) {
		return CombatJK3( now );
	} else {
		CombatJK2( );
	}
	return SRESULT_WAIT;
}

bool jkxHowler::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	const bool academy = AcademyBehavior( );
	if ( !academy && ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 ) ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	if ( !jkx::HowlerInterrupt( academy, spawnArgs.GetBool( "berserk" ), damage ) ) {
		return false;
	}
	const bool result = jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	if ( health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ) {
		return result;
	}
	const int now = gameLocal.time;
	spawnArgs.Delete( "attacking" );
	spawnArgs.Delete( "howlerBackStep" );
	if ( academy ) {
		spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression", "3" ) + damage );
		StopHowl( );
	}
	if ( spawnArgs.FindKey( "lastPathYaw" ) ) {
		move.current_yaw = spawnArgs.GetFloat( "lastPathYaw" );
		move.ideal_yaw	 = move.current_yaw;
		move.turnVel	 = 0;
		viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	}
	StopMove( MOVE_STATUS_DONE );
	const int pain = animator.GetAnim( "pain" );
	if ( pain ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, pain, now, 0 );
	}
	if ( !academy ) {
		spawnArgs.SetInt( "takingPain", now + jkx::HOWLER_PAIN_HOLD );
		return true;
	}
	spawnArgs.SetInt( "takingPain", now + ( pain ? animator.AnimLength( pain ) : 0 ) );
	if ( health <= 10 ) {
		if ( Draw( 0, 1 ) ) {
			spawnArgs.SetBool( "berserk", true );
		} else {
			spawnArgs.SetBool( "howlerFleeing", true );
			spawnArgs.SetInt( "flee", now + Draw( 10000, 30000 ) );
		}
	} else if ( Draw( 0, spawnArgs.GetInt( "health" ) ) > health ) {
		// Howler_Pain replaces the entire previous gait, even when the
		// pain animation ends before the old standing deadline.
		spawnArgs.SetInt( "standing", 0 );
		spawnArgs.SetInt( "running", 0 );
		spawnArgs.SetInt( "walking", 0 );
		spawnArgs.SetInt( "retreating", now + Draw( 1000, 5000 ) );
	} else {
		spawnArgs.SetInt( "standing", 0 );
		spawnArgs.SetInt( "walking", 0 );
		spawnArgs.SetInt( "running", spawnArgs.GetInt( "takingPain" ) + Draw( 3000, 6000 ) );
		spawnArgs.SetInt( "retreating", 0 );
	}
	return result;
}
