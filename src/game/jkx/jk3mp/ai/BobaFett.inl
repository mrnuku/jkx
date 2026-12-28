// Copyright (C) 2026 JKX
#include "BobaFett.h"
#include "Jedi.h"
#include "../../ai/JetPack.h"
#include "../../ai/JediPrediction.h"
#include "../../ai/ClearPath.h"
#include "../../ai/JediTactics.h"
#include "../../mp/Animation.h"

namespace jkx {
static void BobaChangeWeaponJK3MP( jkxNPC &actor, weapon_t weapon, bool alternate );
}

void jkxNPC::BobaFlyStopJK3MP( ) {
	// g_combat shuts the pack down even on a grounded kill. The pain
	// callback and the expired jetPackTime do not perform this transition.
	if ( move.moveType == MOVETYPE_FLY ) {
		physicsObj.UseFlyMove( false );
		SetMoveType( MOVETYPE_ANIM );
	}
	StopSound( SND_CHANNEL_BODY, true );
	jkx::StopJetTimersJK3( *this );
}

void jkxNPC::BobaFlyJK3MP( idEntity &target, const idVec3 &spot, bool visible ) {
	const int	 now	  = gameLocal.time;
	const idVec3 origin	  = jkx::OutcastActorOrigin( *this );
	idVec3		 velocity = physicsObj.GetLinearVelocity( );
	if ( jkx::TimerDone( spawnArgs, "heightChange", now ) ) {
		spawnArgs.SetInt( "heightChange", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		const float top		   = target.GetPhysics( )->GetAbsBounds( )[ 1 ].z - spot.z;
		const float difference = spot.z + jk2::RandomFloat( gameLocal.random, top * 0.5f, top + 8 ) - origin.z;
		const float factor	   = jkx::TimerDone( spawnArgs, "flameTime", now ) ? 10 : 1;
		if ( idMath::Fabs( difference ) > 2 * factor ) {
			velocity.z = ( velocity.z + idMath::ClampFloat( -24 * factor, 24 * factor, difference ) ) * 0.5f;
		}
		velocity.z *= jk2::RandomFloat( gameLocal.random, 0.85f, 3.0f );
	}
	for ( int i = 0; i < 2; ++i ) {
		velocity[ i ] *= 0.7f;
		if ( idMath::Fabs( velocity[ i ] ) < 1 ) {
			velocity[ i ] = 0;
		}
	}
	if ( spawnArgs.GetBool( "chaseEnemies", "1" ) ) {
		if ( visible && now > spawnArgs.GetInt( "standTime" ) ) {
			const bool sideStep = jk2::RandomFloat( gameLocal.random, 0, 1 ) > 0.7f || !target.IsType( idActor::Type );
			const int  side		= jk2::RandomInteger( gameLocal.random, 2 ) ? -1 : 1;
			const idMat3 &basis = sideStep ? viewAxis : static_cast<idActor &>( target ).viewAxis;
			const idVec3  end	= sideStep ? origin - basis[ 1 ] * ( side * 200 )
										   : spot - basis[ 1 ] * ( side * 400 ) +
												 basis[ 0 ] * jk2::RandomFloat( gameLocal.random, -25, 25 );
			trace_t		  hit;
			gameLocal.TracePoint( this, hit, origin, end, MASK_SOLID, this );
			if ( hit.fraction > 0.9f ) {
				idVec3 push = sideStep ? basis[ 1 ] * ( -side * 300 ) : hit.endpos - origin;
				if ( !sideStep ) {
					push.z *= 0.25f;
				}
				velocity += push;
				velocity.z += 128;
				spawnArgs.SetInt( "standTime", now + ( sideStep ? 1000 : 2500 ) +
												   int( jk2::RandomFloat( gameLocal.random, 0, 500 ) ) );
			}
		} else if ( ( spot - origin ).ToVec2( ).LengthSqr( ) > 200 * 200 ) {
			idVec3 direction = spot - origin;
			if ( !visible && MoveToEnemy( ) ) {
				direction = move.seekPos - physicsObj.GetOrigin( );
			}
			direction.Normalize( );
			velocity += direction * ( 10 + 2 * g_npcspskill.GetInteger( ) );
		}
	}
	physicsObj.SetLinearVelocity( velocity );
}

void jkxNPC::BobaBehaviorJK3MP( ) {
	idEntity  *target = GetEnemy( );
	const bool flying = move.moveType == MOVETYPE_FLY;
	if ( !flying && JediVictoryJK3MP( true ) ) {
		return;
	}
	if ( target && ( target->health <= 0 || target->IsHidden( ) || target->GetInstance( ) != GetInstance( ) ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	if ( !target ) {
		if ( !CheckEnemyJK3MP( ) && !flying ) {
			UpdateGoalJK3MP( );
		}
		return;
	}
	const idVec3 spot = jkx::ArenaSenseOrigin( *target );
	const idVec3 eyes = jk2::ActorHeadSpot( *this );
	const bool	 visible =
		jkx::ClearSightJK3MP( *this, *target, eyes, spot, 3 ) ||
		( target->IsType( idActor::Type ) &&
		  jkx::ClearSightJK3MP( *this, *target, eyes, jk2::ActorHeadSpot( static_cast<idActor &>( *target ) ), 3 ) );
	const idVec3 delta	  = spot - jkx::OutcastActorOrigin( *this );
	const bool	 targeted = target->IsType( idAI::Type ) && static_cast<idAI *>( target )->GetEnemy( ) == this;
	const bool	 sniper =
		jkx::BobaSniperJK3MP( flying, targeted, health, spawnArgs.GetInt( "max_health" ), delta.LengthSqr( ) );
	const int now = gameLocal.time;
	if ( sniper ) {
		jkx::BobaChangeWeaponJK3MP( *this, jkx::weapon_t::WP_DISRUPTOR, true );
		SniperBehaviorJK3MP( );
		return;
	}
	idVec3 aimPoint = spot;
	if ( !flying && !sniper && target->IsType( idActor::Type ) && jkx::TimerDone( spawnArgs, "noturn", now ) ) {
		const float speed =
			jkx::BobaLeadSpeedJK3MP( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "alt_fire" ), health,
									 spawnArgs.GetInt( "max_health" ), jkx::TimerDone( spawnArgs, "flameTime", now ) );
		if ( speed > 0 ) {
			aimPoint			= jk2::ActorHeadSpot( static_cast<idActor &>( *target ) );
			const float seconds = ( aimPoint - eyes ).Length( ) / speed;
			aimPoint += target->GetPhysics( )->GetLinearVelocity( ) *
						( seconds * jk2::RandomFloat( gameLocal.random, 0.95f, 1.25f ) );
		}
	}
	TurnToward( aimPoint );
	if ( flying ) {
		BobaFlyJK3MP( *target, spot, visible );
	} else if ( !sniper ) {
		if ( JediJumpingJK3MP( target ) ) {
			return;
		}
		const jkx::jediEnemyInfo_t info	 = jkx::JediEnemyInfo( *this, *target, 0.0f );
		const bool				   chase = spawnArgs.GetBool( "chaseEnemies", "1" );
		const bool enemyMove			 = move.moveCommand == MOVE_TO_ENEMY && move.goalEntity.GetEntity( ) == target;
		const bool blocked				 = enemyMove && move.fl.blocked;
		const bool contact				 = blocked && move.obstacle.GetEntity( ) == target;
		if ( !jkx::ClearPathToSpot( *this, target, info.destination ) ) {
			// Grounded Fett follows Jedi_Combat. Face the actual opponent,
			// not the projectile lead, before trying the chase jump.
			const bool	 retry		 = blocked && jediBlockedGoalJK3MP.GetEntity( ) == target;
			const idVec3 blockedDest = jediBlockedDestJK3MP;
			if ( visible || now - spawnArgs.GetInt( "enemyLastSeenTime" ) < 500 ) {
				if ( JediFacingJumpJK3MP( *target, spot ) && JediTryJumpJK3MP( target, spot ) ) {
					return;
				}
			}
			if ( chase && MoveToEnemy( ) && !blocked && !move.fl.blocked && !move.fl.done ) {
				return;
			}
			if ( retry && JediTryJumpJK3MP( NULL, blockedDest ) ) {
				return;
			}
		}
		const jkx::jediStepMP_t step =
			jkx::BobaDistanceJK3MP( int( info.distance ), !jkx::TimerDone( spawnArgs, "flameTime", now ) );
		const bool retreat = step == jkx::jediStepMP_t::Retreat;
		const bool request = chase && physicsObj.OnGround( ) && step != jkx::jediStepMP_t::Hold &&
							 ( !retreat || jkx::TimerDone( spawnArgs, "noRetreat", now ) );
		jediFocusJK3MP	   = target;
		const bool moving  = JediStepJK3MP( spot, request, retreat, contact, enemyMove && !blocked );
		if ( request && JediMoveClearJK3MP( jediForwardJK3MP, jediRightJK3MP, true ) ) {
			jediRetreatJK3MP = retreat;
			jediCommandJK3MP = !moving && retreat;
		} else if ( request ) {
			jediCommandJK3MP = true;
			jediRetreatJK3MP = jediForwardJK3MP < 0;
		}
	} else {
		StopMove( MOVE_STATUS_DONE );
	}
	BobaFireDecideJK3MP( *target, spot, visible, sniper, aimPoint );
}

void jkxNPC::BobaFlameJK3MP( ) {
	const int now  = gameLocal.time;
	const int clip = animator.GetAnim( "BOTH_FORCELIGHTNING_HOLD" );
	if ( clip && ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ||
				   animator.CurrentAnim( ANIMCHANNEL_TORSO )->IsDone( now ) ) ) {
		animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
	}
	if ( jkx::BobaIgniteJK3MP( jkx::TimerDone( spawnArgs, "nextAttackDelay", now ),
							   jkx::TimerDone( spawnArgs, "flameTime", now ) ) ) {
		spawnArgs.SetInt( "nextAttackDelay", now + 4000 );
		spawnArgs.SetInt( "flameTime", now + 4000 );
		spawnArgs.SetInt( "walking", now );
		// Boba_StartFlameThrower plays from the actor before resolving the
		// right hand. A missing attachment must not suppress the weapon cue.
		if ( *spawnArgs.GetString( "snd_combustfire" ) ) {
			StartSound( "snd_combustfire", SND_CHANNEL_WEAPON, 0, true, NULL );
		}
		idVec3 point;
		idMat3 right;
		if ( jkx::MonsterJointJK3( *this, "*r_hand", point, right ) ) {
			gameLocal.PlayEffect( spawnArgs, "fx_fthrw", point, right[ 0 ].ToMat3( ), false, vec3_origin, true );
		}
	}
	// Retail starts the effect on the right, but always traces damage from
	// the left, even when nextAttackDelay prevents a fresh ignition.
	const int damage = 20 + jk2::RandomInteger( gameLocal.random, 11 );
	idVec3	  origin;
	idMat3	  axis;
	if ( !jkx::MonsterJointJK3( *this, "*l_hand", origin, axis ) ) {
		return;
	}
	// ReadSkeletalAttachment already maps Raven negative Y to local forward.
	const idVec3   direction = axis[ 0 ];
	trace_t		   hit;
	const idBounds bounds( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) );
	gameLocal.TraceBounds( this, hit, origin, origin + direction * 128, bounds, MASK_SHOT_BOUNDINGBOX, this );
	if ( hit.fraction < 1 && hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD ) {
		idEntity *victim = gameLocal.entities[ hit.c.entityNum ];
		if ( victim && victim->fl.takedamage ) {
			victim->Damage( this, this, direction, "damage_boba_flame_mp", float( damage ), INVALID_JOINT );
		}
	}
}

namespace jkx {

static void BobaChangeWeaponJK3MP( jkxNPC &actor, weapon_t weapon, bool alternate ) {
	idDict &args = actor.spawnArgs;
	args.SetBool( "alt_fire", alternate );
	const bool blaster = weapon == weapon_t::WP_BLASTER;
	if ( jkxWeaponFire::Equipped( actor ) != weapon ) {
		args.Set( "weapon_attack", jkxWeaponFire::AttackName( weapon ) );
		args.SetBool( "weapon_none", false );
		args.SetBool( "saber_equipped", false );
		args.Delete( "shotTime" );
		args.Delete( "burstCount" );
		args.Delete( "attackHold" );
		args.SetBool( "burstWeapon", blaster && alternate );
		args.SetBool( "burstAlternate", alternate );
		actor.StartSound( "snd_change", SND_CHANNEL_ANY, 0, true, NULL );
	}
	// The same-weapon guard skips NPC_ChangeWeapon, but FireDecide still
	// refreshes the wounded blaster burst settings every decision.
	if ( blaster && alternate ) {
		args.SetInt( "burstMin", 3 );
		args.SetInt( "burstMean", 12 );
		args.SetInt( "burstMax", 20 );
		args.SetInt( "burstSpacing", 300 + jk2::RandomInteger( gameLocal.random, 451 ) );
	} else {
		const int skill = idMath::ClampInt( 0, 2, g_npcspskill.GetInteger( ) );
		args.SetInt( "burstSpacing", blaster ? 1000 - 250 * skill : 2500 - 500 * skill );
	}
}

} // namespace jkx

void jkxNPC::BobaFireDecideJK3MP( idEntity &target, const idVec3 &spot, bool visible, bool sniper,
								  const idVec3 &aimPoint ) {
	const int	now	 = gameLocal.time;
	const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( !sniper &&
		 jkx::BobaCanFlyJK3MP( physicsObj.OnGround( ), spawnArgs.GetFloat( "forceJumpZStart" ),
							   jkx::FlipPoseMP( legs, true ).flipping ) &&
		 !jk2::RandomInteger( gameLocal.random, 11 ) && jkx::TimerDone( spawnArgs, "jetRecharge", now ) ) {
		// In codemp the pain call to Boba_FlyStop is disabled, and
		// jetPackTime itself never switches a live seeker back to Jedi AI.
		const bool starting = move.moveType != MOVETYPE_FLY;
		SetMoveType( MOVETYPE_FLY );
		physicsObj.UseFlyMove( true );
		spawnArgs.SetInt( "target_gravity", 0 );
		spawnArgs.SetBool( "custom_gravity", true );
		spawnArgs.SetInt( "count", 16777216 ); // Q3_INFINITE, Seeker shot count
		spawnArgs.SetInt( "jetPackTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
		// Seeker AI can call FlyStart again in flight. Raven plays the
		// item cue again but assigning the same loopSound keeps its phase.
		StartSoundShader( declManager->FindSound( "sound/jk3/deployables/jeton", false ), SND_CHANNEL_ITEM, 0, true,
						  NULL );
		if ( starting ) {
			if ( *spawnArgs.GetString( "snd_jet" ) ) {
				StartSound( "snd_jet", SND_CHANNEL_BODY, 0, true, NULL );
			} else {
				StartSoundShader( declManager->FindSound( "sound/jk3/deployables/jethover", false ), SND_CHANNEL_BODY,
								  0, true, NULL );
			}
		}
	}
	const jkx::weapon_t weapon =
		jkx::BobaWeaponJK3MP( sniper, jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER );
	const bool alternate = jkx::BobaAlternateJK3MP( weapon, health, spawnArgs.GetInt( "max_health" ) );
	jkx::BobaChangeWeaponJK3MP( *this, weapon, alternate );
	idVec3		delta	   = spot - jkx::OutcastActorOrigin( *this );
	const float distanceSq = delta.LengthSqr( );
	delta.Normalize( );
	const bool facing = jkx::BobaFacingJK3MP( distanceSq, delta * viewAxis[ 0 ] );
	if ( !sniper && jkx::BobaFlameJK3MP( distanceSq, facing, !jkx::TimerDone( spawnArgs, "flameTime", now ) ) ) {
		BobaFlameJK3MP( );
		spawnArgs.SetInt( "enemyLastSeenTime", now );
		return;
	}
	if ( !jkx::TimerDone( spawnArgs, "nextAttackDelay", now ) || !jkx::TimerDone( spawnArgs, "flameTime", now ) ) {
		return;
	}
	if ( visible ) {
		spawnArgs.SetInt( "enemyLastSeenTime", now );
	}
	const bool	 rocket = weapon == jkx::weapon_t::WP_ROCKET_LAUNCHER;
	const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, jk2::ActorHeadSpot( *this ), viewAxis );
	trace_t		 trace;
	jkx::ShotEntityJK3MP( *this, trace, muzzle, target, weapon );
	idEntity  *hit	 = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
						   ? gameLocal.entities[ trace.c.entityNum ]
						   : NULL;
	const bool actor = hit && hit->IsType( idActor::Type );
	const bool clear = visible && facing && !( rocket && distanceSq < 128 * 128 ) &&
					   ( hit == &target || ( actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this, true ) ) ||
						 ( hit && hit->fl.takedamage && ( hit->health < 40 || jkx::GlassBrushJK3MP( *hit ) ) ) );
	idVec3 aim = aimPoint;
	if ( clear ) {
		spawnArgs.SetVector( "enemyLastSeenLocation", spot );
	}
	if ( !jkx::TimerDone( spawnArgs, "bobaWeaponUntil", now ) ) {
		if ( rocket ) {
			jkx::RecoverRocketJK3MP( spawnArgs, true, clear );
		}
		return;
	}
	if ( !clear ) {
		const int seen = spawnArgs.GetInt( "enemyLastSeenTime" );
		if ( sniper || !facing || ( rocket && distanceSq < 128 * 128 ) ||
			 ( actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this ) ) || seen <= 0 || now - seen >= 10000 ||
			 jk2::RandomInteger( gameLocal.random, 11 ) || !spawnArgs.GetVector( "enemyLastSeenLocation", "", aim ) ) {
			return;
		}
		if ( !visible ) {
			gameLocal.TracePoint( this, trace, muzzle, muzzle + viewAxis[ 0 ] * 8192, MASK_SHOT_BOUNDINGBOX, this );
		}
		if ( !jkx::BobaSuppressJK3MP( rocket, now - seen, ( trace.endpos - muzzle ).LengthSqr( ),
									  ( trace.endpos - aim ).LengthSqr( ) ) ) {
			return;
		}
		TurnToward( aim );
	}
	const idDict *definition = jkxWeaponFire::Definition( weapon );
	if ( !definition || now < spawnArgs.GetInt( "shotTime" ) || spawnArgs.GetBool( "dontFire" ) ||
		 jkx::ProtectedTargetJK3MP( *this, target ) ) {
		return;
	}
	// Boba_FireDecide runs WeaponThink before changing a rocket to ALT.
	// A subsequent script cancellation cannot refund the accepted shot.
	const bool burst = spawnArgs.GetBool( "burstWeapon" );
	jkx::ConsumeBurstJK3MP( spawnArgs,
							{ burst ? spawnArgs.GetInt( "burstMin" ) : 0, burst ? spawnArgs.GetInt( "burstMax" ) : 0,
							  spawnArgs.GetInt( "burstSpacing" ) } );
	// Boba switches the command to ALT alone when guiding a rocket.
	if ( rocket && !jk2::RandomInteger( gameLocal.random, 4 ) ) {
		const int delay = jkx::GuidedAttemptDelayJK3MP( true, jk2::RandomInteger( gameLocal.random, 1001 ) );
		spawnArgs.SetInt( "bobaWeaponUntil", now + delay );
		return;
	}
	CheckAttackScript( );
	if ( health <= 0 || GetEnemy( ) != &target || target.health <= 0 || weapon != jkxWeaponFire::Equipped( *this ) ) {
		return;
	}
	const jkx::weaponFireProfile_t profile	 = jkxWeaponFire::Profile( *this, weapon, alternate );
	idVec3						   direction = aim - muzzle;
	if ( direction.Normalize( ) == 0 ) {
		return;
	}
	if ( profile.spread > 0 ) {
		idAngles angles = direction.ToAngles( );
		angles.pitch += jk2::RandomFloat( gameLocal.random, -profile.spread, profile.spread );
		angles.yaw += jk2::RandomFloat( gameLocal.random, -profile.spread, profile.spread );
		direction = angles.ToForward( );
	}
	jkx::InfantryAttackPoseJK3MP( animator, weapon, alternate );
	if ( !jkx::ShootJK3MP( *this, *definition, weapon, alternate, profile, muzzle, direction ) ) {
		return;
	}
	weaponPresentation.Fired( *this, *definition, alternate, muzzle, direction.ToMat3( ) );
	spawnArgs.SetInt( "bobaWeaponUntil", jkx::InfantryWeaponUntilJK3MP( now, profile.fireTime, jediEnhancementJK3MP ) );
}
