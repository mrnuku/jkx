#include "../../../Game_local.h"
#include "Howler.h"
#include "BoltPolicy.h"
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

void jkxHowler::TryDamage( bool tongue, int damage ) {
	idVec3 start	 = physicsObj.GetAbsBounds( ).GetCenter( );
	idVec3 direction = viewAxis[ 0 ];
	idVec3 end		 = start + direction * 108.0f;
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
		if ( hit && hit->fl.takedamage && !hit->IsType( Type ) ) {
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

void jkxHowler::StopHowl( ) {
	if ( spawnArgs.GetInt( "sonicEnd" ) ) {
		StopEffect( "fx_sonic" );
		spawnArgs.Delete( "sonicEnd" );
	}
	if ( spawnArgs.GetBool( "howling" ) ) {
		StopSound( SND_CHANNEL_VOICE, false );
		spawnArgs.SetBool( "howling", false );
	}
}

void jkxHowler::Think( ) {
	if ( spawnArgs.GetInt( "jumpBackupTime" ) &&
		 ( !enemy.ent || enemy.ent->health <= 0 || health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
		   IsFrozenSolid( ) || !jkx::TimerDone( spawnArgs, "takingPain", gameLocal.time ) ) ) {
		spawnArgs.Delete( "jumpBackupTime" );
		spawnArgs.Delete( "jumpBackupTarget" );
		if ( !aifl.scripted && move.moveCommand == MOVE_OUT_OF_RANGE ) {
			StopMove( MOVE_STATUS_DONE );
		}
	}
	const int end = spawnArgs.GetInt( "sonicEnd" );
	if ( end && gameLocal.time >= end ) {
		StopEffect( "fx_sonic" );
		spawnArgs.Delete( "sonicEnd" );
	}
	if ( spawnArgs.GetBool( "howling" ) && ( health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ||
											 gameLocal.time >= spawnArgs.GetInt( "attackEnd" ) ) ) {
		// The death state has already replaced the voice channel.
		if ( health <= 0 ) {
			spawnArgs.SetBool( "howling", false );
		}
		StopHowl( );
	}
	jkxNPC::Think( );
}

void jkxHowler::PlayPainSound( int damage ) {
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
		const jointHandle_t tongue = animator.GetJointHandle( "Tongue01" );
		const bool			fx	   = tongue != INVALID_JOINT && PlayEffect( "fx_sonic", tongue, true ) != NULL;
		spawnArgs.SetInt( "sonicEnd", gameLocal.time + 4750 );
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
		if ( !start || !hold ) {
			continue;
		}
		const idAnimBlend *torso   = body->CurrentAnim( ANIMCHANNEL_TORSO );
		const bool		   ongoing = torso->AnimNum( ) == start || torso->AnimNum( ) == hold;
		if ( ongoing && now < victim.spawnArgs.GetInt( "sonicPainUntil" ) - 100 ) {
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
			physicsObj.SetLinearVelocity( viewAxis[ 0 ] * ( distance * 3 ) + idVec3( 0, 0, 200 ) );
		}
		const int end = now + animator.AnimLength( anim );
		spawnArgs.SetInt( "howlerAttack", attack );
		spawnArgs.SetInt( "attackStart", now );
		spawnArgs.SetInt( "attackEnd", end );
		spawnArgs.SetInt( "attacking", end + ( spawnArgs.GetBool( "berserk" ) ? 0 : Draw( 0, 1500 ) ) );
		spawnArgs.SetBool( "howling", false );
		spawnArgs.SetInt( "standing", 0 );
		spawnArgs.SetInt( "walking", 0 );
		spawnArgs.SetInt( "running", end + 5000 );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "HOWLER_ATTACK actor=%s clip=%s distance=%.1f end=%d\n", GetName( ), clip, distance,
							  end );
		}
	}
	const int elapsed = now - spawnArgs.GetInt( "attackStart" );
	const int left	  = spawnArgs.GetInt( "attackEnd" ) - now;
	const int attack  = spawnArgs.GetInt( "howlerAttack" );
	const int damage  = spawnArgs.GetBool( "berserk" ) ? 5 : 2;
	if ( left <= 0 ) {
		Gait( "idle" );
	} else if ( attack == 1 && elapsed >= 800 && left > 650 ) {
		TryDamage( false, damage );
	} else if ( attack == 2 && elapsed >= 550 && left > 350 ) {
		TryDamage( true, damage );
	} else if ( attack == 3 && elapsed >= 950 && left > 1800 ) {
		Howl( );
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
	const float		 radius			 = 1.5f * ( physicsObj.GetBounds( )[ 1 ].x + target->GetBounds( )[ 1 ].x );
	const idVec3	 start			 = physicsObj.GetOrigin( );
	const float		 gravity		 = physicsObj.GetGravity( ).z;
	int				 side			 = spawnArgs.GetInt( "jumpSide" );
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
	if ( aifl.scripted || !move.fl.moving || !CanMove( ) ) {
		jkxNPC::ApplyScriptMoveSpeed( delta );
		return;
	}
	// The Howler's GLA locomotion clips run in place. Follow Q4's steering result.
	idVec3 direction = move.seekPos - physicsObj.GetOrigin( );
	direction.z		 = 0;
	direction.Normalize( );
	const bool walk = jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) &&
					  ( !enemy.ent || !jkx::TimerDone( spawnArgs, "retreating", gameLocal.time ) ||
						!jkx::TimerDone( spawnArgs, "walking", gameLocal.time ) );
	delta = direction * ( spawnArgs.GetFloat( walk ? "walk_speed" : "run_speed" ) * MS2SEC( gameLocal.msec ) );
}

stateResult_t jkxHowler::State_Howler( const stateParms_t &parms ) {
	if ( !AcademyBehavior( ) || aifl.scripted || CinematicOwnsBehavior( ) ) {
		return State_DefaultCombat( parms );
	}
	const int now = gameLocal.time;
	if ( health <= 0 || IsFrozenSolid( ) || !jkx::TimerDone( spawnArgs, "takingPain", now ) ) {
		return SRESULT_WAIT;
	}
	move.fl.allowAnimMove = true;
	if ( now < spawnArgs.GetInt( "howlerThink" ) ) {
		return SRESULT_WAIT;
	}
	spawnArgs.SetInt( "howlerThink", now + 100 );
	SpeakHowler( );
	if ( !jkx::TimerDone( spawnArgs, "attacking", now ) ) {
		Attack( 0 );
		return SRESULT_WAIT;
	}
	if ( jkx::TimerDone2( spawnArgs, "takingPain", now, true ) ) {
		return SRESULT_WAIT;
	}
	if ( enemy.ent && enemy.ent->health <= 0 ) {
		ClearEnemy( true );
	}
	if ( !enemy.ent ) {
		if ( jkx::TimerDone( spawnArgs, "aggressionDecay", now ) && spawnArgs.GetInt( "aggression", "3" ) > 0 ) {
			spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression", "3" ) - 1 );
			spawnArgs.SetInt( "aggressionDecay", now + 200 );
		}
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && !combat.fl.ignoreEnemies ) {
			// Howler_Patrol notices a nearby player even behind the animal.
			idPlayer *player = gameLocal.GetLocalPlayer( );
			if ( player && player->health > 0 && !player->fl.notarget && !player->IsHidden( ) && !player->noclip &&
				 player->team != team &&
				 ( player->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) < Square( 256.0f ) ) {
				SetEnemy( player );
			}
			CheckForEnemy( true, false );
			if ( enemy.ent ) {
				Attack( 0, true );
				return SRESULT_WAIT;
			}
		}
		Gait( move.fl.moving ? "walk" : "idle" );
		return SRESULT_WAIT;
	}
	const idVec3 offset	  = enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	const int	 backup	  = spawnArgs.GetInt( "jumpBackupTime" );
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
	const float	 distance = offset.ToVec2( ).Length( );
	const bool	 visible  = CanSee( enemy.ent, false );
	if ( jkx::TimerDone( spawnArgs, "aggressionDecay", now ) ) {
		spawnArgs.SetInt( "aggression", Max( 0, spawnArgs.GetInt( "aggression", "3" ) - 1 ) );
		spawnArgs.SetInt( "aggressionDecay", now + 500 );
	}
	if ( !jkx::TimerDone( spawnArgs, "flee", now ) || !jkx::TimerDone( spawnArgs, "retreating", now ) ) {
		if ( distance < 300 && move.moveCommand != MOVE_OUT_OF_RANGE && !MoveOutOfRange( enemy.ent, 300, 128 ) ) {
			spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression" ) + 3 );
		}
		Gait( move.fl.moving ? ( !jkx::TimerDone( spawnArgs, "flee", now ) ? "run" : "walk" ) : "idle" );
		return SRESULT_WAIT;
	}
	// Raven's NPC_BSHowler_Default distinguishes a failed escape from a respite.
	// If the enemy is still in sight when flight ends, the Howler turns berserk.
	if ( spawnArgs.GetInt( "flee" ) ) {
		spawnArgs.SetBool( "berserk", visible );
		if ( !visible ) {
			spawnArgs.SetInt( "standing", now + Draw( 3000, 10000 ) );
			StopMove( MOVE_STATUS_DONE );
		}
		spawnArgs.Delete( "flee" );
	}
	if ( !spawnArgs.GetBool( "berserk" ) && spawnArgs.GetInt( "aggression" ) >= Draw( 75, 125 ) ) {
		spawnArgs.SetBool( "berserk", true );
	}
	if ( !physicsObj.OnGround( ) ) {
		if ( animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) == animator.GetAnim( "jump" ) ) {
			TryDamage( false, 10 );
		}
		return SRESULT_WAIT;
	}
	if ( visible && distance <= ( EnemyDown( ) ? 54 : 128 ) ) {
		TurnToward( enemy.ent->GetPhysics( )->GetOrigin( ) );
		Attack( distance );
	} else {
		if ( !jkx::TimerDone( spawnArgs, "standing", now ) ) {
			Gait( "idle" );
			return SRESULT_WAIT;
		}
		const bool berserk	  = spawnArgs.GetBool( "berserk" );
		const int  current	  = animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( );
		const bool wasWalking = move.fl.moving && current == animator.GetAnim( "walk" );
		const bool wasRunning = move.fl.moving && current == animator.GetAnim( "run" );
		if ( !berserk && jkx::TimerDone( spawnArgs, "walking", now ) && jkx::TimerDone( spawnArgs, "running", now ) ) {
			// NPC_BSHowler_Default uses the previous movement command. Only a
			// stationary start rolls the initial gait again.
			if ( wasWalking || wasRunning ) {
				if ( !Draw( 0, wasWalking ? 5 : 8 ) && offset.LengthSqr( ) >= 128 * 128 ) {
					spawnArgs.SetInt( "standing", now + Draw( 2000, 6000 ) );
					StopMove( MOVE_STATUS_DONE );
					Gait( "idle" );
					return SRESULT_WAIT;
				}
				if ( wasWalking ) {
					spawnArgs.SetInt( "running", now + Draw( 4000, 20000 ) );
				} else {
					spawnArgs.SetInt( "walking", now + Draw( 3000, 10000 ) );
				}
			} else if ( Draw( 0, 2 ) ) {
				spawnArgs.SetInt( "walking", now + Draw( 4000, 8000 ) );
			} else {
				spawnArgs.SetInt( "running", now + Draw( 2500, 5000 ) );
			}
		}
		const bool randomJump = !Draw( 0, visible ? 30 : berserk ? 3 : 10 );
		if ( ( randomJump || move.fl.blocked ) && TryJump( offset ) ) {
			return SRESULT_WAIT;
		}
		if ( !MoveToEnemy( ) ) {
			if ( randomJump || !TryJump( offset ) ) {
				Gait( "idle" );
			}
			return SRESULT_WAIT;
		}
		Gait( !jkx::TimerDone( spawnArgs, "walking", now ) ? "walk" : "run" );
	}
	return SRESULT_WAIT;
}

bool jkxHowler::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( spawnArgs.GetBool( "berserk" ) ) {
		return false;
	}
	const bool result = jkxNPC::Pain( inflictor, attacker, damage, dir, location );
	if ( health <= 0 || aifl.scripted || CinematicOwnsBehavior( ) ) {
		return result;
	}
	const int now = gameLocal.time;
	spawnArgs.SetInt( "aggression", spawnArgs.GetInt( "aggression", "3" ) + damage );
	spawnArgs.Delete( "attacking" );
	StopHowl( );
	StopMove( MOVE_STATUS_DONE );
	const int pain = animator.GetAnim( "pain" );
	animator.PlayAnim( ANIMCHANNEL_ALL, pain, now, 0 );
	spawnArgs.SetInt( "takingPain", now + animator.AnimLength( pain ) );
	if ( health <= 10 ) {
		if ( Draw( 0, 1 ) ) {
			spawnArgs.SetBool( "berserk", true );
		} else {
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
		spawnArgs.SetInt( "running", now + animator.AnimLength( pain ) + Draw( 3000, 6000 ) );
		spawnArgs.SetInt( "retreating", 0 );
	}
	return result;
}
