#include "../../../Game_local.h"
#include "Howler.h"
#include "BoltPolicy.h"
#include "EffectLoop.inl"
#include "../../ai/HowlerPolicy.h"
#include "../../ai/AlertEvents.h"
#include "../../combat/BoltRange.h"
#include "../../weapon/SaberBlade.h"
#include "../../sp/ai/NavigationJump.h"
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

void jkxHowler::SpeakHowler( ) {
	const int now = gameLocal.time;
	if ( !jkx::TimerDone( spawnArgs, "speaking", now ) || spawnArgs.GetBool( "howling" ) ) {
		return;
	}
	const bool fleeing = !jkx::TimerDone( spawnArgs, "flee", now );
	const bool hiss =
		enemy.ent ? !jkx::TimerDone( spawnArgs, "standing", now ) || !jkx::TimerDone( spawnArgs, "retreating", now )
				  : !Draw( 0, 3 );
	const bool talk	 = !enemy.ent || fleeing || !jkx::TimerDone( spawnArgs, "walking", now );
	const bool rapid = fleeing || spawnArgs.GetBool( "berserk" );
	StartSound( hiss ? "snd_hiss" : talk ? "snd_talk" : "snd_yell", SND_CHANNEL_VOICE, 0, false, NULL );
	const int delay = !enemy.ent ? Draw( 4000, 12000 ) : rapid ? Draw( 1000, 4000 ) : Draw( 3000, 8000 );
	spawnArgs.SetInt( "speaking", now + delay );
}

bool jkxHowler::SonicPulse( ) {
	if ( !jkx::BoltPulseJK3SP( spawnArgs, "sonicEnd", "sonicNext", 300 ) ) {
		return false;
	}
	const jointHandle_t tongue = animator.GetJointHandle( "Tongue01" );
	return tongue != INVALID_JOINT && PlayEffect( "fx_sonic", tongue, false ) != NULL;
}

void jkxHowler::StopHowl( ) {
	jkx::StopBoltLoopJK3SP( spawnArgs, "sonicEnd", "sonicNext" );
	if ( spawnArgs.GetBool( "howling" ) ) {
		StopSound( SND_CHANNEL_VOICE, false );
		spawnArgs.SetBool( "howling", false );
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

void jkxHowler::Howl( ) {
	// Howler_Howl asks for handLBolt, left at -1 on this non-humanoid
	// rig. G2API_GetBoltMatrix returns the actor's origin for an invalid
	// bolt. Only the sonic effect and player shake use the tongue base.
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	jkx::AddAlertEvent( *this, origin, 512, jkx::alertLevel_t::DANGER, jkx::alertType_t::SOUND );
	if ( !spawnArgs.GetBool( "howling" ) ) {
		spawnArgs.SetInt( "sonicEnd", gameLocal.time + 4750 );
		spawnArgs.Delete( "sonicNext" );
		const bool fx	  = SonicPulse( );
		int		   length = 0;
		const bool sound  = StartSound( "snd_howl", SND_CHANNEL_VOICE, 0, false, &length );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "HOWLER_HOWL actor=%s fx=%d sound=%d length=%d\n", GetName( ), int( fx ), int( sound ),
							  length );
		}
		spawnArgs.SetBool( "howling", true );
	}
	const float radius = ( spawnArgs.GetInt( "spawnflags" ) & 1 ) ? 256.0f : 128.0f;
	idEntity   *targets[ 128 ];
	const int	count = jkx::GetEntsNearBolt( *this, origin, radius, targets );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = targets[ i ];
		if ( !target->IsType( idActor::Type ) || target->IsType( Type ) || target->health <= 0 ) {
			continue;
		}
		const float distance = ( jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) ) - origin ).LengthSqr( );
		if ( distance > radius * radius ) {
			continue;
		}
		if ( jkx::HowlerDamageRange( distance, radius ) &&
			 Draw( 0, idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ) ) {
			target->Damage( this, this, vec3_origin, "damage_howler", 1, INVALID_JOINT );
		}
		idActor	   &victim = *static_cast<idActor *>( target );
		idAnimator *body   = victim.GetAnimator( );
		const char *type   = victim.spawnArgs.GetString( "npc_class" );
		const int	now	   = gameLocal.time;
		if ( victim.health <= 0 || !idStr::Icmp( type, "rancor" ) || !idStr::Icmp( type, "atst" ) ||
			 jk2::InKnockdown( *body->CurrentAnim( ANIMCHANNEL_LEGS ), now ) ) {
			continue;
		}
		const int start = body->GetAnim( "BOTH_SONICPAIN_START" );
		const int hold	= body->GetAnim( "BOTH_SONICPAIN_HOLD" );
		if ( !start ) {
			continue;
		}
		const idAnimBlend *torso   = body->CurrentAnim( ANIMCHANNEL_TORSO );
		const bool		   ongoing = torso->AnimNum( ) == start || torso->AnimNum( ) == hold;
		if ( ongoing && ( !hold || now < victim.spawnArgs.GetInt( "sonicPainUntil" ) - 100 ) ) {
			continue;
		}
		const int clip	= ongoing ? hold : start;
		const int until = now + body->AnimLength( clip ) + 100;
		body->PlayAnim( ANIMCHANNEL_TORSO, clip, now, 60 );
		if ( victim.GetPhysics( )->HasGroundContacts( ) ) {
			body->PlayAnim( ANIMCHANNEL_LEGS, clip, now, 60 );
		}
		victim.spawnArgs.SetInt( "sonicPainUntil", until );
		if ( victim.IsType( jkxNPC::Type ) ) {
			victim.spawnArgs.SetInt( "attackDelay", Max( until, victim.spawnArgs.GetInt( "attackDelay" ) ) );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "HOWLER_SONIC victim=%s clip=%s until=%d\n", victim.GetName( ),
							  body->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), until );
		}
	}
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	idVec3	  tongue;
	if ( viewer && jkx::GetBoltPosition( *this, NULL, "Tongue01", tongue ) ) {
		const float distance = ( jkx::OutcastActorOrigin( *viewer ) - tongue ).Length( );
		if ( distance < 256.0f ) {
			viewer->playerView.StartCameraShake( jkx::HowlerShake( distance ), 200 );
		}
	}
}

void jkxHowler::Attack( float distance, bool howl ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		StopMove( MOVE_STATUS_DONE );
		const int	attack = distance <= 54 && EnemyDown( )	 ? 2
							 : !Draw( 0, 4 ) || howl		 ? 3
							 : distance > 54 && Draw( 0, 1 ) ? 1
															 : 2;
		const char *clip   = attack == 3 ? "howl" : attack == 1 ? "melee_attack" : "tongue";
		const int	anim   = animator.GetAnim( clip );
		if ( !anim ) {
			gameLocal.Warning( "Missing Howler animation %s on %s", clip, GetName( ) );
			return;
		}
		animator.PlayAnim( ANIMCHANNEL_ALL, anim, now, 0 );
		if ( attack == 1 ) {
			idVec3 forward = viewAxis[ 0 ];
			forward.z	   = 0;
			forward.Normalize( );
			physicsObj.SetLinearVelocity( forward * ( distance * 3 ) + idVec3( 0, 0, 200 ) );
		}
		const int end = now + animator.AnimLength( anim );
		spawnArgs.SetInt( "howlerAttack", attack );
		spawnArgs.SetInt( "attackStart", now );
		spawnArgs.SetInt( "attackEnd", end );
		spawnArgs.SetInt( "attacking", end + ( spawnArgs.GetBool( "berserk" ) ? 0 : Draw( 0, 1500 ) ) );
		spawnArgs.SetBool( "howling", false );
		// Berserk attacks leave gait timers alone and can chain immediately.
		if ( !spawnArgs.GetBool( "berserk" ) ) {
			spawnArgs.SetInt( "standing", 0 );
			spawnArgs.SetInt( "walking", 0 );
			spawnArgs.SetInt( "running", end + 5000 );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "HOWLER_ATTACK actor=%s clip=%s distance=%.1f end=%d\n", GetName( ), clip, distance,
							  end );
		}
	}
	const int elapsed = now - spawnArgs.GetInt( "attackStart" );
	const int left	  = spawnArgs.GetInt( "attackEnd" ) - now;
	const int attack  = spawnArgs.GetInt( "howlerAttack" );
	const int damage  = spawnArgs.GetBool( "berserk" ) ? 5 : 2;
	// AI_Howler.cpp stops an attack when an interruption or a restored
	// pose no longer matches. Never damage from a stale motion clock.
	const char *pose = attack == 3 ? "howl" : attack == 1 ? "melee_attack" : "tongue";
	if ( left > 0 && animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != animator.GetAnim( pose ) ) {
		StopHowl( );
		spawnArgs.Delete( "attacking" );
		return;
	}
	if ( left <= 0 ) {
		Gait( "idle" );
	} else if ( jkx::HowlerContactJK3( attack, elapsed, left ) ) {
		if ( attack == 3 ) {
			Howl( );
		} else {
			TryDamage( attack == 2, damage );
		}
	}
	// Howler_Attack retires the old attack after checking its damage window.
	// A replacement can start on the next decision, never on this same tick.
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
}

bool jkxHowler::EnemyDown( ) const {
	idAnimator *other = enemy.ent ? enemy.ent->GetAnimator( ) : NULL;
	return other && jk2::InKnockdown( *other->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time );
}

bool jkxHowler::TryJump( const idVec3 &offset, bool retry ) {
	const int now = gameLocal.time;
	if ( !CanJumpEdgeJK3( ) || spawnArgs.GetBool( "no_acrobatics" ) || !physicsObj.OnGround( ) || InJumpPadFlight( ) ||
		 ( !retry && now < spawnArgs.GetInt( "jumpNextCheckTime" ) ) ) {
		return false;
	}
	if ( !retry ) {
		spawnArgs.SetInt( "jumpNextCheckTime", now + Draw( 1000, jkx::JumpCheckMaxJK3( true ) ) );
	}
	const idPhysics *target = enemy.ent->GetPhysics( );
	if ( !target->HasGroundContacts( ) ||
		 !jkx::JumpInRangeJK3( offset.ToVec2( ).Length( ), offset.z, true, false, true ) ) {
		return false;
	}
	// NPC_TryJump tests the wall before rejecting a short, level jump.
	// Use a routed retreat so backing up cannot blindly carry us over a ledge.
	if ( now >= spawnArgs.GetInt( "jumpBackupDebounce" ) ) {
		idVec3 direction = offset;
		direction.z		 = 0;
		direction.Normalize( );
		const idVec3 center = physicsObj.GetAbsBounds( ).GetCenter( );
		trace_t		 wall;
		gameLocal.TracePoint( this, wall, center, center + direction * 34, physicsObj.GetClipMask( ), this );
		if ( wall.fraction < 1 && wall.c.entityNum != enemy.ent->entityNumber &&
			 MoveOutOfRange( enemy.ent, offset.ToVec2( ).Length( ) + 64, 0 ) ) {
			spawnArgs.SetInt( "jumpBackupTime", now + 1000 );
			spawnArgs.SetInt( "jumpBackupDebounce", now + 5000 );
			spawnArgs.SetInt( "jumpBackupTarget", gameLocal.GetSpawnId( enemy.ent ) );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "HOWLER_BACKUP actor=%s until=%d\n", GetName( ), now + 1000 );
			}
			Gait( "run" );
			return true;
		}
	}
	if ( !jkx::ForceJumpRangeJK3( offset.ToVec2( ).Length( ), offset.z ) ) {
		return false;
	}
	const int anim = animator.GetAnim( "jump" );
	if ( !anim ) {
		return false;
	}

	// Academy NPC_TryJump rotates through eight landing spots to avoid landing on the enemy.
	const float	 radius	 = 1.5f * ( physicsObj.GetBounds( )[ 1 ].x + target->GetBounds( )[ 1 ].x );
	const idVec3 start	 = physicsObj.GetOrigin( );
	const float	 gravity = physicsObj.GetGravity( ).z;
	int			 side	 = spawnArgs.GetInt( "jumpSide" );
	for ( int i = 0; i < 8; ++i ) {
		side			   = jkx::JumpSideJK3( side );
		const idVec3 probe = target->GetOrigin( ) +
							 idVec3( jkx::JumpOffsetXJK3( side ) * radius, jkx::JumpOffsetYJK3( side ) * radius, 0 );
		trace_t floor;
		gameLocal.TraceBounds( this, floor, probe + idVec3( 0, 0, physicsObj.GetMaxStepHeight( ) ),
							   probe - idVec3( 0, 0, 32 ), physicsObj.GetBounds( ), physicsObj.GetClipMask( ), this );
		if ( floor.fraction <= 0 || floor.fraction >= 1 || floor.c.normal.z < 0.7f ||
			 floor.c.entityNum == enemy.ent->entityNumber ) {
			continue;
		}
		const idVec3 goal	  = floor.endpos + idVec3( 0, 0, CM_CLIP_EPSILON );
		const idVec3 delta	  = goal - start;
		const float	 distance = delta.Length( );
		if ( distance < 1 ) {
			continue;
		}
		// NPC_Jump limits travel speed before compensating for gravity. Limiting the
		// resulting launch speed instead can reject even a clear, level chase jump.
		jkx::jumpArcJK3_t arc( distance );
		for ( int attempt = 1; attempt <= 10; ++attempt ) {
			const float travelTime = distance / arc.speed;
			idVec3		velocity   = delta / travelTime;
			velocity.z -= 0.5f * gravity * travelTime;
			if ( velocity.z > 0 &&
				 TestTrajectory( start, goal, velocity.z, gravity, travelTime, start.z + 256,
								 physicsObj.GetClipModel( ), physicsObj.GetClipMask( ), this, NULL, 0 ) ) {
				spawnArgs.SetInt( "jumpSide", side );
				StopMove( MOVE_STATUS_DONE );
				TurnToward( goal );
				animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
				physicsObj.SetLinearVelocity( velocity );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "HOWLER_JUMP actor=%s start=(%s) goal=(%s) velocity=(%s)\n", GetName( ),
									  start.ToString( ), goal.ToString( ), velocity.ToString( ) );
				}
				return true;
			}
			if ( !arc.Next( attempt ) ) {
				break;
			}
		}
	}
	return false;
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

void jkxHowler::SelectGaitJK3( float distanceSquared ) {
	const int now = gameLocal.time;
	if ( !jkx::TimerDone( spawnArgs, "standing", now ) ) {
		return;
	}
	// NPC_BSHowler_Default uses the last movement command. A stationary
	// start needs a destination, while a moving animal may stop to rest.
	const int  current	= animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( );
	const bool walking	= move.fl.moving && current == animator.GetAnim( "walk" );
	const bool running	= move.fl.moving && current == animator.GetAnim( "run" );
	const bool fighting = enemy.ent.GetEntity( ) != NULL;
	if ( walking && jkx::TimerDone( spawnArgs, "walking", now ) ) {
		if ( Draw( 0, fighting ? 5 : 3 ) || ( fighting && distanceSquared < Square( 128.0f ) ) ) {
			spawnArgs.SetInt( "running", now + ( fighting ? Draw( 4000, 20000 ) : Draw( 3000, 6000 ) ) );
		} else {
			spawnArgs.SetInt( "standing", now + ( fighting ? Draw( 2000, 6000 ) : Draw( 2500, 5000 ) ) );
		}
	} else if ( running && jkx::TimerDone( spawnArgs, "running", now ) ) {
		if ( Draw( 0, fighting ? 8 : 2 ) || ( fighting && distanceSquared < Square( 128.0f ) ) ) {
			spawnArgs.SetInt( "walking", now + ( fighting ? Draw( 3000, 10000 ) : Draw( 6000, 15000 ) ) );
		} else {
			spawnArgs.SetInt( "standing", now + ( fighting ? Draw( 2000, 6000 ) : Draw( 4000, 6000 ) ) );
		}
	} else if ( !walking && !running && ( fighting || move.fl.moving ) && jkx::TimerDone( spawnArgs, "walking", now ) &&
				jkx::TimerDone( spawnArgs, "running", now ) ) {
		if ( Draw( 0, 2 ) ) {
			spawnArgs.SetInt( "walking", now + ( fighting ? Draw( 4000, 8000 ) : Draw( 3000, 10000 ) ) );
		} else {
			spawnArgs.SetInt( "running", now + Draw( 2500, 5000 ) );
		}
	}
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

void jkxHowler::RetreatJK3( const idVec3 &offset ) {
	TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
	const float distanceSquared = offset.LengthSqr( );
	bool		safe			= false;
	if ( distanceSquared < Square( 300.0f ) ) {
		// This is a backwards step while facing the threat, not a fleeing
		// route. A blocked animal becomes aggressive three times as fast.
		idVec3		 destination;
		float		 travel;
		const char	*result;
		const idVec3 probe = physicsObj.GetOrigin( ) - viewAxis[ 0 ] * 8.0f;
		safe			   = ProbeGroundMove( probe, NULL, NULL, destination, travel, result );
		if ( safe ) {
			spawnArgs.SetInt( "howlerBackStep", gameLocal.time + 100 );
		}
		spawnArgs.SetInt( "aggression",
						  spawnArgs.GetInt( "aggression" ) + jkx::HowlerRetreatAggressionJK3( distanceSquared, safe ) );
	}
	Gait( safe ? "BOTH_WALKBACK1" : "idle" );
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

stateResult_t jkxHowler::CombatJK3( int now ) {
	idVec3	  offset = enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	const int backup = spawnArgs.GetInt( "jumpBackupTime" );
	if ( backup ) {
		const bool sameTarget = spawnArgs.GetInt( "jumpBackupTarget" ) == gameLocal.GetSpawnId( enemy.ent );
		if ( sameTarget && now < backup && move.moveCommand == MOVE_OUT_OF_RANGE ) {
			TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
			return SRESULT_WAIT;
		}
		spawnArgs.Delete( "jumpBackupTime" );
		spawnArgs.Delete( "jumpBackupTarget" );
		if ( move.moveCommand == MOVE_OUT_OF_RANGE ) {
			StopMove( MOVE_STATUS_DONE );
		}
		if ( sameTarget && physicsObj.OnGround( ) && TryJump( offset, true ) ) {
			return SRESULT_WAIT;
		}
	}
	if ( jkx::TimerDone( spawnArgs, "aggressionDecay", now ) && spawnArgs.GetInt( "aggression", "3" ) > 0 ) {
		spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression", "3" ) - 1 );
		spawnArgs.SetInt( "aggressionDecay", now + 500 );
	}
	if ( !jkx::TimerDone( spawnArgs, "flee", now ) ) {
		UpdateFleeOrder( );
		idEntityPtr<idEntity> goal;
		if ( !enemy.ent || ( goal.SetSpawnId( spawnArgs.GetInt( "fleeGoalEntity" ) ) && goal &&
							 ( goal->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) <
								 Square( goal->spawnArgs.GetFloat( "navgoal_radius", "8" ) ) ) ) {
			return SRESULT_WAIT;
		}
	}
	// Fleeing may have replaced the opponent.
	bool visible = CanSee( enemy.ent, false );
	offset		 = enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	// NPC_BSFlee returns success only on reaching the escape point.
	// If escape failed and the threat remains visible, turn berserk.
	if ( spawnArgs.GetBool( "howlerFleeing" ) ) {
		spawnArgs.SetBool( "berserk", visible );
		if ( !visible ) {
			spawnArgs.SetInt( "standing", now + Draw( 3000, 10000 ) );
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "howlerFleeing" );
	} else if ( !spawnArgs.GetBool( "berserk" ) ) {
		if ( spawnArgs.GetInt( "aggression" ) >= Draw( 75, 125 ) ) {
			spawnArgs.SetBool( "berserk", true );
		} else if ( !jkx::TimerDone( spawnArgs, "retreating", now ) ) {
			RetreatJK3( offset );
			return SRESULT_WAIT;
		} else {
			SelectGaitJK3( offset.LengthSqr( ) );
		}
	}
	if ( jkx::TimerDone( spawnArgs, "lookForNewEnemy", now ) ) {
		// NPC_CheckEnemy is called with setEnemy=false. Keep the current
		// opponent when the scan produces no better candidate.
		idEntity  *other   = !combat.fl.ignoreEnemies && !spawnArgs.GetBool( "locked_enemy" ) &&
									 spawnArgs.GetInt( "mind_trick_until" ) < now
								 ? NearestVisibleEnemy( )
								 : NULL;
		const bool changed = other && other != enemy.ent.GetEntity( ) && SetEnemy( other );
		if ( changed ) {
			visible = CanSee( other, false );
			offset	= other->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
		}
		spawnArgs.SetInt( "lookForNewEnemy", now + ( changed ? Draw( 5000, 15000 ) : Draw( 2000, 5000 ) ) );
	}
	const float distance = offset.ToVec2( ).Length( );
	PursueJK3( offset, distance, visible );
	SpeakHowler( );
	return SRESULT_WAIT;
}

void jkxHowler::PursueJK3( const idVec3 &offset, float distance, bool visible ) {
	const int now = gameLocal.time;
	if ( !physicsObj.OnGround( ) ) {
		const int airborne = animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( );
		if ( airborne && ( airborne == animator.GetAnim( "jump" ) || airborne == animator.GetAnim( "BOTH_INAIR1" ) ) ) {
			TryDamage( false, 10 );
		}
		return;
	}
	if ( visible && distance <= jkx::HowlerReachSP( true, EnemyDown( ) ) ) {
		TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
		Attack( distance );
	} else {
		if ( !jkx::TimerDone( spawnArgs, "standing", now ) ) {
			Gait( "idle" );
			return;
		}
		const bool berserk	  = spawnArgs.GetBool( "berserk" );
		const bool randomJump = !Draw( 0, visible ? 30 : berserk ? 3 : 10 );
		// A random leap replaces the move request even when the arc fails.
		// Do not issue both a second jump attempt and a ground move.
		if ( randomJump || ( move.fl.blocked && now >= spawnArgs.GetInt( "jumpNextCheckTime" ) ) || !MoveToEnemy( ) ) {
			TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
			if ( !TryJump( offset ) ) {
				Gait( "idle" );
			}
			return;
		}
		Gait( !jkx::TimerDone( spawnArgs, "walking", now ) ? "walk" : "run" );
	}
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
