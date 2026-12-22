#include "../../../Game_local.h"
#include "SandCreature.h"
#include "SandPolicy.h"
#include "../../ai/AlertEvents.h"
#include "../../ai/Capture.h"
#include "../../gamesys/Timer.h"
#include "../../weapon/SaberBlade.h"
#include "../../weapon/SpecialContact.h"
#include "../../OutcastRandom.h"

CLASS_DECLARATION( jkxNPC, jkxSandCreature )
END_CLASS
CLASS_STATES_DECLARATION( jkxSandCreature )
STATE( "State_Combat", jkxSandCreature::State_SandCreature )
END_CLASS_STATES

bool jkxSandCreature::Autonomous( ) const {
	return !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !aifl.scripted &&
		   !CinematicOwnsBehavior( ) && !ForcedMarch( );
}

bool jkxSandCreature::CheckActions( ) {
	return !Autonomous( ) && jkxNPC::CheckActions( );
}

void jkxSandCreature::Present( ) {
	// EF_NODRAW only suppresses presentation. idAI::Hide also stops AI movement.
	if ( health > 0 && Autonomous( ) && !spawnArgs.GetBool( "sandVisible" ) ) {
		FreeModelDef( );
		return;
	}
	jkxNPC::Present( );
}

void jkxSandCreature::ApplyScriptMoveSpeed( idVec3 &delta ) const {
	if ( !Autonomous( ) || !move.fl.moving || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	idVec3 direction = move.seekPos - physicsObj.GetOrigin( );
	direction.z		 = 0;
	direction.Normalize( );
	const float speed = spawnArgs.GetFloat( move.fl.idealRunning ? "run_speed" : "walk_speed" );
	delta			  = direction * ( speed * MS2SEC( gameLocal.msec ) );
}

void jkxSandCreature::Shake( float scale, int duration ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( viewer ) {
		const float distance = ( jkx::OutcastActorOrigin( *viewer ) - jkx::OutcastActorOrigin( *this ) ).Length( );
		if ( distance < 256 ) {
			viewer->playerView.StartCameraShake( scale * distance / 128.0f, duration );
		}
	}
}

int jkxSandCreature::Pose( const char *name ) {
	const int clip = animator.GetAnim( name );
	if ( !clip ) {
		return 0;
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	return animator.AnimLength( clip );
}

bool jkxSandCreature::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !Autonomous( ) ) {
		return jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	}
	const bool react = jkx::TimerDone( spawnArgs, "pain", gameLocal.time );
	if ( react ) {
		const int length = Pose( jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_ATTACK2" : "BOTH_ATTACK1" );
		PlayPainSound( jk2::RandomInteger( gameLocal.random, 101 ) );
		spawnArgs.SetInt( "pain", gameLocal.time + length + 500 + jk2::RandomInteger( gameLocal.random, 1501 ) );
		Shake( 1.0f, length );
	}
	// Even a hit during the debounce loses the current vibration.
	ClearEnemy( );
	spawnArgs.Delete( "sandGoal" );
	StopMove( MOVE_STATUS_DONE );
	return react;
}

void jkxSandCreature::PushEnts( ) {
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	idEntity	*nearby[ 128 ];
	const int count = gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( 70 ), MASK_ALL, nearby, 128 );
	for ( int i = 0; i < count; ++i ) {
		if ( nearby[ i ] == this || !nearby[ i ]->IsType( idActor::Type ) ) {
			continue;
		}
		idActor &actor = *static_cast<idActor *>( nearby[ i ] );
		if ( jkx::CapturedJK3( actor ) ) {
			continue;
		}
		idVec3 dir = jkx::OutcastActorOrigin( actor ) - origin;
		if ( jkx::SandPush( dir.Normalize( ) ) ) {
			jkx::ContactThrowSP( actor, dir, 90 );
		}
	}
}

void jkxSandCreature::Strike( idActor &target, bool miss ) {
	const int length = Pose( jk2::RandomInteger( gameLocal.random, 2 ) ? "BOTH_ATTACK2" : "BOTH_ATTACK1" );
	if ( !length ) {
		return;
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "attacking", gameLocal.time + length );
	Shake( 0.75f, length );
	if ( !miss ) {
		CaptureVictimJK3( target, "*mouth" );
		return;
	}
	idVec3 dir = jkx::OutcastActorOrigin( target ) - jkx::OutcastActorOrigin( *this );
	if ( dir.z < 30 ) {
		dir.z = 30;
	}
	const float distance = dir.Normalize( );
	if ( g_skill.GetInteger( ) > 0 && distance < 200 && target.GetPhysics( )->HasGroundContacts( ) ) {
		jkx::ContactThrowSP( target, dir, jkx::SandThrow( distance ) );
		if ( g_skill.GetInteger( ) > 1 && target.health > 0 &&
			 jk2::RandomFloat( gameLocal.random, 50, 150 ) > distance ) {
			StaffKnockdown( target, dir, true, 300, this );
		}
	}
}

void jkxSandCreature::Seek( const idVec3 &pos ) {
	spawnArgs.SetInt( "sandSeen", gameLocal.time );
	spawnArgs.SetVector( "sandGoal", pos );
}

void jkxSandCreature::CheckMovingEnts( ) {
	if ( !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const jkx::alertEvent_t *event =
			jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::MINOR, true, jkx::alertSense_t::SOUND );
		if ( event ) {
			Seek( event->position );
		}
	}
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	idEntity	*nearby[ 128 ];
	const int	 count = gameLocal.EntitiesTouchingBounds(
		this, idBounds( origin ).Expand( spawnArgs.GetFloat( "earshot", "1024" ) ), MASK_ALL, nearby, 128 );
	float	 bestScore = 0;
	idActor *best	   = NULL;
	for ( int i = 0; i < count; ++i ) {
		idEntity *ent = nearby[ i ];
		if ( ent == this || !ent->IsType( idActor::Type ) || ent->fl.notarget || ent->IsHidden( ) ) {
			continue;
		}
		idActor	   &actor = *static_cast<idActor *>( ent );
		const char *kind  = actor.spawnArgs.GetString( "npc_class" );
		if ( actor.health <= 0 || jkx::CapturedJK3( actor ) || actor.GetGroundEntity( ) != gameLocal.world ||
			 !idStr::Icmp( kind, "sand_creature" ) || !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "atst" ) ) {
			continue;
		}
		const float score = jkx::SandScore( actor.GetPhysics( )->GetLinearVelocity( ).LengthSqr( ),
											( jkx::OutcastActorOrigin( actor ) - origin ).LengthSqr( ) );
		if ( score > bestScore ) {
			bestScore = score;
			best	  = &actor;
		}
	}
	if ( best ) {
		Seek( best->GetPhysics( )->GetOrigin( ) );
		SetEnemy( best );
	}
}

void jkxSandCreature::Travel( bool walk ) {
	const idVec3 dest = spawnArgs.GetVector( "sandGoal" );
	if ( !spawnArgs.FindKey( "sandGoal" ) || ( dest - physicsObj.GetOrigin( ) ).LengthSqr( ) < 128 ||
		 !MoveTo( dest ) ) {
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	move.fl.idealRunning = !walk;
	Shake( 0.375f, 250 );
	if ( !spawnArgs.GetBool( "sandSlither" ) ) {
		StartSound( "snd_slither", SND_CHANNEL_BODY, 0, false, NULL );
		spawnArgs.SetBool( "sandSlither", true );
	}
	const int now = gameLocal.time;
	if ( jkx::TimerDone( spawnArgs, "breachDebounce", now ) && jkx::TimerDone( spawnArgs, "breaching", now ) &&
		 !jk2::RandomInteger( gameLocal.random, 11 ) ) {
		trace_t		 trace;
		const idVec3 origin = physicsObj.GetOrigin( );
		gameLocal.TraceBounds( this, trace, origin, origin, physicsObj.GetBounds( ), MASK_MONSTERSOLID, this );
		if ( trace.fraction == 1 ) {
			const int end = now + Pose( "BOTH_WALK2" );
			spawnArgs.SetInt( "breaching", end );
			spawnArgs.SetInt( "breachDebounce", end + jk2::RandomInteger( gameLocal.random, 10001 ) );
		}
	}
}

void jkxSandCreature::Chase( idActor &target ) {
	const int  now	  = gameLocal.time;
	const bool locked = spawnArgs.GetBool( "lockedEnemy" );
	int		   age	  = now - spawnArgs.GetInt( "sandSeen" );
	if ( ( !locked && age > 10000 ) || jkx::CapturedJK3( target ) || target.health <= 0 ) {
		ClearEnemy( );
		StopMove( MOVE_STATUS_DONE );
		return;
	}
	const idVec3 origin			 = jkx::OutcastActorOrigin( *this );
	const float	 distanceSquared = ( jkx::OutcastActorOrigin( target ) - origin ).LengthSqr( );
	const float	 speedSquared	 = target.GetPhysics( )->GetLinearVelocity( ).LengthSqr( );
	if ( locked || ( target.GetGroundEntity( ) == gameLocal.world &&
					 jkx::SandScore( speedSquared, distanceSquared ) >= -37500 && speedSquared > 0 ) ) {
		Seek( target.GetPhysics( )->GetOrigin( ) );
		age = 0;
	}
	if ( age > 5000 ) {
		CheckMovingEnts( );
		if ( enemy.ent.GetEntity( ) != &target ) {
			return;
		}
	}
	// Raven deliberately leaves a two-second gap between chasing and searching.
	if ( jkx::SandChase( age, distanceSquared ) ) {
		Travel( false );
	} else {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !jkx::TimerDone( spawnArgs, "breaching", now ) ) {
		return;
	}
	if ( distanceSquared < 128 ) {
		Strike( target, false );
	} else if ( jkx::SandMiss( distanceSquared ) && jkx::TimerDone( spawnArgs, "missDebounce", now ) &&
				origin != spawnArgs.GetVector( "sandMiss" ) && !jk2::RandomInteger( gameLocal.random, 11 ) &&
				!locked ) {
		Strike( target, true );
		spawnArgs.SetVector( "sandMiss", origin );
		spawnArgs.SetInt( "missDebounce", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
	}
}

void jkxSandCreature::Surface( ) {
	const int  now	  = gameLocal.time;
	const bool breach = !jkx::TimerDone( spawnArgs, "breaching", now );
	const bool visible =
		breach || !jkx::TimerDone( spawnArgs, "attacking", now ) || !jkx::TimerDone( spawnArgs, "pain", now );
	physicsObj.SetContents( breach ? CONTENTS_BODY : 0 );
	physicsObj.SetClipMask( breach ? MASK_MONSTERSOLID : CONTENTS_SOLID | CONTENTS_MONSTERCLIP );
	if ( !breach && jkx::TimerDone( spawnArgs, "speaking", now ) ) {
		StartSound( va( "snd_voice%d", 1 + jk2::RandomInteger( gameLocal.random, 3 ) ), SND_CHANNEL_VOICE, 0, false,
					NULL );
		spawnArgs.SetInt( "speaking", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
	}
	if ( !move.fl.moving && spawnArgs.GetBool( "sandSlither" ) ) {
		StopSound( SND_CHANNEL_BODY, false );
		spawnArgs.Delete( "sandSlither" );
	}
	if ( visible != spawnArgs.GetBool( "sandVisible" ) ) {
		spawnArgs.SetBool( "sandVisible", visible );
		UpdateVisuals( );
	}
	if ( visible ) {
		PushEnts( );
	}
}

stateResult_t jkxSandCreature::State_SandCreature( const stateParms_t &parms ) {
	if ( !Autonomous( ) ) {
		return State_DefaultCombat( parms );
	}
	const int now = gameLocal.time;
	if ( IsFrozenSolid( ) || now < spawnArgs.GetInt( "sandThink" ) ) {
		return SRESULT_WAIT;
	}
	move.fl.allowAnimMove = true;
	spawnArgs.SetInt( "sandThink", now + 100 );
	if ( jkx::TimerDone( spawnArgs, "pain", now ) && jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		idActor *victim = HeldVictimJK3( );
		if ( victim ) {
			ReleaseVictimJK3( );
			ClearEnemy( );
			spawnArgs.Delete( "sandGoal" );
			if ( victim->health > 0 ) {
				victim->Damage( this, this, vec3_origin, "damage_beast_crush", victim->health + 1000, INVALID_JOINT );
			}
			if ( victim->health <= 0 && !victim->IsType( idPlayer::Type ) ) {
				victim->PostEventMS( &EV_Remove, 0 );
			}
		}
		idEntity *target = enemy.ent.GetEntity( );
		if ( target && target->IsType( idActor::Type ) ) {
			Chase( *static_cast<idActor *>( target ) );
		} else {
			CheckMovingEnts( );
			Travel( true );
		}
	}
	Surface( );
	return SRESULT_WAIT;
}
