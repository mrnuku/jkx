// Both campaign AI_MineMonster implementations use the same timed bites.
// Patrol in Outcast consumes one additional draw while standing still.
#include "../../../Game_local.h"
#include "../../../ai/AI_Manager.h"
#include "MineMonster.h"
#include "MineMonsterPolicy.h"
#include "../../gamesys/Timer.h"
#include "../../OutcastRandom.h"
#include "../../weapon/SaberBlade.h"

CLASS_DECLARATION( jkxNPC, jkxMineMonster )
END_CLASS

CLASS_STATES_DECLARATION( jkxMineMonster )
STATE( "State_Combat", jkxMineMonster::State_MineMonster )
END_CLASS_STATES

bool jkxMineMonster::MineBehavior( ) const {
	if ( gameLocal.isMultiplayer || team != AITEAM_STROGG || aifl.scripted || CinematicOwnsBehavior( ) ||
		 ForcedMarch( ) || spawnArgs.GetBool( "temporarySearch" ) ) {
		return false;
	}
	const char *state = spawnArgs.GetString( "behavior", "bs_default" );
	return !idStr::Icmp( state, "bs_default" ) || !idStr::Icmp( state, "bs_stand_guard" ) ||
		   !idStr::Icmp( state, "bs_patrol" ) || !idStr::Icmp( state, "bs_stand_and_shoot" ) ||
		   !idStr::Icmp( state, "bs_hunt_and_kill" );
}

bool jkxMineMonster::CheckActions( ) {
	return !MineBehavior( ) && jkxNPC::CheckActions( );
}

bool jkxMineMonster::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isMultiplayer ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	PlayPainSound( damage );
	if ( !jkx::MineInterruptSP( damage ) ) {
		return false;
	}
	// The two releases remove "attacking1_dmg" and "attacking2_dmg".
	// Their real attack1_dmg / attack2_dmg timers survive the interruption.
	spawnArgs.Delete( "attacking" );
	spawnArgs.SetInt( "takingPain", gameLocal.time + 1350 );
	spawnArgs.SetBool( "mineWaiting", true );
	move.current_yaw = spawnArgs.GetFloat( "lastPathYaw" );
	move.ideal_yaw	 = move.current_yaw;
	viewAxis		 = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	const int clip	 = animator.GetAnim( "BOTH_PAIN1" );
	if ( clip ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
	return true;
}

void jkxMineMonster::Patrol( ) {
	const bool goal = move.fl.moving && move.goalEntity;
	if ( goal && !move.fl.noRun ) {
		move.fl.idealRunning = true;
	}
	if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
		return;
	}
	spawnArgs.Delete( "mineWaiting" );
	if ( !goal && GetGameTitle( ) == jkx::GAME_JK2 && jkx::TimerDone( spawnArgs, "patrolTime", gameLocal.time ) ) {
		const float delay = jk2::RandomFloat( gameLocal.random, -1.0f, 1.0f ) * 5000 + 5000;
		spawnArgs.SetInt( "patrolTime", gameLocal.time + static_cast<int>( delay ) );
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player && player->health > 0 && player->GetInstance( ) == GetInstance( ) &&
		 jkx::MineSensePlayerSP(
			 ( jkx::OutcastActorOrigin( *player ) - jkx::OutcastActorOrigin( *this ) ).LengthSqr( ) ) ) {
		SetEnemy( player );
	}
	CheckEnemySP( true );
}

void jkxMineMonster::TryDamage( int damage ) {
	if ( !enemy.ent ) {
		return;
	}
	// Raven intentionally traces from the body origin, not a mouth bolt.
	// An intervening actor or a wall also counts for the bite sound.
	const idVec3 start	 = jkx::OutcastActorOrigin( *this );
	const idVec3 forward = idAngles( lookAng.pitch, move.current_yaw, 0 ).ToForward( );
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, start, start + forward * 54, MASK_SHOT_BOUNDINGBOX, this );
	const bool contact = trace.fraction < 1;
	if ( contact ) {
		idEntity *hit = gameLocal.GetTraceEntity( trace );
		if ( hit && hit->fl.takedamage ) {
			hit->Damage( this, this, forward, "damage_mine_bite", damage, INVALID_JOINT );
		}
	}
	const int index = 1 + jk2::RandomInteger( gameLocal.random, 4 );
	StartSound( va( contact ? "snd_bite%d" : "snd_miss%d", index ), SND_CHANNEL_VOICE, 0, false, NULL );
}

static float MineAttackRoll( ) {
	return jk2::RandomFloat( gameLocal.random, 0, 1 );
}

void jkxMineMonster::Attack( float height ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		const jkx::mineAttack_t attack = jkx::MineAttackSP( height, MineAttackRoll );
		spawnArgs.SetInt( "attacking", now + attack.duration );
		const int clip = animator.GetAnim( attack.animation );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_ALL, clip, now, 0 );
		}
		spawnArgs.SetInt( attack.damage == 5 ? "attack1_dmg" : "attack2_dmg", now + attack.impact );
	} else if ( jkx::TimerDone2( spawnArgs, "attack1_dmg", now, true ) ) {
		TryDamage( 5 );
	} else if ( jkx::TimerDone2( spawnArgs, "attack2_dmg", now, true ) ) {
		TryDamage( 10 );
	}
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
}

void jkxMineMonster::Combat( ) {
	idEntity	*target = enemy.ent.GetEntity( );
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	const bool	 actor	= target->IsType( idActor::Type );
	const idVec3 goal =
		actor ? jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) ) : target->GetPhysics( )->GetOrigin( );
	const bool visible = actor ? TargetVisibleSP( *static_cast<idActor *>( target ), false ) : enemy.fl.visible;
	// MAX_DISTANCE is the goal threshold. The shorter bite range still
	// requires closing the last gap after that navigation goal is reached.
	if ( !visible || ( move.fl.moving && move.goalEntity &&
					   ( move.goalEntity != target || ( goal - origin ).LengthSqr( ) > 128 * 128 ) ) ) {
		MoveToEnemy( );
		return;
	}
	const int  now	   = gameLocal.time;
	const bool waiting = spawnArgs.GetBool( "mineWaiting" );
	FaceEnemy( );
	if ( jkx::MineAdvanceSP( origin.Dist2XY( goal ), waiting, jkx::TimerDone( spawnArgs, "attacking", now ) ) ) {
		if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
			spawnArgs.Delete( "mineWaiting" );
		} else if ( !waiting ) {
			MoveToEnemy( );
		}
	} else {
		Attack( goal.z - origin.z );
	}
}

stateResult_t jkxMineMonster::State_MineMonster( const stateParms_t &parms ) {
	if ( !MineBehavior( ) ) {
		return State_DefaultCombat( parms );
	}
	if ( !parms.stage ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
		return SRESULT_STAGE( 1 );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "mineThink" ) || IsFrozenSolid( ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.SetInt( "mineThink", gameLocal.time + 100 );
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		ClearEnemy( );
	}
	if ( enemy.ent ) {
		Combat( );
	} else {
		Patrol( );
	}
	return SRESULT_WAIT;
}
