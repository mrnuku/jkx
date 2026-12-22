#include "BobaFett.h"
#include "../../ai/ClearPath.h"
#include "../../ai/JediTactics.h"
#include "../../mp/Animation.h"

bool jkxNPC::BobaTryJumpJK3MP( idEntity &target, const idVec3 &spot ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetBool( "no_acrobatics" ) || !jkx::TimerDone( spawnArgs, "jumpChaseDebounce", now ) ||
		 ( target.IsType( idActor::Type ) && !target.GetPhysics( )->HasGroundContacts( ) ) ) {
		return false;
	}
	const char *pose = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( !idStr::Icmpn( pose, "BOTH_ROLL_", 10 ) || !idStr::Icmpn( pose, "BOTH_KNOCKDOWN", 14 ) ) {
		return false;
	}
	const idVec3			   start = physicsObj.GetOrigin( );
	const idVec3			   delta = spot - jkx::OutcastActorOrigin( *this );
	const jk2::jediChaseStep_t step	 = jk2::JediChaseStep( health, delta.ToVec2( ).Length( ), delta.z );
	if ( step == jk2::jediChaseStep_t::NONE ) {
		return false;
	}
	if ( step == jk2::jediChaseStep_t::FORCE_JUMP ) {
		idVec3		   landing = start + delta;
		const idBounds bounds  = target.GetPhysics( )->GetBounds( );
		// Raven accumulates offsets each try, then aims directly at the
		// enemy if none of the ten candidates have support within 128.
		for ( int i = 0; i < 10; ++i ) {
			landing.x += bounds[ jk2::RandomInteger( gameLocal.random, 2 ) ].x * 1.25f;
			landing.y += bounds[ jk2::RandomInteger( gameLocal.random, 2 ) ].y * 1.25f;
			trace_t hit;
			gameLocal.TraceBounds( this, hit, landing, landing - idVec3( 0, 0, 128 ), physicsObj.GetBounds( ),
								   physicsObj.GetClipMask( ), &target );
			if ( hit.fraction < 1 ) {
				break;
			}
			if ( i == 9 ) {
				landing = start + delta;
			}
		}
		const float gravity	 = -physicsObj.GetGravity( ).z;
		const int	arc		 = PreferredChaseArc( start, landing, &target, gravity, g_gravity.GetFloat( ) );
		idVec3		velocity = landing - start;
		const float duration = velocity.Normalize( ) / chaseSpeeds[ arc ];
		velocity *= chaseSpeeds[ arc ];
		velocity.z = jkx::BobaJumpVelocityJK3MP( velocity.z, duration, gravity );
		spawnArgs.SetInt( "bobaWeaponUntil", now + jkx::PlayClipJK3MP( animator, "BOTH_FORCEJUMP1" ) );
		physicsObj.SetLinearVelocity( velocity );
		spawnArgs.SetFloat( "forceJumpZStart", jkx::OutcastActorOrigin( *this ).z );
		spawnArgs.SetInt( "jetPackTime", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		spawnArgs.SetInt( "forceJumpChasing", now + 2000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
	} else {
		MoveToEnemy( );
		if ( step == jk2::jediChaseStep_t::JUMP && physicsObj.OnGround( ) ) {
			idVec3 velocity = physicsObj.GetLinearVelocity( );
			velocity.z		= jkx::normalJumpVelocity;
			physicsObj.SetLinearVelocity( velocity );
		}
	}
	spawnArgs.SetInt( "jumpChaseDebounce", now + 2000 + jk2::RandomInteger( gameLocal.random, 3001 ) );
	spawnArgs.Delete( "duck" );
	return true;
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
	TurnToward( spot );
	if ( flying ) {
		BobaFlyJK3MP( *target, spot, visible );
	} else if ( !sniper ) {
		if ( physicsObj.OnGround( ) ) {
			spawnArgs.Delete( "forceJumpChasing" );
			spawnArgs.Delete( "forceJumpZStart" );
		} else if ( !jkx::TimerDone( spawnArgs, "forceJumpChasing", now ) ) {
			return;
		}
		const idVec3 predicted =
			target->GetPhysics( )->GetOrigin( ) + target->GetPhysics( )->GetLinearVelocity( ) * 0.3f;
		if ( !jkx::ClearPathToSpot( *this, target, predicted ) ) {
			if ( ( visible || ( now - spawnArgs.GetInt( "enemyLastSeenTime" ) < 500 && delta * viewAxis[ 0 ] > 0 ) ) &&
				 BobaTryJumpJK3MP( *target, spot ) ) {
				return;
			}
			if ( MoveToEnemy( ) && !move.fl.blocked ) {
				return;
			}
		} else if ( delta.LengthSqr( ) > 256 * 256 && spawnArgs.GetBool( "chaseEnemies", "1" ) ) {
			MoveToEnemy( );
		} else {
			StopMove( MOVE_STATUS_DONE );
		}
	} else {
		StopMove( MOVE_STATUS_DONE );
	}
	BobaFireDecideJK3MP( *target, spot, visible, sniper );
}

void jkxNPC::BobaFlameJK3MP( ) {
	const int now  = gameLocal.time;
	const int clip = animator.GetAnim( "BOTH_FORCELIGHTNING_HOLD" );
	if ( clip && ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != clip ||
				   animator.CurrentAnim( ANIMCHANNEL_TORSO )->IsDone( now ) ) ) {
		animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
	}
	if ( jkx::TimerDone( spawnArgs, "nextAttackDelay", now ) && jkx::TimerDone( spawnArgs, "flameTime", now ) ) {
		spawnArgs.SetInt( "nextAttackDelay", now + 4000 );
		spawnArgs.SetInt( "flameTime", now + 4000 );
		spawnArgs.Delete( "walking" );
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

static bool BobaShootJK3MP( jkxNPC &actor, const idDict &definition, weapon_t weapon, bool alternate,
							const weaponFireProfile_t &profile, const idVec3 &muzzle, const idVec3 &direction ) {
	const bool	  hitscan = weapon == weapon_t::WP_DISRUPTOR;
	const char	 *key	  = hitscan ? ( alternate ? "def_althitscan" : "def_hitscan" )
									: ( alternate ? "def_altprojectile" : "def_projectile" );
	const idDict *attack  = gameLocal.FindEntityDefDict( definition.GetString( key ), false );
	if ( !attack ) {
		return false;
	}
	if ( hitscan ) {
		idDict data = *attack;
		jkxWeaponFire::PrepareHitscan( data, weapon, alternate, profile.charge );
		gameLocal.HitScan( data, muzzle, direction, muzzle, &actor, false, profile.power );
		return true;
	}
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( *attack, &entity ) || !entity ) {
		return false;
	}
	if ( !entity->IsType( idProjectile::Type ) ) {
		entity->PostEventMS( &EV_Remove, 0 );
		return false;
	}
	idProjectile *shot = static_cast<idProjectile *>( entity );
	// WP_FireBlasterMissile halves the normal 20 damage for ET_NPC.
	const float power = weapon == weapon_t::WP_BLASTER ? 0.5f * profile.power : profile.power;
	shot->Create( &actor, muzzle, direction );
	shot->Launch( muzzle, direction, vec3_origin, 0, power );
	jkxWeaponFire::FinishProjectile( *shot, weapon );
	return true;
}

} // namespace jkx

void jkxNPC::BobaFireDecideJK3MP( idEntity &target, const idVec3 &spot, bool visible, bool sniper ) {
	const int	now	 = gameLocal.time;
	const char *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( !sniper &&
		 jkx::BobaCanFlyJK3MP( physicsObj.OnGround( ), spawnArgs.GetFloat( "forceJumpZStart" ),
							   jkx::FlipPoseMP( legs, true ).flipping ) &&
		 !jk2::RandomInteger( gameLocal.random, 11 ) && jkx::TimerDone( spawnArgs, "jetRecharge", now ) ) {
		// In codemp the pain call to Boba_FlyStop is disabled, and
		// jetPackTime itself never switches a live seeker back to Jedi AI.
		SetMoveType( MOVETYPE_FLY );
		physicsObj.UseFlyMove( true );
		spawnArgs.SetInt( "jetPackTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 7001 ) );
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
	gameLocal.TracePoint( this, trace, muzzle, spot, MASK_SHOT_BOUNDINGBOX, this );
	idEntity  *hit	 = trace.fraction < 1 && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD
						   ? gameLocal.entities[ trace.c.entityNum ]
						   : NULL;
	const bool actor = hit && hit->IsType( idActor::Type );
	const bool clear =
		visible && facing && !( rocket && distanceSq < 128 * 128 ) &&
		( trace.fraction == 1 || hit == &target ||
		  ( actor && jkx::ArenaNPCSide( *hit ) == jkx::ArenaNPCSide( *this, true ) ) ||
		  ( hit && hit->fl.takedamage && ( hit->health < 40 || hit->spawnArgs.GetBool( "glass_pane" ) ) ) );
	idVec3 aim = spot;
	if ( clear ) {
		spawnArgs.SetVector( "enemyLastSeenLocation", spot );
	}
	if ( !jkx::TimerDone( spawnArgs, "bobaWeaponUntil", now ) ) {
		if ( rocket ) {
			if ( !clear ) {
				spawnArgs.Delete( "bobaWeaponUntil" );
			} else {
				spawnArgs.SetInt( "nextAttackDelay", now + 500 + jk2::RandomInteger( gameLocal.random, 501 ) );
			}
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
	if ( !definition || now < spawnArgs.GetInt( "shotTime" ) || spawnArgs.GetBool( "dontFire" ) ) {
		return;
	}
	const bool					   guided	 = rocket && !jk2::RandomInteger( gameLocal.random, 4 );
	const jkx::weaponFireProfile_t profile	 = jkxWeaponFire::Profile( *this, weapon, alternate || guided );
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
	if ( !jkx::BobaShootJK3MP( *this, *definition, weapon, alternate || guided, profile, muzzle, direction ) ) {
		return;
	}
	weaponPresentation.Fired( *this, *definition, alternate || guided, muzzle, direction.ToMat3( ) );
	spawnArgs.SetInt( "bobaWeaponUntil",
					  now + ( guided ? 500 + jk2::RandomInteger( gameLocal.random, 1001 ) : profile.fireTime ) );
	int delay = spawnArgs.GetInt( "burstSpacing" );
	if ( spawnArgs.GetBool( "burstWeapon" ) ) {
		const int count		= spawnArgs.GetInt( "burstCount" );
		const int remaining = count ? count - 1 : 3 + jk2::RandomInteger( gameLocal.random, 18 );
		spawnArgs.SetInt( "burstCount", remaining );
		if ( remaining ) {
			delay = 0;
		}
	}
	spawnArgs.SetInt( "shotTime", now + delay );
}
