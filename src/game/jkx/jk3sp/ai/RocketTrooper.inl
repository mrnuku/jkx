// Copyright (C) 2026 JKX
#include "../../weapon/SaberOffense.h"
#include "RocketTrooper.h"
#include "../../jk3/ai/JetPack.h"
#include "EffectLoop.h"
#include "../../ai/ClearPath.h"

// NPC_Spawn starts this profile in flight before acquiring a target.
void jkxStormtrooper::OfficerFlightJK3( ) {
	if ( !spawnArgs.GetInt( "jetPackTime" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "rockettrooper2Officer" ) &&
		 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) && !leader && !aifl.scripted &&
		 !CinematicOwnsBehavior( ) && !ForcedMarch( ) && !IsHidden( ) && health > 0 && FlyStartJK3( 0 ) ) {
		spawnArgs.SetBool( "officerJet", true );
	}
}

// RT_FireDecide runs separately from stormtrooper squad tactics. Even a
// lone airborne trooper can suppress a recently exposed position.
bool jkxStormtrooper::RocketFireJK3( idActor &target ) {
	const int			now				= gameLocal.time;
	const jkx::weapon_t weapon			= jkxWeaponFire::Equipped( *this );
	const float			distanceSquared = ( target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
	bool				alternate		= spawnArgs.GetBool( "alt_fire" );
	if ( jkx::RocketClearAlternateJK3( weapon, alternate, distanceSquared ) ) {
		spawnArgs.SetBool( "alt_fire", false );
		alternate = false;
	}
	if ( weapon == jkx::weapon_t::WP_NONE || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || ProtectedOpponent( &target ) ||
		 !jkx::TimerDone( spawnArgs, "nextAttackDelay", now ) || !jkx::TimerDone( spawnArgs, "flameTime", now ) ||
		 now < spawnArgs.GetInt( "shotTime" ) ) {
		return false;
	}
	const int  id	   = gameLocal.GetSpawnId( &target );
	const bool visible = TargetVisibleSP( target, false );
	if ( visible || SharesPVS( target ) ) {
		spawnArgs.SetInt( "enemyInPVSTime", now );
	}
	const bool cone	  = InInfantryFiringCone( );
	const bool unsafe = visible && !jkx::RocketShotSafe( weapon, alternate, distanceSquared );
	idVec3	   impact = vec3_origin;
	idEntity  *hit	  = NULL;
	bool	   clear  = false;
	if ( visible && !unsafe && cone ) {
		clear = HasRifleShot( target, InfantryMuzzle( jkxWeaponFire::AttackName( weapon ) ), &hit, &impact );
		// The damageable obstruction test also accepts a wounded teammate.
		if ( hit && hit->CanTakeDamage( ) && hit->health < 40 ) {
			clear = true;
		}
		if ( clear ) {
			spawnArgs.SetInt( "clearShotEnemy", id );
			spawnArgs.SetVector( "clearShotPosition", jkx::OutcastActorOrigin( target ) );
		}
	}
	const int delay = spawnArgs.GetInt( "rocketFireDelay" );
	if ( delay ) {
		if ( !clear || spawnArgs.GetInt( "rocketTarget" ) != id ) {
			spawnArgs.Delete( "rocketFireDelay" );
			return false;
		}
		return now >= delay;
	}
	const int seen = Max( enemy.lastVisibleTime, spawnArgs.GetInt( "enemyInPVSTime" ) );
	idVec3	  point;
	if ( !clear ) {
		const bool ally = hit && hit->IsType( idActor::Type ) && static_cast<idActor *>( hit )->team == team;
		if ( !jkx::RocketCoverWindowJK3( unsafe || ally, cone, seen, now ) ||
			 spawnArgs.GetInt( "clearShotEnemy" ) != id || DecisionDelay( 0, 10 ) ) {
			return false;
		}
		const idVec3 muzzle = jk2::ActorHeadSpot( *this );
		if ( impact == vec3_origin ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, muzzle, muzzle + viewAxis[ 0 ] * 8192, MASK_SHOT_BOUNDINGBOX, this );
			impact = trace.endpos;
		}
		const jk2::squad_t *group = jk2::CombatSquad( *this );
		const int			age	  = now - ( group ? Min( seen, group->lastSeenEnemyTime ) : seen );
		point					  = spawnArgs.GetVector( "clearShotPosition" );
		if ( !jkx::RocketCoverImpactJK3( weapon, alternate, age, ( impact - muzzle ).LengthSqr( ),
										 ( impact - point ).LengthSqr( ) ) ) {
			return false;
		}
		TurnToward( point );
	}
	if ( weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER && !alternate &&
		 jkx::RocketHoming( true, DecisionDelay( 0, 6 ) ) ) {
		spawnArgs.SetInt( "rocketFireDelay", now + DecisionDelay( 1000, 3000 ) );
		spawnArgs.SetInt( "rocketTarget", id );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_ROCKET actor=%s lock=%d fire=%d\n", GetName( ), now,
							  spawnArgs.GetInt( "rocketFireDelay" ) );
		}
		return false;
	}
	if ( weapon == jkx::weapon_t::WP_CONCUSSION ) {
		// Unlike rockets, Raven switches on a nonzero draw. This changes
		// the current command only, not the script's preferred fire mode.
		const bool beam = !alternate && jkx::RocketConcussionAltJK3( true, DecisionDelay( 0, 30 ) );
		spawnArgs.SetBool( "rocketConcussionAlt", beam );
		spawnArgs.SetInt( "nextAttackDelay",
						  now + ( beam ? DecisionDelay( 1500, 2500 ) : DecisionDelay( 3000, 5000 ) ) );
	}
	if ( !clear ) {
		spawnArgs.SetVector( "coverFirePoint", point );
		spawnArgs.SetInt( "coverFireEnemy", id );
		spawnArgs.SetInt( "coverFireSightTime", seen );
	}
	return true;
}

// FxSystem::GetOriginAxisFromBolt swaps the first two tag axes. All
// three vertices are posed by Q4, including the weighted exhaust tags.
static void JetEffect( jkxStormtrooper &actor, const char *tag, bool debug ) {
	idVec3 points[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		points[ i ].Zero( );
		for ( int j = 0; j < 4; ++j ) {
			const idStr key	  = va( "bolt_%s_%d_%d", tag, i, j );
			const char *joint = actor.spawnArgs.GetString( key );
			if ( !joint[ 0 ] ) {
				break;
			}
			const jointHandle_t handle = actor.GetAnimator( )->GetJointHandle( joint );
			idVec3				origin;
			idMat3				axis;
			if ( handle == INVALID_JOINT || !actor.GetJointWorldTransform( handle, gameLocal.time, origin, axis ) ) {
				return;
			}
			points[ i ] += ( origin + actor.spawnArgs.GetVector( key + "_offset" ) * axis ) *
						   actor.spawnArgs.GetFloat( key + "_weight" );
		}
	}
	idVec3 side = points[ 0 ] - points[ 2 ];
	if ( !side.Normalize( ) ) {
		return;
	}
	idVec3 forward = points[ 1 ] - points[ 0 ];
	forward -= side * ( forward * side );
	if ( !forward.Normalize( ) ) {
		return;
	}
	const idMat3 axis( forward, side, forward.Cross( side ) );
	if ( gameLocal.PlayEffect( actor.spawnArgs, va( "fx_%s", tag ), points[ 2 ], axis ) && debug ) {
		gameLocal.Printf( "JK3_EXHAUST actor=%s tag=%s origin=%s axis=%s\n", actor.GetName( ), tag,
						  points[ 2 ].ToString( ), forward.ToString( ) );
	}
}

static void StopJetLoopsJK3SP( idDict &args ) {
	args.Delete( "script_jet" );
	args.Delete( "next_jet1" );
	args.Delete( "next_jet2" );
	args.Delete( "jumpJetUntil" );
}

static void RestoreJetLoopsJK3SP( idDict &args ) {
	// Spawn arguments retain each declaration name, weighted tag and timer.
	// A new actor has no saved timers. First Think after Restore replays the
	// existing slots by name without adding a class frame to campaign saves.
	const int stop = args.GetInt( "jumpJetUntil" );
	const int left = args.GetInt( "next_jet1" );
	const int right = args.GetInt( "next_jet2" );
	const int next = left > 0 ? left : right;
	if ( stop && next > 0 ) {
		args.SetInt( "jumpJetUntil", jkx::RestoredLoopStopJK3SP( gameLocal.time, next, stop ) );
	}
	if ( left > 0 ) {
		args.Delete( "next_jet1" );
	}
	if ( right > 0 ) {
		args.Delete( "next_jet2" );
	}
	args.Delete( "next_flamethrower" );
}

static bool JetPulseJK3SP( jkxStormtrooper &actor, const char *tag, int stop, bool debug ) {
	const idStr deadline = va( "next_%s", tag );
	const int interval = actor.spawnArgs.GetInt( va( "bolt_%s_interval", tag ) );
	const int next = actor.spawnArgs.GetInt( deadline );
	const jkx::effectPulseJK3SP_t pulse = jkx::EffectPulseJK3SP( gameLocal.time, interval, next, stop );
	if ( pulse.play ) {
		JetEffect( actor, tag, debug );
	}
	if ( !pulse.next && stop && next >= 0 ) {
		// If two nozzles have different cadences, the first to finish
		// must stay retired until the other gets its final pulse.
		actor.spawnArgs.SetInt( deadline, -1 );
	} else if ( pulse.next && pulse.next != next ) {
		actor.spawnArgs.SetInt( deadline, pulse.next );
	}
	return pulse.next != 0;
}

static void UpdateJetLoopsJK3SP( jkxStormtrooper &actor, bool debug ) {
	const bool scripted = actor.spawnArgs.FindKey( "script_jet" ) != NULL;
	const int  stop		= scripted ? 0 : actor.spawnArgs.GetInt( "jumpJetUntil" );
	if ( scripted ? actor.spawnArgs.GetBool( "script_jet" ) : ( stop || actor.spawnArgs.GetInt( "jetPackTime" ) ) ) {
		const bool left = JetPulseJK3SP( actor, "jet1", stop, debug );
		const bool right = JetPulseJK3SP( actor, "jet2", stop, debug );
		if ( stop && !left && !right ) {
			StopJetLoopsJK3SP( actor.spawnArgs );
		}
	}
	if ( actor.spawnArgs.GetInt( "flameTime" ) ) {
		JetPulseJK3SP( actor, "flamethrower", 0, debug );
	}
}

// Raven AI_RocketTrooper.cpp. Jet ownership is independent of AI path ownership.
bool jkxStormtrooper::FlyStartJK3( int duration ) {
	if ( !jkx::TimerDone( spawnArgs, "jetRecharge", gameLocal.time ) || move.moveType == MOVETYPE_FLY ) {
		return false;
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	const bool	 boba	= !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" );
	// Both jet users borrow Seeker's shot counter. UseFlyMove handles
	// zero gravity while retaining the native up axis for movement.
	spawnArgs.SetInt( "count", 16777216 ); // Q3_INFINITE
	spawnArgs.SetInt( "target_gravity", 0 );
	spawnArgs.SetBool( "custom_gravity", true );
	if ( boba && !duration ) {
		duration = DecisionDelay( 3000, 10000 );
	}
	StopJetLoopsJK3SP( spawnArgs );
	spawnArgs.SetInt( "jetPackTime", jkx::JetDeadlineJK3( boba, gameLocal.time, duration ) );
	spawnArgs.SetBool( "jetAirborne", !physicsObj.OnGround( ) );
	spawnArgs.SetInt( "heightChange", 0 );
	SetMoveType( MOVETYPE_FLY );
	physicsObj.UseFlyMove( true );
	StartSound( "snd_takeoff", SND_CHANNEL_ITEM, 0, false, NULL );
	StartSound( "snd_jet", SND_CHANNEL_BODY, 0, false, NULL );
	// Preserve the impulse of a jump or shove already in progress.
	if ( physicsObj.OnGround( ) && !boba && !legsAnim.GetStateThread( ).CurrentStateIs( "JumpAnim" ) ) {
		idVec3 velocity = physicsObj.GetLinearVelocity( );
		velocity.z		= DecisionDelay( 50, 125 );
		physicsObj.SetLinearVelocity( velocity );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_JET actor=%s start=%d until=%d z=%g\n", GetName( ), gameLocal.time,
						  spawnArgs.GetInt( "jetPackTime" ), origin.z );
	}
	return true;
}

void jkxStormtrooper::RocketeersAvoidDangerousFalls( ) {
	const bool boba = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "bobafett" );
	if ( move.moveType == MOVETYPE_FLY ) {
		spawnArgs.SetInt( "jetPackTime", boba ? gameLocal.time + 2000 : -1 );
		return;
	}
	// PM_RocketeersAvoidDangerousFalls sets a zero-duration timer, then
	// calls JET_FlyStart. Both launchers require TIMER_Done, a strict
	// comparison, so the launch cannot take effect during this tick.
	// Keep the deadline for the next AI update without drawing a duration.
	spawnArgs.SetInt( "jetRecharge", gameLocal.time );
}

void jkxStormtrooper::FlyStopJK3( ) {
	spawnArgs.Delete( "waypointJet" );
	StopJetLoopsJK3SP( spawnArgs );
	spawnArgs.Delete( "jetAirborne" );
	spawnArgs.Delete( "officerJet" );
	spawnArgs.Delete( "jetTargetVisible" );
	spawnArgs.Delete( "jetStrafeTime" );
	spawnArgs.Delete( "jetDecision" );
	spawnArgs.Delete( "jetBackoffDelay" );
	spawnArgs.Delete( "backoffTime" );
	StopSound( SND_CHANNEL_BODY, false );
	// The campaign emits the landing cue even on an interrupted flight.
	StartSound( "snd_land", SND_CHANNEL_ITEM, 0, false, NULL );
	jkx::StopJetTimersJK3( *this );
	if ( move.moveType == MOVETYPE_FLY ) {
		physicsObj.UseFlyMove( false );
		SetMoveType( MOVETYPE_ANIM );
	}
}

bool jkxStormtrooper::JetPackPoseJK3( ) {
	if ( !AcademyBehavior( ) || move.moveType != MOVETYPE_FLY || !spawnArgs.GetInt( "jetPackTime" ) || health <= 0 ||
		 aifl.scripted || CinematicOwnsBehavior( ) || physicsObj.OnGround( ) || move.fl.crouching ||
		 spawnArgs.GetBool( "troopKneel" ) || spawnArgs.FindKey( "specialistClip" ) ) {
		return false;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	return !idStr::Icmp( kind, "rockettrooper" ) || !idStr::Icmp( kind, "bobafett" );
}

stateResult_t jkxStormtrooper::State_JetPack( const stateParms_t &parms ) {
	if ( !JetPackPoseJK3( ) ) {
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", parms.blendFrames );
		return SRESULT_DONE;
	}
	const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( jkx::ForceJumpingAnim( legs->AnimFullName( ) ) ) {
		return SRESULT_WAIT;
	}
	// PM_Footsteps uses yaw alone, even when tracking an enemy above us.
	const idMat3 facing	  = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const idVec3 velocity = physicsObj.GetLinearVelocity( );
	const char	*clip	  = jkx::JetPackAnim( velocity * facing[ 0 ], -( velocity * facing[ 1 ] ) );
	const int	 anim	  = animator.GetAnim( clip );
	if ( !anim ) {
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", parms.blendFrames );
		return SRESULT_DONE;
	}
	// Preserve the authored loop on rocket rigs and Boba's held last frame.
	// An active weapon, pain reaction or flamethrower retains the torso.
	legsAnim.idleAnim = false;
	animator.CycleAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	if ( !aifl.action && !torsoAnim.Disabled( ) && torsoAnim.GetStateThread( ).CurrentStateIs( "Torso_Idle" ) ) {
		torsoAnim.idleAnim = false;
		animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, 0 );
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_JET_POSE actor=%s t=%d legs=%s torso=%s\n", GetName( ), gameLocal.time,
						  animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
						  animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	}
	return SRESULT_WAIT;
}

void jkxStormtrooper::AdjustFlySpeed( idVec3 &velocity ) {
	if ( !spawnArgs.GetInt( "jetPackTime" ) || aifl.scripted || spawnArgs.GetInt( "navgoal_riding_goal" ) ||
		 ( !enemy.ent && move.fl.moving ) ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) {
		idAI::AdjustFlySpeed( velocity );
		// NPC_BSSeeker_Default sends Fett to attack or patrol before
		// Seeker_FollowPlayer's expired-timer descent can run.
		if ( !enemy.ent ) {
			return;
		}
		if ( jkx::TimerDone( spawnArgs, "heightChange", gameLocal.time ) ) {
			const int height = int( enemy.ent->GetPhysics( )->GetBounds( )[ 1 ].z );
			spawnArgs.SetInt( "hoverOffset", DecisionDelay( height / 2, height + 8 ) );
			spawnArgs.SetInt( "heightChange", gameLocal.time + DecisionDelay( 1000, 3000 ) );
		}
		const float diff = enemy.lastKnownPosition.z + spawnArgs.GetInt( "hoverOffset" ) - physicsObj.GetOrigin( ).z;
		velocity.z		 = physicsObj.GetLinearVelocity( ).z * 0.5f;
		if ( idMath::Fabs( diff ) > 20 ) {
			velocity.z += 0.5f * idMath::ClampFloat( -200, 200, diff );
		}
		return;
	}
	// RT_Flying_MaintainHeight runs before RT_Flying_Hunt. Between Raven
	// decisions keep native integration, without resampling the random offset.
	// Keep Q4 obstacle steering on a routed pursuit. A hovering trooper
	// instead coasts on its last impulse, without a second per-frame bob.
	const bool visible = spawnArgs.GetBool( "jetTargetVisible" );
	const int  pushUntil = spawnArgs.GetInt( "forcePushTime" );
	const bool damped	 = jkx::RocketDampedJK3( gameLocal.time, spawnArgs.GetInt( "scriptVelocityUntil" ),
												 spawnArgs.GetInt( "damageMoveUntil" ) );
	if ( enemy.ent && move.moveCommand == MOVE_TO_ENEMY && !visible && !damped &&
		 jkx::RocketHuntControlJK3( gameLocal.time, pushUntil ) ) {
		idAI::AdjustFlySpeed( velocity );
		velocity.z = physicsObj.GetLinearVelocity( ).z;
	} else {
		velocity = physicsObj.GetLinearVelocity( );
	}
	if ( gameLocal.time < spawnArgs.GetInt( "jetDecision" ) ) {
		return;
	}
	spawnArgs.SetInt( "jetDecision", gameLocal.time + 100 );
	const idVec3 delta = enemy.ent ? enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) : vec3_zero;
	if ( jkx::RocketHeightControlJK3( gameLocal.time, pushUntil ) ) {
		// RT_Flying_MaintainHeight softens both SET_VELOCITY and weapon
		// knockback while PMF_TIME_KNOCKBACK lasts. Hunt still gets its turn.
		if ( damped ) {
			velocity *= 0.9f;
		} else {
			RocketMaintainHeightJK3( velocity, delta );
		}
	}
	if ( !jkx::RocketHuntControlJK3( gameLocal.time, pushUntil ) ) {
		spawnArgs.Delete( "jetBackoffDelay" );
		return;
	}
	if ( !enemy.ent ) {
		return;
	}
	const bool	 hunt		= RangedChaseEnabled( ) && !IsHoldingPosition( );
	const bool	 advance	= delta.ToVec2( ).LengthSqr( ) > 256 * 256;
	if ( hunt && visible && gameLocal.time > spawnArgs.GetInt( "jetStrafeTime" ) ) {
		spawnArgs.Delete( "jetBackoffDelay" );
		const bool	 regular = gameLocal.random.RandomFloat( ) > 0.7f || !GetEnemy( )->IsType( idActor::Type );
		const float	 side	 = DecisionDelay( 0, 1 ) ? -1.0f : 1.0f;
		const idVec3 origin	 = jkx::OutcastActorOrigin( *this );
		idVec3		 end	 = origin - viewAxis[ 1 ] * ( 200 * side );
		if ( !regular ) {
			idVec3 eye;
			idMat3 axis;
			static_cast<idActor *>( GetEnemy( ) )->GetViewPos( eye, axis );
			end = jkx::OutcastActorOrigin( *static_cast<idActor *>( GetEnemy( ) ) ) - axis[ 1 ] * ( 400 * side ) +
				  axis[ 0 ] * ( gameLocal.random.CRandomFloat( ) * 25 );
		}
		trace_t path;
		gameLocal.TracePoint( this, path, origin, end, MASK_SOLID, this );
		if ( path.fraction > 0.9f ) {
			const float speed = ( regular ? 60 : 240 ) + jk2::RandomFloat( gameLocal.random, -20, 20 );
			idVec3		dir	  = path.endpos - origin;
			dir.z *= 0.25f;
			const float distance = dir.Normalize( );
			velocity += dir * Min( speed, distance );
			if ( !DecisionDelay( 0, 3 ) ) {
				velocity.z = jkx::RocketLiftJK3( velocity.z, regular );
			}
			spawnArgs.SetInt( "jetStrafeTime",
							  gameLocal.time + jkx::RocketStrafeTimeJK3( regular, gameLocal.random.RandomFloat( ) ) );
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_STRAFE actor=%s regular=%d velocity=%s\n", GetName( ), regular,
								  velocity.ToString( ) );
			}
		}
	} else if ( hunt && ( visible || !advance ) ) {
		idVec3 forward = delta;
		forward.z *= 0.1f;
		const float distance = forward.Normalize( );
		const int	skill	 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
		const float speed	 = 50 + 10 * skill;
		int			delay	 = 0;
		if ( advance && distance < jk2::RandomFloat( gameLocal.random, 256, 3096 ) ) {
			velocity += forward * speed;
		} else if ( distance < jk2::RandomFloat( gameLocal.random, 0, 128 ) ) {
			const bool backing	= !jkx::TimerDone( spawnArgs, "backoffTime", gameLocal.time );
			const int  previous = spawnArgs.GetInt( "jetBackoffDelay" );
			const int  roll = health > 50 && !backing && !previous ? DecisionDelay( 0, 10 + 20 * ( 2 - skill ) ) : 0;
			delay			= jkx::RocketBackoffDelay( health, backing, previous, roll );
			if ( !delay ) {
				spawnArgs.SetInt( "backoffTime", gameLocal.time + DecisionDelay( 2000, 5000 ) );
				velocity -= forward * ( 2 * speed );
				if ( DebugActions( ) ) {
					gameLocal.Printf( "JK3_BACKOFF actor=%s distance=%.1f speed=%.1f\n", GetName( ), distance, speed );
				}
			}
		}
		spawnArgs.SetInt( "jetBackoffDelay", delay );
	} else {
		spawnArgs.Delete( "jetBackoffDelay" );
	}
}

void jkxStormtrooper::RocketMaintainHeightJK3( idVec3 &velocity, const idVec3 &delta ) {
	velocity.x = jkx::RocketFrictionJK3( velocity.x );
	velocity.y = jkx::RocketFrictionJK3( velocity.y );
	if ( !enemy.ent ) {
		velocity.z = jkx::RocketFrictionJK3( velocity.z, 2 );
		return;
	}
	float height = enemy.ent->GetPhysics( )->GetOrigin( ).z;
	if ( !enemy.ent->GetPhysics( )->HasGroundContacts( ) && enemy.ent->spawnArgs.GetBool( "jump_played_cue" ) &&
		 enemy.ent->spawnArgs.FindKey( "jump_start_height" ) ) {
		height = enemy.ent->spawnArgs.GetFloat( "jump_start_height" );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_HOVER_JUMP actor=%s t=%d target=%.1f takeoff=%.1f\n", GetName( ), gameLocal.time,
							  enemy.ent->GetPhysics( )->GetOrigin( ).z, height );
		}
	}
	if ( jkx::TimerDone( spawnArgs, "heightChange", gameLocal.time ) ) {
		spawnArgs.SetInt( "heightChange", gameLocal.time + DecisionDelay( 1000, 3000 ) );
		// Raven's maxs.z is relative to the waist, not the SDK feet origin.
		const float halfHeight = ( enemy.ent->GetPhysics( )->GetBounds( )[ 1 ].z - 24 ) * 0.5f;
		const float diff =
			height + jk2::RandomFloat( gameLocal.random, halfHeight, 2 * halfHeight + 8 ) - physicsObj.GetOrigin( ).z;
		if ( idMath::Fabs( diff ) > 20 ) {
			velocity.z = 0.5f * ( velocity.z + idMath::ClampFloat( -200, 200, diff ) );
		}
		velocity.z *= jk2::RandomFloat( gameLocal.random, 0.85f, 1.25f );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_HOVER actor=%s t=%d until=%d velocity=%.1f\n", GetName( ), gameLocal.time,
							  spawnArgs.GetInt( "heightChange" ), velocity.z );
		}
	} else {
		velocity.z =
			jkx::RocketMaintainHeight( physicsObj.GetOrigin( ).z - height - 64, delta.ToVec2( ).Length( ), velocity.z );
	}
}

// RT_CheckJump / NPC_TryJump. Convert Raven's launch speed to a Q4
// ballistic request. The physics hull has to clear the entire arc.
bool jkxStormtrooper::CheckJetJump( bool rocket, const idVec3 *blockedGoal ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetInt( "jetPackTime" ) || IsHoldingPosition( ) || !RangedChaseEnabled( ) ) {
		return false;
	}
	// Boba_DoSniper and Boba_Flee supply an actual blocked or remembered
	// destination. They do not use RT_CheckJump's combat-point or FOV gates.
	if ( !rocket ) {
		return blockedGoal && TryJumpEdgeJK3( *blockedGoal );
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	idEntity	*jumpPoint = NULL;
	idVec3		 jumpGoal;
	// RT_CheckJump normally tries a clear combat point before jumping
	// at the enemy. Preserve existing orders and let Q4 own reservations.
	if ( !blockedGoal && !move.fl.moving && !spawnArgs.GetInt( "cp_point" ) &&
		 !spawnArgs.FindKey( "squadPointFlags" ) && CanAcceptSquadGoal( ) &&
		 jkx::TimerDone( spawnArgs, "roamTime", now ) && DecisionDelay( 0, 9 ) ) {
		const float horizontal = ( enemy.lastKnownPosition - origin ).ToVec2( ).LengthSqr( );
		spawnArgs.SetInt( "squadPointFlags", jkx::RocketPointFlagsJK3( horizontal ) );
		const bool assigned = UpdateCombatPoint( true );
		if ( !assigned && !spawnArgs.GetInt( "cp_point" ) ) {
			// A rocket jump may reach a point with no walkable route.
			int cost  = 0;
			jumpPoint = FindSquadPoint( *GetEnemy( ), cost, false );
			if ( jumpPoint && !CombatPointDestination( *jumpPoint, jumpGoal ) ) {
				jumpPoint = NULL;
			}
		}
		spawnArgs.Delete( "squadPointFlags" );
		spawnArgs.SetInt( "roamTime", now + DecisionDelay( 3000, 12000 ) );
		if ( assigned ) {
			return false;
		}
	}
	const bool	 goal	= move.fl.moving && move.moveCommand == MOVE_TO_POSITION;
	const idVec3 target = blockedGoal ? *blockedGoal
						  : jumpPoint ? jumpGoal
						  : goal	  ? move.moveDest
									  : enemy.lastKnownPosition;
	const idVec3 delta	= target - origin;
	if ( !blockedGoal &&
		 ( !jkx::JetJumpRange( true, delta.ToVec2( ).Length( ), delta.z ) || jkx::ClearPathToSpot( *this,
																								   jumpPoint ? jumpPoint
																								   : goal ? NULL
																										  : GetEnemy( ),
																								   target ) ) ) {
		return false;
	}
	const idAngles direction = ( delta * viewAxis.Transpose( ) ).ToAngles( );
	const bool	   direct	 = jkx::JetJumpSightJK3( enemy.fl.visible, now - enemy.lastVisibleTime,
													 idMath::Fabs( idMath::AngleNormalize180( direction.yaw ) ),
													 idMath::Fabs( idMath::AngleNormalize180( direction.pitch ) ) );
	if ( !blockedGoal && !direct && ( !move.fl.blocked || now - move.lastMoveTime < 2000 ) ) {
		return false;
	}
	// Both calls in RT_CheckJump are position jumps, even when the point
	// was obtained from an enemy. Do not select an adjacent landing slot.
	const bool	 retry		 = !blockedGoal && !direct && move.fl.moving;
	const idVec3 destination = retry ? move.seekPos : target;
	if ( jumpPoint && !retry && !jkx::ReserveCombatPoint( *this, *jumpPoint, GetEnemy( ) ) ) {
		return false;
	}
	if ( !TryJumpEdgeJK3( destination ) ) {
		if ( jumpPoint && !retry ) {
			ReleaseCombatPoint( );
		}
		return false;
	}
	if ( jumpPoint && !retry ) {
		spawnArgs.SetInt( "jetJumpPoint", gameLocal.GetSpawnId( jumpPoint ) );
	}
	StopJetLoopsJK3SP( spawnArgs );
	spawnArgs.SetInt( "jumpJetUntil", now + DecisionDelay( 800, 1500 ) );
	return true;
}

bool jkxStormtrooper::RocketTrooperJK3( ) {
	if ( !GetEnemy( ) || idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ||
		 spawnArgs.GetBool( "weapon_none" ) || spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		return false;
	}
	const char *rank = spawnArgs.GetString( "npc_rank" );
	if ( physicsObj.OnGround( ) &&
		 ( spawnArgs.GetInt( "rank" ) >= jk2::RANK_LT || !idStr::Icmp( rank, "ltcomm" ) || !idStr::Icmp( rank, "lt" ) ||
		   !idStr::Icmp( rank, "lt_comm" ) || !idStr::Icmp( rank, "commander" ) || !idStr::Icmp( rank, "captain" ) ) ) {
		if ( !spawnArgs.GetInt( "jetPackTime" ) ) {
			FlyStartJK3( 0 );
		}
	}
	if ( !spawnArgs.GetInt( "jetPackTime" ) ) {
		return CheckJetJump( true );
	}
	TurnToward( enemy.lastKnownPosition );
	const idVec3 delta = enemy.lastKnownPosition - physicsObj.GetOrigin( );
	const bool	 visible = GetEnemy( )->IsType( idActor::Type )
							   ? TargetVisibleSP( *static_cast<idActor *>( GetEnemy( ) ), false )
							   : enemy.fl.visible;
	spawnArgs.SetBool( "jetTargetVisible", visible );
	if ( RangedChaseEnabled( ) && !IsHoldingPosition( ) && !visible && delta.ToVec2( ).LengthSqr( ) > 256 * 256 ) {
		if ( move.moveCommand != MOVE_TO_ENEMY && MoveToEnemy( ) ) {
			move.range = 24;
		}
	} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	UpdateAction( );
	return true;
}
