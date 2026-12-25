#include "JediDefense.h"
#include "../../movement/Wall.h"
#include "../../weapon/SaberMissile.h"
#include "../../weapon/SaberTraceSettings.h"
#include "../../jk2mp/SaberThrow.h"
#include "../../mp/SaberGuard.h"
#include "../../ai/JediThreat.h"
#include "../../ai/JediEvents.h"
#include "../SaberMissileScan.h"

namespace jkx {

static int JediReCalcParryTimeJK3MP( const idDict &args, jk2::jediDefense_t defense, int remaining ) {
	const int			  skill	 = g_npcspskill.GetInteger( );
	const jk2::jediRank_t rank	 = static_cast<jk2::jediRank_t>( args.GetInt( "rank" ) );
	const bool			  tavion = !idStr::Icmp( args.GetString( "npc_class" ), "tavion" );
	const bool			  flying = JediFlyingBladeJK3MP( args );
	if ( !cvarSystem->GetCVarBool( "g_saberRealisticCombat" ) ) {
		return jk2::JediReCalcParryTime( JediRandomJK3MP, skill, rank, tavion, defense, remaining, flying );
	}
	if ( defense == jk2::jediDefense_t::DODGE || defense == jk2::jediDefense_t::CARTWHEEL ) {
		return remaining;
	}
	if ( flying ) {
		return 50 * ( 1 + JediRandomJK3MP( 3 ) );
	}
	const int base = JediRankParryTime( JediRandomJK3MP, 500 - 200 * skill, rank, tavion, defense );
	switch ( defense ) {
		case jk2::jediDefense_t::DUCK:
		case jk2::jediDefense_t::DUCK_PARRY:
		case jk2::jediDefense_t::FORCE_JUMP:
		case jk2::jediDefense_t::OTHER:
			return base + 100;
		case jk2::jediDefense_t::JUMP:
		case jk2::jediDefense_t::JUMP_PARRY:
			return base + 50;
		default:
			return base;
	}
}

} // namespace jkx

bool jkxNPC::JediParryingJK3MP( ) const {
	const int guard = spawnArgs.GetInt( "saberBlocked" );
	return gameLocal.isServer && gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && health > 0 &&
		   guard >= jkx::LS_PARRY_UP && guard <= jkx::LS_REFLECT_LL && spawnArgs.GetBool( "saber_active" ) &&
		   !jkx::JediFlyingBladeJK3MP( spawnArgs ) &&
		   ( !jkx::TimerDone( spawnArgs, "parryTime", gameLocal.time ) ||
			 spawnArgs.GetInt( "missileGuardUntil" ) > gameLocal.time );
}

bool jkxNPC::JediCanBlockJK3MP( const idVec3 &point, int strength ) const {
	const int now = gameLocal.time;
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER || !spawnArgs.GetBool( "saber_active" ) ||
		 jkx::JediFlyingBladeJK3MP( spawnArgs ) || spawnArgs.GetInt( "saberBlockTime" ) >= now ||
		 spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( "saberLockTime" ) > now ||
		 spawnArgs.GetInt( "dodgeUntil" ) > now || spawnArgs.GetInt( "weaponUntil" ) > now ) {
		return false;
	}
	const jkx::saberMoveName_t pose = spawnArgs.FindKey( "saberMove" )
										  ? static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) )
										  : jkx::LS_READY;
	if ( !jkx::SaberGuardPoseMP( true, pose, JediParryingJK3MP( ), spawnArgs.GetInt( "saberAnimLevel" ) ) ) {
		return false;
	}
	idVec3 offset = point - jkx::OutcastActorOrigin( *this );
	offset.z	  = 0;
	offset.Normalize( );
	const idVec3 forward = idAngles( 0, move.current_yaw, 0 ).ToForward( );
	return jkx::SaberBlockFacing( spawnArgs.GetInt( "saber_defense" ), offset * forward, false, true, strength,
								  jkx::SaberPosedJK3MP( ) );
}

bool jkxNPC::BlockDisruptorJK3MP( const idVec3 &point, const idVec3 &normal ) {
	// Both rifle modes test raw rank before WP_SaberCanBlock. A beam
	// stops at the guard without a missile redirect or melee counter.
	if ( spawnArgs.GetInt( "saber_defense" ) < 3 || !JediCanBlockJK3MP( point, 0 ) ) {
		return false;
	}
	RecordParryJK3MP( point, false );
	const idVec3 axis = normal == vec3_origin ? idVec3( 0, 1, 0 ) : normal;
	gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/blaster_deflect", false ), point, axis.ToMat3( ),
						  false, vec3_origin, true, false, EC_IMPACT );
	StartSoundShader( declManager->FindSound( "jkx/jk3/blaster/deflect", false ), SND_CHANNEL_BODY, 0, true, NULL );
	return true;
}

void jkxNPC::JediMissileJK3MP( ) {
	if ( jkx::TimerDone( spawnArgs, "parryTime", gameLocal.time ) &&
		 spawnArgs.GetInt( "missileGuardUntil" ) <= gameLocal.time ) {
		const int guard = spawnArgs.GetInt( "saberBlocked" );
		if ( guard >= jkx::LS_PARRY_UP && guard <= jkx::LS_REFLECT_LL ) {
			spawnArgs.Delete( "saberBlocked" );
		}
	}
	if ( aifl.scripted || aifl.pain || aifl.action || spawnArgs.GetInt( "saberDefenseDebounce" ) > gameLocal.time ||
		 jkx::JediFlyingBladeJK3MP( spawnArgs ) ) {
		return;
	}
	idProjectile *bolt = jkx::IncomingMissileJK3MP( *this, move.current_yaw );
	if ( bolt &&
		 JediBlockAtJK3MP( bolt->GetPhysics( )->GetOrigin( ), bolt->GetPhysics( )->GetLinearVelocity( ), 0, true ) ) {
		SaberActiveJK3MP( true, true );
	}
}

namespace jkx {

static int JediWallSideJK3MP( const idAnimBlend &legs ) {
	if ( legs.IsDone( gameLocal.time ) ) {
		return 0;
	}
	if ( !idStr::Icmp( legs.AnimFullName( ), "BOTH_WALL_RUN_LEFT" ) ) {
		return -1;
	}
	return !idStr::Icmp( legs.AnimFullName( ), "BOTH_WALL_RUN_RIGHT" ) ? 1 : 0;
}

static void JediEvadePoseJK3MP( idAnimator &animator, int anim, bool legsOnly ) {
	animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	if ( !legsOnly ) {
		animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
	}
}

} // namespace jkx

// PM_AdjustAngleForWallRun runs on interim commands too. Academy checks
// forward clearance along the new tangent, but moves along the old heading.
void jkxNPC::JediWallRunJK3MP( ) {
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( aifl.scripted || aifl.pain || GetPhysics( ) != &physicsObj || legs.GetEndTime( ) - gameLocal.time <= 500 ) {
		return;
	}
	const int side = jkx::JediWallSideJK3MP( legs );
	if ( !side ) {
		return;
	}
	const idBounds hull( idVec3( -15, -15, 0 ), idVec3( 15, 15, 24 ) );
	const idVec3   origin = jkx::OutcastActorOrigin( *this );
	const idVec3   inward = -viewAxis[ 1 ] * ( 128.0f * side );
	trace_t		   wall;
	gameLocal.TraceBounds( this, wall, origin, origin + inward, hull, MASK_PLAYERSOLID, this );
	if ( wall.fraction < 1 && jkx::WallRunSurfaceJK3( wall.c.normal.z ) ) {
		const float	 yaw  = idMath::AngleNormalize180( wall.c.normal.ToYaw( ) - side * 90.0f );
		const idMat3 axis = idAngles( 0, yaw, 0 ).ToMat3( );
		trace_t		 block;
		gameLocal.TraceBounds( this, block, origin, origin + axis[ 0 ] * 32, hull, MASK_PLAYERSOLID, this );
		if ( !jkx::WallRunBlockedJK3( block.fraction, block.fraction < 1 ? block.c.normal * axis[ 0 ] : 0 ) ) {
			idVec3 velocity = viewAxis[ 0 ] * jkx::WallRunSpeed( jediForwardJK3MP ) + inward;
			velocity.z		= physicsObj.GetLinearVelocity( ).z;
			physicsObj.SetLinearVelocity( velocity );
			move.current_yaw = yaw;
			move.ideal_yaw	 = yaw;
			move.turnVel	 = 0;
			viewAxis		 = axis;
			return;
		}
	}
	const int stop = animator.GetAnim( side < 0 ? "BOTH_WALL_RUN_LEFT_STOP" : "BOTH_WALL_RUN_RIGHT_STOP" );
	if ( stop ) {
		jkx::JediEvadePoseJK3MP( animator, stop, false );
	}
}

bool jkxNPC::JediBlockAtJK3MP( const idVec3 &incoming, const idVec3 &motion, float distance, bool missile ) {
	const int now = gameLocal.time;
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ||
		 spawnArgs.GetInt( "saberDefenseDebounce" ) > now ||
		 ( !missile && !jkx::TimerDone( spawnArgs, "parryReCalcTime", now ) ) ) {
		return false;
	}
	const jk2::jediRank_t rank	 = static_cast<jk2::jediRank_t>( spawnArgs.GetInt( "rank" ) );
	const bool			  tavion = jkx::ForceClass( *this, "tavion" );
	const bool fast = jkx::JediQuickReactionsJK3MP( jkx::ForceClass( *this, "jedi" ), tavion, rank,
													spawnArgs.GetInt( "saber_defense" ), g_npcspskill.GetInteger( ) );
	const idAnimBlend		  &torso	 = *animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend		  &legs		 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char				  *pose		 = torso.AnimFullName( );
	const bool				   special	 = jkx::SpecialAttackForVariant( pose, jkx::gameVariant_t::JK3MP );
	const jkx::saberMoveName_t moveName	 = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) );
	const bool				   attacking = jkx::SaberAttackContactJK3MP( moveName );
	const bool				   starting	 = moveName >= jkx::LS_S_TL2BR && moveName <= jkx::LS_S_T2B;
	const bool				   knocked	 = jk2::InKnockdown( legs, now );
	const bool occupied = knocked || jkx::JediRollingJK3MP( legs.AnimFullName( ), legs.GetEndTime( ) - now );
	const bool flying	= jkx::JediFlyingBladeJK3MP( spawnArgs );
	const bool busy =
		!missile &&
		( flying ||
		  jkx::JediSaberBusy( fast, torso.GetEndTime( ) - now, attacking && spawnArgs.GetInt( "saberAnimLevel" ) == 3,
							  special || jkx::SpinningSaberAnim( pose ) || jkx::FlipPoseMP( pose, true ).flipping ||
								  jkx::JediRollPoseJK3MP( pose ),
							  jkx::SaberInBrokenParry( moveName ) ) );
	const bool grounded = physicsObj.OnGround( );
	const bool eligible =
		( distance > 16 && ( JediRandomJK3MP( 3 ) || busy ) ) || flying || !spawnArgs.GetBool( "saber_active" );
	const bool	 dodge	= eligible && jk2::JediCanDodge( rank ) && grounded && !move.fl.crouching && jediUpJK3MP >= 0 &&
						  jkx::TimerDone( spawnArgs, "duck", now ) && !occupied &&
						  ( flying || ( !attacking && !starting && !special && !jkx::SpinningSaberAnim( pose ) ) );
	const idVec3 diff	= incoming - GetEyePosition( );
	const float	 height = diff.z;
	const float	 side	= diff * -viewAxis[ 1 ];
	const jk2::guardSide_t guard = jk2::JediGuardSide( height, side, motion.z, missile );
	const bool low		= height <= -22 && ( busy || ( height < -36 && ( height < -44 || !JediRandomJK3MP( 3 ) ) ) );
	const bool duckOnly = ( busy && grounded && height > -22 ) || ( low && !grounded );
	const int  duck		= duckOnly ? 500 + JediRandomJK3MP( 1001 )
								   : jk2::JediDuckDuration( JediRandomJK3MP, height, guard, dodge, grounded );
	if ( duck && jkx::TimerStart( spawnArgs, "duck", now, duck ) ) {
		SetCombatPointCrouch( true );
		jediDuckJK3MP = true;
	}
	jk2::jediDefense_t defense	= duck ? jk2::jediDefense_t::DUCK : jk2::jediDefense_t::NONE;
	bool			   parry	= !busy;
	int				   duration = 0;
	if ( low && grounded ) {
		const bool acrobatics = !spawnArgs.GetBool( "no_acrobatics" ) &&
								spawnArgs.GetInt( "forceRageRecoveryTime" ) < now && !spawnArgs.GetBool( "force_rage" );
		const int  jump		  = jk2::JediEvasionCharge(
			jk2::JediLowJump( JediRandomJK3MP, rank, jediForwardJK3MP || jediRightJK3MP ), acrobatics, knocked );
		if ( jump == 320 ) {
			jediChargeJK3MP = jump;
		} else if ( jump ) {
			jediUpJK3MP = 127;
		}
		const char *butterfly = jk2::JediButterfly( JediRandomJK3MP, tavion && !missile, jump,
													occupied || attacking || starting || special );
		if ( butterfly ) {
			jkx::PlayClipJK3MP( animator, butterfly );
			idVec3 velocity = physicsObj.GetLinearVelocity( );
			velocity.z		= 225;
			spawnArgs.SetFloat( "forceJumpZStart", physicsObj.GetOrigin( ).z );
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
			physicsObj.SetLinearVelocity( velocity );
			jediUpJK3MP = 0;
			parry		= false;
		}
		// Raven assigns the flip result even when it returns NONE. The
		// queued jump survives, with a low guard if the landing is unsafe.
		if ( !spawnArgs.GetBool( "no_acrobatics" ) && spawnArgs.GetInt( "forceRageRecoveryTime" ) <= now &&
			 !spawnArgs.GetBool( "force_rage" ) ) {
			defense = JediFlipJK3MP( side, occupied || special || butterfly, attacking || starting );
			if ( defense != jk2::jediDefense_t::NONE ) {
				parry = false;
			}
		}
	} else if ( !busy && dodge &&
				( guard == jk2::guardSide_t::UPPER_RIGHT || guard == jk2::guardSide_t::UPPER_LEFT ) ) {
		const bool	left = guard == jk2::guardSide_t::UPPER_RIGHT;
		const char *clip = left ? "BOTH_DODGE_L" : "BOTH_DODGE_R";
		if ( height >= -5 ) {
			clip = JediRandomJK3MP( 2 ) ? ( left ? "BOTH_DODGE_FL" : "BOTH_DODGE_FR" )
										: ( left ? "BOTH_DODGE_BL" : "BOTH_DODGE_BR" );
		}
		// A high dodge alone hits the early EVASION_NONE return. A
		// middle-band duck is already an evasion and reaches the pose.
		if ( defense != jk2::jediDefense_t::NONE ) {
			duration = jkx::PlayClipJK3MP( animator, clip );
			spawnArgs.SetInt( "weaponUntil", now + duration );
			spawnArgs.SetInt( "dodgeUntil", now + duration );
			defense = jk2::jediDefense_t::DODGE;
		}
		parry = false;
	}
	if ( parry ) {
		const jkx::saberMoveName_t moveNameGuard = jkx::JediGuardMoveJK3MP( jkx::JediGuardJK3MP( guard ), missile );
		spawnArgs.SetInt( "saberBlocked", moveNameGuard );
		const int clip =
			animator.GetAnim( jkxSaberMoveController::Clip( moveNameGuard, spawnArgs.GetInt( "saberAnimLevel" ) ) );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
		}
		defense = duck ? jk2::jediDefense_t::DUCK_PARRY : jk2::jediDefense_t::PARRY;
	}
	if ( defense != jk2::jediDefense_t::NONE ) {
		spawnArgs.SetInt( "taunting", now );
		spawnArgs.Delete( "gripping" );
		spawnArgs.Delete( "draining" );
		JediPowerStopJK3MP( "grip" );
		JediPowerStopJK3MP( "drain" );
		duration		= Max( duration, animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) - now );
		const int delay = jkx::JediReCalcParryTimeJK3MP( spawnArgs, defense, duration );
		spawnArgs.SetInt( "saberDefenseDebounce", now + delay );
		if ( missile && parry ) {
			spawnArgs.SetInt( "missileGuardUntil", now + Max( duration, delay ) );
		}
	}
	if ( missile ) {
		return defense != jk2::jediDefense_t::NONE;
	}
	if ( defense == jk2::jediDefense_t::DODGE ) {
		const int until = now + jkx::JediDodgeTimeJK3MP( duration, rank, jkx::ForceClass( *this, "desann" ) );
		spawnArgs.SetInt( "parryTime", until );
		spawnArgs.SetInt( "parryReCalcTime", until );
	} else {
		// Jedi_SaberBlock makes a second, independent timing draw even
		// after BlockGo returned EVASION_NONE.
		if ( !flying ) {
			SaberActiveJK3MP( true, true );
		}
		const int delay = jkx::JediReCalcParryTimeJK3MP( spawnArgs, defense, duration );
		spawnArgs.SetInt( "parryReCalcTime", now + JediRandomJK3MP( delay + 1 ) );
		if ( jkx::TimerDone( spawnArgs, "parryTime", now ) ) {
			const int hold = tavion ? delay / 2 + JediRandomJK3MP( ( delay * 3 / 2 ) - delay / 2 + 1 )
									: ( rank >= jk2::RANK_LT_JG ? delay : ( 1 + JediRandomJK3MP( 2 ) ) * delay );
			spawnArgs.SetInt( "parryTime", now + hold );
		}
	}
	return true;
}

// Jedi_CheckFlipEvasions traces a shallow hull around the waist. The
// signed probe distance is intentional, including the left wall test.
jk2::jediDefense_t jkxNPC::JediFlipJK3MP( float side, bool occupied, bool attacking ) {
	const int			  now  = gameLocal.time;
	const idAnimBlend	 &legsPose = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const int			  wall	   = jkx::JediWallSideJK3MP( legsPose );
	if ( wall ) {
		if ( !jkx::JediWallReleaseJK3MP( wall, side, now - legsPose.GetStartTime( ), legsPose.GetEndTime( ) - now ) ) {
			return jk2::jediDefense_t::NONE;
		}
		const int release = animator.GetAnim( wall < 0 ? "BOTH_WALL_RUN_LEFT_FLIP" : "BOTH_WALL_RUN_RIGHT_FLIP" );
		if ( !release ) {
			return jk2::jediDefense_t::NONE;
		}
		idVec3 velocity = physicsObj.GetLinearVelocity( );
		velocity.x *= 0.5f;
		velocity.y *= 0.5f;
		velocity += viewAxis[ 1 ] * ( 150.0f * wall );
		physicsObj.SetLinearVelocity( velocity );
		jkx::JediEvadePoseJK3MP( animator, release, spawnArgs.GetInt( "weaponUntil" ) > now );
		StartSound( "snd_jump1", SND_CHANNEL_VOICE, 0, true, NULL );
		return jk2::jediDefense_t::OTHER;
	}
	const jk2::jediRank_t rank = static_cast<jk2::jediRank_t>( spawnArgs.GetInt( "rank" ) );
	const char			 *clip =
		jk2::JediLateralFlip( JediRandomJK3MP, jkx::ForceClass( *this, "desann" ), rank, occupied, side >= 0 );
	if ( !clip ) {
		return jk2::jediDefense_t::NONE;
	}
	const idVec3 right	= -viewAxis[ 1 ];
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	const float	 check	= side >= 0 ? -128.0f : 128.0f;
	idBounds	 hull	= physicsObj.GetBounds( );
	hull[ 0 ].z			= 0;
	hull[ 1 ].z			= 24;
	const int mask		= CONTENTS_SOLID | CONTENTS_MONSTERCLIP | CONTENTS_AAS_SOLID;
	trace_t	  trace;
	gameLocal.TraceBounds( this, trace, origin, origin + right * check, hull, mask, this );
	const bool wheel	= trace.fraction >= 1.0f;
	idVec3	   velocity = physicsObj.GetLinearVelocity( );
	if ( wheel ) {
		velocity   = right * ( side >= 0 ? -200.0f : 200.0f );
		velocity.z = 200;
	} else {
		const idEntity *hit	   = gameLocal.GetTraceEntity( trace );
		const float		facing = trace.c.normal * ( check < 0 ? right : -right );
		const float		speed  = velocity * viewAxis[ 0 ];
		if ( !jk2::JediCanUseWall( ( trace.c.contents & CONTENTS_AAS_SOLID ) != 0,
								   hit && hit != gameLocal.world && hit->IsType( idActor::Type ), facing, speed ) ) {
			return jk2::jediDefense_t::NONE;
		}
		float best = trace.fraction * check <= 32 ? check : 0;
		gameLocal.TraceBounds( this, trace, origin, origin - right * check, hull, mask, this );
		if ( best && trace.fraction >= 1.0f ) {
			clip	 = side > 0 ? "BOTH_WALL_FLIP_LEFT" : "BOTH_WALL_FLIP_RIGHT";
			velocity = right * ( side > 0 ? 150.0f : -150.0f );
		} else {
			if ( best && speed < 0 ) {
				return jk2::jediDefense_t::NONE;
			}
			const float distance = -check * trace.fraction;
			if ( distance <= 32 && ( !best || distance < best ) ) {
				best = -check;
			}
			if ( !best ) {
				return jk2::jediDefense_t::NONE;
			}
			clip = best > 0 ? "BOTH_WALL_RUN_RIGHT" : "BOTH_WALL_RUN_LEFT";
		}
		velocity.z = 590.0f / 2.25f;
	}
	const int anim = animator.GetAnim( clip );
	if ( !anim ) {
		return jk2::jediDefense_t::NONE;
	}
	const bool legs = wheel ? attacking : spawnArgs.GetInt( "weaponUntil" ) > now;
	jkx::JediEvadePoseJK3MP( animator, anim, legs );
	if ( wheel ) {
		spawnArgs.SetInt( "weaponUntil", now + animator.AnimLength( anim ) );
		jediChargeJK3MP = 0;
	}
	jediUpJK3MP = 0;
	physicsObj.SetLinearVelocity( velocity );
	spawnArgs.SetFloat( "forceJumpZStart", physicsObj.GetOrigin( ).z );
	StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
	return jkx::JediFlipResponseJK3MP( wheel );
}

bool jkxNPC::JediProjectBladeJK3MP( idActor &target, const idVec3 &oldBase, const idVec3 &oldTip ) {
	idVec3 incoming;
	idVec3 motion;
	float  gap;
	if ( !jkx::JediIncomingSwing( *this, target, jediBladeBaseJK3MP, jediBladeTipJK3MP, jediBladeBaseJK3MP - oldBase,
								  jediBladeTipJK3MP - oldTip, incoming, motion, gap ) ) {
		spawnArgs.SetInt( "parryTime", gameLocal.time - 1 );
		return false;
	}
	return JediBlockAtJK3MP( incoming, motion, gap, false );
}

void jkxNPC::JediEvasionJK3MP( idActor &target, const idVec3 &heading, const idVec3 &direction, float distance ) {
	const int now = gameLocal.time;
	if ( target.health <= 0 || target.spawnArgs.GetInt( "saberLockTime" ) > now ||
		 jkxSaberMoveController::IsPaired( &target ) ||
		 ( spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) &&
		   target.GetPainDebounceTime( ) > now ) ) {
		return;
	}
	const jkxMultiplayerPlayer *player =
		target.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &target ) : NULL;
	jkxNPC					 *npc	 = target.IsType( jkxNPC::Type ) && target.GetGameTitle( ) == jkx::GAME_JK3
										   ? static_cast<jkxNPC *>( &target )
										   : NULL;
	const jkx::saberFlight_t *flight = player ? &player->SaberFlight( ) : npc ? &npc->JediFlightJK3MP( ) : NULL;
	const bool				  flying = jkx::JediFlyingBladeJK3MP( spawnArgs );
	if ( flight && flight->rank && !jkx::TimerDone( spawnArgs, "taunting", now ) ) {
		spawnArgs.Delete( "taunting" );
		if ( !flying ) {
			SaberActiveJK3MP( true, true );
		}
	}
	// The MP caller checks blade zero of the first hilt. Never combine
	// samples from different attackers or across a gap in server decisions.
	idVec3			base;
	idVec3			tip;
	rvWeapon *weapon = player ? player->weapon : NULL;
	jkxWeaponSaber *saber =
		weapon && weapon->IsType( jkxWeaponSaber::Type ) ? static_cast<jkxWeaponSaber *>( weapon ) : NULL;
	const jkxSaberMoveController *moves = saber ? &saber->HeldMoves( ) : npc ? npc->arenaSaberMoves.get( ) : NULL;
	const bool held		= moves && !( flight && flight->rank ) && target.spawnArgs.GetBool( "saber_active", "1" ) &&
						  jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER;
	bool	   measured = held && moves->ReadBladeSample( 0, gameLocal.framenum, base, tip );
	if ( !measured && held && saber ) {
		measured = saber->ReadAttackingBlade( base, tip );
	}
	const bool swing = measured && moves->AttackingBlade( );
	const bool sampled =
		measured && jkx::JediBladeSampleJK3MP( jediBladeOwnerJK3MP.GetEntity( ) == &target, now - jediBladeTimeJK3MP,
											   jkx::NPC_BEGIN_MS * 2, ( base - jediBladeBaseJK3MP ).LengthSqr( ),
											   jkx::SABER_MAX_POSE_STEP );
	const idVec3 oldBase = jediBladeBaseJK3MP;
	const idVec3 oldTip	 = jediBladeTipJK3MP;
	jediBladeOwnerJK3MP	 = measured ? &target : NULL;
	if ( measured ) {
		jediBladeBaseJK3MP = base;
		jediBladeTipJK3MP  = tip;
		jediBladeTimeJK3MP = now;
	}
	const bool canProject = sampled && !flying && jkx::TimerDone( spawnArgs, "parryReCalcTime", now ) &&
							spawnArgs.GetInt( "saberDefenseDebounce" ) <= now;
	if ( canProject && swing && JediProjectBladeJK3MP( target, oldBase, oldTip ) ) {
		return;
	}
	const bool lightning = player ? player->ForceGlowStateMP( ).lightningUntil > player->ForceGlowTimeMP( )
								  : npc && npc->spawnArgs.GetBool( "force_lightning" );
	const bool throwing	 = flight && flight->rank && !flight->returning;
	const bool attacking = swing || lightning || throwing;
	if ( JediRandomJK3MP( 101 ) >= jkx::JediEvasionChanceJK3MP( swing, lightning ) ) {
		return;
	}
	idVec3 toward = jkx::OutcastActorOrigin( *this ) - jkx::OutcastActorOrigin( target );
	toward.Normalize( );
	const bool	 stationary = heading == vec3_origin;
	const idVec3 facing		= stationary || lightning || throwing ? target.viewAxis[ 0 ] : heading;
	if ( 0.25f + gameLocal.random.RandomFloat( ) * 0.75f >= facing * toward ) {
		return;
	}
	int aggression = spawnArgs.GetInt( "aggression", "3" );
	int choice	   = 0;
	if ( spawnArgs.GetInt( "weaponUntil" ) > now || flying ) {
		if ( JediRandomJK3MP( 11 ) < aggression ) {
			return;
		}
		choice = 100;
	} else if ( lightning ) {
		choice = 100;
	} else if ( throwing ) {
		idVec3		toMe	 = jkx::OutcastActorOrigin( *this ) - flight->position;
		const float gap		 = toMe.Normalize( );
		idVec3		velocity = flight->velocity;
		velocity.Normalize( );
		if ( !JediRandomJK3MP( 4 ) ) {
			aggression =
				jkx::JediClampAggression( aggression + 1, jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player,
										  jkx::ForceClass( *this, "desann" ) );
			spawnArgs.SetInt( "aggression", aggression );
		}
		if ( velocity * toMe > 0.5f && gap < 200 ) {
			choice = gap < 100 ? 3 + JediRandomJK3MP( 4 ) : JediRandomJK3MP( 9 );
		}
	}
	if ( !choice ) {
		if ( distance > 80 || !attacking ) {
			if ( stationary || JediRandomJK3MP( 11 ) < aggression ) {
				return;
			}
			choice = 100;
		} else {
			choice = jk2::JediCloseDefense( JediRandomJK3MP, viewAxis[ 0 ] * direction, distance, aggression );
		}
	}
	const int  rank		 = spawnArgs.GetInt( "rank" );
	const bool parryDone = jkx::TimerDone( spawnArgs, "parryTime", now );
	const bool push		 = rank == jk2::RANK_ENSIGN || rank > jk2::RANK_LT_JG;
	const bool acrobat	 = ( rank == jk2::RANK_CREWMAN || rank > jk2::RANK_LT_JG ) &&
						   !spawnArgs.GetBool( "no_acrobatics" ) && spawnArgs.GetInt( "forceRageRecoveryTime" ) < now &&
						   !spawnArgs.GetBool( "force_rage" ) &&
						   !jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), now );
	jk2::jediEvade_t action = jk2::jediEvade_t::NONE;
	if ( choice <= 3 ) {
		if ( push && parryDone ) {
			JediPowerStartJK3MP( "push" );
		}
	} else if ( choice > 12 || flying ) {
		if ( !JediRandomJK3MP( 6 ) || !JediStrafeJK3MP( target, true ) ) {
			action = jk2::JediFailedStrafe( JediRandomJK3MP, lightning, throwing, distance, attacking, aggression,
											parryDone, push, acrobat );
			if ( action == jk2::jediEvade_t::PUSH ) {
				JediPowerStartJK3MP( "push" );
			} else if ( action == jk2::jediEvade_t::JUMP ) {
				const jk2::jediJumpGuard_t jump = jk2::JediJumpGuard( JediRandomJK3MP );
				jediChargeJK3MP					= 480;
				jediForwardJK3MP				= jump.forward;
				spawnArgs.SetInt( "jumpChaseDebounce", now + jump.chaseDelay );
				spawnArgs.SetInt( "saberBlocked", jump.lowerRight ? jkx::LS_PARRY_LR : jkx::LS_PARRY_LL );
			}
		} else if ( acrobat && !JediRandomJK3MP( 6 ) ) {
			jediChargeJK3MP = 320;
			spawnArgs.SetInt( "jumpChaseDebounce", now + 2000 + JediRandomJK3MP( 3001 ) );
		}
	}
	if ( canProject && jkx::JediLateBlockJK3MP( choice, action, flying, swing ) ) {
		JediProjectBladeJK3MP( target, oldBase, oldTip );
	}
	spawnArgs.Delete( "walking" );
	spawnArgs.Delete( "taunting" );
}

void jkxNPC::RecordParryJK3MP( const idVec3 &point, bool counter ) {
	// parryTime may expire before the next NPC command. A later missile
	// prediction must not replace the quadrant that won the counter.
	const idVec3 eye  = GetEyePosition( );
	idVec3		 flat = point - eye;
	flat.z			  = 0;
	flat.Normalize( );
	const jkx::saberMoveName_t guard =
		jkx::JediGuardMoveJK3MP( jkx::SaberParryQuadrant( true, point.z - eye.z, flat * -viewAxis[ 1 ] ), !counter );
	if ( counter ) {
		spawnArgs.SetInt( "confirmedParry", guard );
	}
	spawnArgs.SetInt( "saberBlocked", guard );
	const int anim = animator.GetAnim( jkxSaberMoveController::Clip( guard, spawnArgs.GetInt( "saberAnimLevel" ) ) );
	if ( anim && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != anim ) {
		animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
	}
}

void jkxNPC::JediCombatEventsJK3MP( ) {
	const int flags = spawnArgs.GetInt( "saberEventFlags" );
	if ( !flags ) {
		return;
	}
	const int  now		  = gameLocal.time;
	const bool friendly	  = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
	const bool desann	  = jkx::ForceClass( *this, "desann" );
	int		   aggression = spawnArgs.GetInt( "aggression", "3" );
	int		   pending	  = flags;
	if ( flags & jk2::SEF_PARRIED ) {
		jediParriedJK3MP = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "confirmedParry" ) );
		spawnArgs.Delete( "confirmedParry" );
		spawnArgs.SetInt( "parryTime", now - 1 );
		const bool					   advance	= GetEnemy( ) && jkxSaberMoveController::InKnockaway( GetEnemy( ) );
		const jkx::jediClashResponse_t response = jkx::JediParryResponse( JediRandomJK3MP, advance );
		if ( response.aggression ) {
			aggression = jkx::JediClampAggression( aggression + response.aggression, friendly, desann );
		}
		if ( response.style ) {
			JediAdjustStyleJK3MP( spawnArgs.GetInt( "saberAnimLevel" ) + response.style );
		}
		pending &= ~jk2::SEF_PARRIED;
	}
	// Leave the hit pending through weapon recovery. Other events from this
	// swing must still be consumed during the current decision.
	if ( ( flags & jk2::SEF_HITENEMY ) && spawnArgs.GetInt( "weaponUntil" ) <= now ) {
		if ( !JediRandomJK3MP( 2 ) ) {
			aggression		= jkx::JediClampAggression( aggression - 1, friendly, desann );
			const idStr key = va( "jediSpeechDebounceTime%d_%d", GetInstance( ), int( jkx::ArenaNPCSide( *this ) ) );
			const int event = jk2::JediHitGloat( JediRandomJK3MP, now, spawnArgs.GetInt( "blockedSpeechDebounceTime" ),
												 gameLocal.world->spawnArgs.GetInt( key ), GetPainDebounceTime( ) );
			if ( event ) {
				AddVoiceEventJK3MP( "snd_gloat", event, 3000 );
				spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 3000 );
				gameLocal.world->spawnArgs.SetInt( key, now + 3000 );
			}
		}
		if ( !JediRandomJK3MP( 3 ) ) {
			JediAdjustStyleJK3MP( spawnArgs.GetInt( "saberAnimLevel" ) + 1 );
		}
		pending &= ~jk2::SEF_HITENEMY;
	}
	if ( flags & jk2::SEF_BLOCKED ) {
		const bool					   broken = jkx::SaberInBrokenParry( ArenaSaberMoves( ).Current( ) );
		const jkx::jediClashResponse_t response =
			jkx::JediBlockedResponse( JediRandomJK3MP, broken, jkx::JediFlyingBladeJK3MP( spawnArgs ) );
		if ( response.aggression ) {
			aggression = jkx::JediClampAggression( aggression + response.aggression, friendly, desann );
		}
		if ( response.style ) {
			JediAdjustStyleJK3MP( spawnArgs.GetInt( "saberAnimLevel" ) + response.style );
		}
		pending &= ~jk2::SEF_BLOCKED;
	}
	if ( ( flags & jk2::SEF_DEFLECTED ) && !JediRandomJK3MP( 4 ) ) {
		JediAdjustStyleJK3MP( spawnArgs.GetInt( "saberAnimLevel" ) - 1 );
	}
	if ( ( flags & jk2::SEF_HITOBJECT ) && !JediRandomJK3MP( 4 ) ) {
		JediAdjustStyleJK3MP( spawnArgs.GetInt( "saberAnimLevel" ) - 1 );
	}
	spawnArgs.SetInt( "aggression", aggression );
	spawnArgs.SetInt( "saberEventFlags", pending & ~( jk2::SEF_DEFLECTED | jk2::SEF_HITOBJECT ) );
}
