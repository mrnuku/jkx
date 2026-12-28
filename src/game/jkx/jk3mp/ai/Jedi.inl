// Copyright (C) 2026 JKX
#include "Jedi.h"
#include "JediForce.h"
#include "../../jk3/weapon/SaberEquipment.h"
#include "../../ai/JediPrediction.h"
#include "../../ai/JediDirection.h"
#include "../../ai/JediJump.h"

namespace jkx {

static bool JediRollPoseJK3MP( const char *clip ) {
	return !idStr::Cmp( clip, "BOTH_ROLL_F" ) || !idStr::Cmp( clip, "BOTH_ROLL_B" ) ||
		   !idStr::Cmp( clip, "BOTH_ROLL_L" ) || !idStr::Cmp( clip, "BOTH_ROLL_R" );
}

// BG_InRoll additionally admits a timed rolling get-up. Neither predicate
// treats the similarly named saber roll-stab as a movement roll.
static bool JediRollingJK3MP( const char *clip, int remaining ) {
	return remaining > 0 && ( JediRollPoseJK3MP( clip ) || !idStr::Cmpn( clip, "BOTH_GETUP_FROLL_", 17 ) ||
							  !idStr::Cmpn( clip, "BOTH_GETUP_BROLL_", 17 ) );
}

static bool JediFlyingBladeJK3MP( const idDict &args ) {
	return args.GetBool( "saberInFlight" ) || args.GetBool( "saber_inflight" );
}

} // namespace jkx

bool jkxNPC::JediJumpingJK3MP( idEntity *goal ) {
	if ( !spawnArgs.FindKey( "forceJumpChasing" ) ) {
		return false;
	}
	if ( physicsObj.OnGround( ) ) {
		spawnArgs.Delete( "forceJumpChasing" );
		spawnArgs.Delete( "forceJumpZStart" );
		return false;
	}
	if ( !goal || jkx::TimerDone( spawnArgs, "forceJumpChasing", gameLocal.time ) ) {
		return false;
	}
	jediFocusJK3MP = goal;
	TurnToward( jkx::ArenaSenseOrigin( *goal ) );
	return true;
}

// NPC_FaceEnemy uses the opponent itself for the chase jump, without
// a projectile lead, saber throw pitch offset or backward attack facing.
bool jkxNPC::JediFacingJumpJK3MP( idEntity &goal, const idVec3 &spot ) {
	const idVec3 point	 = goal.IsType( idActor::Type ) ? jk2::ActorHeadSpot( static_cast<idActor &>( goal ) ) : spot;
	idAngles	 desired = ( point - jk2::ActorHeadSpot( *this ) ).ToAngles( );
	desired.Normalize360( );
	return jk2::JediFacingEnemy( desired.yaw, idMath::AngleNormalize360( move.current_yaw ), desired.pitch,
								 idMath::AngleNormalize360( lookAng.pitch ) );
}

bool jkxNPC::JediTryJumpJK3MP( idEntity *target, const idVec3 &spot ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetBool( "no_acrobatics" ) || !jkx::TimerDone( spawnArgs, "jumpChaseDebounce", now ) ) {
		return false;
	}
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool		   rolling = jkx::JediRollingJK3MP( legs.AnimFullName( ), legs.GetEndTime( ) - now );
	const bool actor   = target && target->IsType( idActor::Type );
	if ( !jkx::JediJumpGoalJK3MP( actor, actor && target->GetPhysics( )->HasGroundContacts( ),
								  jk2::InKnockdown( legs, now ), rolling, legs.GetEndTime( ) - now ) ) {
		return false;
	}
	const idVec3			   start = physicsObj.GetOrigin( );
	const idVec3			   delta = spot - jkx::OutcastActorOrigin( *this );
	const jk2::jediChaseStep_t step	 = jk2::JediChaseStep( health, delta.ToVec2( ).Length( ), delta.z );
	if ( step == jk2::jediChaseStep_t::NONE ) {
		return false;
	}
	if ( step == jk2::jediChaseStep_t::FORCE_JUMP ) {
		idVec3	   landing	 = start + delta;
		const bool enemyGoal = target && target == GetEnemy( );
		// Raven accumulates offsets each try, then aims directly at the
		// enemy if none of the ten candidates have support within 128.
		for ( int i = 0; enemyGoal && i < 10; ++i ) {
			const idBounds &bounds = target->GetPhysics( )->GetBounds( );
			landing.x += bounds[ jk2::RandomInteger( gameLocal.random, 2 ) ].x * 1.25f;
			landing.y += bounds[ jk2::RandomInteger( gameLocal.random, 2 ) ].y * 1.25f;
			trace_t hit;
			gameLocal.TraceBounds( this, hit, landing, landing - idVec3( 0, 0, 128 ), physicsObj.GetBounds( ),
								   physicsObj.GetClipMask( ), target );
			if ( hit.fraction < 1 ) {
				break;
			}
			if ( i == 9 ) {
				landing = start + delta;
			}
		}
		const float gravity	 = -physicsObj.GetGravity( ).z;
		const int	arc		 = PreferredChaseArc( start, landing, target, gravity, g_gravity.GetFloat( ) );
		idVec3		velocity = landing - start;
		const float duration = velocity.Normalize( ) / chaseSpeeds[ arc ];
		velocity *= chaseSpeeds[ arc ];
		velocity.z		 = jkx::BobaJumpVelocityJK3MP( velocity.z, duration, gravity );
		const bool	fett = jkx::ForceClass( *this, "bobafett" );
		const char *clip =
			jkx::JediFlipJumpJK3MP( spawnArgs.GetInt( "rank" ), fett ) ? "BOTH_FLIP_F" : "BOTH_FORCEJUMP1";
		spawnArgs.SetInt( fett ? "bobaWeaponUntil" : "weaponUntil", now + jkx::PlayClipJK3MP( animator, clip ) );
		physicsObj.SetLinearVelocity( velocity );
		spawnArgs.SetFloat( "forceJumpZStart", jkx::OutcastActorOrigin( *this ).z );
		if ( fett ) {
			spawnArgs.SetInt( "jetPackTime", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		} else {
			StartSoundShader( declManager->FindSound( "jk3/anim/weapons/force/jump" ), SND_CHANNEL_BODY, 0, true,
							  NULL );
		}
		spawnArgs.SetInt( "forceJumpChasing", now + 2000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
	} else {
		if ( target && target == GetEnemy( ) ) {
			MoveToEnemy( );
		}
		if ( step == jk2::jediChaseStep_t::JUMP && physicsObj.OnGround( ) ) {
			idVec3 velocity = physicsObj.GetLinearVelocity( );
			velocity.z		= jkx::normalJumpVelocity;
			physicsObj.SetLinearVelocity( velocity );
		}
	}
	jediCommandJK3MP	 = true;
	jediForwardJK3MP	 = 127;
	jediRightJK3MP		 = 0;
	move.fl.idealRunning = true;
	spawnArgs.SetInt( "jumpChaseDebounce", now + 2000 + jk2::RandomInteger( gameLocal.random, 3001 ) );
	spawnArgs.Delete( "duck" );
	if ( jediDuckJK3MP ) {
		SetCombatPointCrouch( false );
		jediDuckJK3MP = false;
	}
	return true;
}

static bool JediSightJK3MP( jkxNPC &self, idEntity &target ) {
	const idVec3 eyes = jk2::ActorHeadSpot( self );
	return jkx::ClearSightJK3MP( self, target, eyes, jkx::ArenaSenseOrigin( target ), 3 ) ||
		   ( target.IsType( idActor::Type ) &&
			 jkx::ClearSightJK3MP( self, target, eyes, jk2::ActorHeadSpot( static_cast<idActor &>( target ) ), 3 ) );
}

static void JediPursuitSpeechJK3MP( jkxNPC &self, idEntity &target, int reach, bool hunting ) {
	const int	now	  = gameLocal.time;
	const idStr key	  = va( "jediSpeechDebounceTime%d_%d", self.GetInstance( ), int( jkx::ArenaNPCSide( self ) ) );
	const int	event = jk2::JediPursuitSpeech(
		JediRandomJK3MP,
		[ &self, &target ]( ) {
			return JediSightJK3MP( self, target );
		},
		reach, hunting, now, self.spawnArgs.GetInt( "blockedSpeechDebounceTime" ),
		gameLocal.world->spawnArgs.GetInt( key ) );
	if ( !event ) {
		return;
	}
	if ( event > 0 ) {
		self.AddVoiceEventJK3MP( hunting ? "snd_jlost" : "snd_jchase", event, 3000 );
	}
	// A far approach reserves both clocks even when LOS suppresses
	// the sample. Hunting reserves them only on an actual loss.
	self.spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 3000 );
	gameLocal.world->spawnArgs.SetInt( key, now + 3000 );
}

bool jkxNPC::JediWatchPointJK3MP( idVec3 &point ) {
	idEntity  *focus   = jediFocusJK3MP.GetEntity( );
	const bool victory = focus && focus == jediVictimJK3MP.GetEntity( );
	if ( !focus || health <= 0 || aifl.scripted || CinematicOrder( ) ||
		 ( !victory && ( focus->health <= 0 || jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER ) ) ) {
		return false;
	}
	point = focus->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( focus ) )
										   : focus->GetPhysics( )->GetOrigin( );
	if ( focus == GetEnemy( ) ) {
		const idVec3 eyes = jk2::ActorHeadSpot( *this );
		if ( jkx::JediHoldViewJK3MP( jkx::TimerDone( spawnArgs, "noturn", gameLocal.time ),
									 spawnArgs.GetBool( "force_grip" ), spawnArgs.GetInt( "force_grip_level" ) ) ) {
			point = eyes + idAngles( lookAng.pitch, move.current_yaw, 0 ).ToForward( ) * 128;
			return true;
		}
		const char *pose = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
		if ( jkx::JediFlyingBladeJK3MP( spawnArgs ) ) {
			idAngles angles = ( point - eyes ).ToAngles( );
			angles.pitch += 10;
			point = eyes + angles.ToForward( ) * 128;
		} else if ( !idStr::Icmp( pose, "BOTH_A2_STABBACK1" ) || !idStr::Icmp( pose, "BOTH_CROUCHATTACKBACK1" ) ||
					!idStr::Icmp( pose, "BOTH_ATTACK_BACK" ) ) {
			point = eyes - ( point - eyes );
		}
	}
	return true;
}

void jkxNPC::JediPatrolJK3MP( ) {
	bool	   immediate = false;
	const bool lit		 = spawnArgs.GetBool( "saber_active" ) && !spawnArgs.GetInt( "saberHolstered" );
	if ( !spawnArgs.GetBool( "look_for_enemies" ) ||
		 ( ( spawnArgs.GetInt( "spawnflags" ) & 16 ) && spawnArgs.FindKey( "noClipPreviousMoveType" ) ) ) {
		return;
	}
	const int			   now	   = gameLocal.time;
	const jkx::npcTeamMP_t sought  = jkx::ArenaNPCSide( *this, true );
	const idVec3		   origin  = jkx::OutcastActorOrigin( *this );
	int					   count   = spawnArgs.GetInt( "investigateCount" );
	idEntity			  *best	   = NULL;
	float				   closest = idMath::INFINITY;
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( !candidate || !( candidate->IsType( idPlayer::Type ) || candidate->IsType( jkxNPC::Type ) ) ||
			 jkx::ArenaNPCSide( *candidate ) != sought || !ValidEnemyJK3MP( *candidate, false ) ||
			 !SharesPVS( *candidate ) ) {
			continue;
		}
		const float distance = ( jkx::ArenaSenseOrigin( *candidate ) - origin ).LengthSqr( );
		if ( !candidate->IsType( idPlayer::Type ) && distance >= closest ) {
			continue;
		}
		best	= candidate;
		closest = distance;
		immediate = jkx::JediPatrolAttackJK3MP( distance, count, lit );
		// A thrown saber heading toward us provokes an attack before the
		// architecture LOS check, even if its owner is still far away.
		if ( !immediate && !candidate->spawnArgs.GetInt( "saberHolstered" ) ) {
			const jkx::saberFlight_t *flight = NULL;
			if ( candidate->IsType( jkxMultiplayerPlayer::Type ) ) {
				const jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( candidate );
				if ( player->HasThrownSaberJK3MP( ) ) {
					flight = &player->SaberFlight( );
				}
			} else if ( candidate->IsType( jkxNPC::Type ) &&
						static_cast<jkxNPC *>( candidate )->GetGameTitle( ) == jkx::GAME_JK3 ) {
				const jkxNPC *npc = static_cast<jkxNPC *>( candidate );
				if ( jkx::HasThrownSaberJK3MP( npc->JediFlightJK3MP( ).rank != 0, npc->jediRetrieveAfter ) ) {
					flight = &npc->JediFlightJK3MP( );
				}
			}
			if ( flight ) {
				idVec3		toMe	  = origin - flight->position;
				idVec3		velocity  = flight->velocity;
				const float saberDist = toMe.Normalize( );
				velocity.Normalize( );
				immediate = jkx::JediIncomingBladeJK3MP( saberDist, velocity * toMe );
			}
		}
		if ( immediate ) {
			break;
		}
	}
	if ( !best ) {
		// A candidate behind cover still blocks erosion.
		JediErosionJK3MP( );
		return;
	}
	if ( !immediate ) {
		if ( !JediSightJK3MP( *this, *best ) ) {
			return;
		}
		// Raven's staged watch is keyed on slot zero, even on a server.
		if ( !best->entityNumber ) {
			if ( jkx::TimerDone( spawnArgs, "watchTime", now ) ) {
				if ( !spawnArgs.FindKey( "watchTime" ) ) {
					spawnArgs.SetInt( "watchTime", now + 3000 + JediRandomJK3MP( 2001 ) );
					return;
				}
				if ( !count ) {
					AddVoiceEventJK3MP( "snd_jdetected", 1 + JediRandomJK3MP( 3 ), 3000 );
				}
				spawnArgs.SetInt( "investigateCount", ++count );
				spawnArgs.SetInt( "watchTime", now + 4000 + JediRandomJK3MP( 6001 ) );
			}
			if ( closest < 440 * 440 || count >= 2 ) {
				jediFocusJK3MP = best;
				if ( closest < 330 * 330 && !jkx::JediFlyingBladeJK3MP( spawnArgs ) ) {
					SaberActiveJK3MP( true, true );
				}
			} else if ( closest < 550 * 550 || count == 1 ) {
				// Raven checks the timer again after resetting it above.
				if ( jkx::TimerDone( spawnArgs, "watchTime", now ) ) {
					jediFocusJK3MP = best;
				}
			} else {
				LookAtEntity( best, MS2SEC( spawnArgs.GetInt( "watchTime" ) - now ) );
			}
			return;
		}
	}
	if ( SetEnemy( best ) ) {
		// Patrol explicitly overrides G_SetEnemy's initial rating.
		spawnArgs.SetInt( "aggression", 3 );
		spawnArgs.SetInt( "enemyCheckDebounceTime", now + 3000 + JediRandomJK3MP( 7001 ) );
	}
}

bool jkxNPC::JediMoveClearJK3MP( int forward, int right, bool reset ) {
	if ( ( !forward && !right ) || jediUpJK3MP > 0 || !physicsObj.OnGround( ) ) {
		return true;
	}
	const idMat3 yaw   = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	const idVec3 probe = physicsObj.GetOrigin( ) + ( yaw[ 0 ] * forward - yaw[ 1 ] * right ) * 0.5f;
	idVec3		 destination;
	float		 travel;
	const char	*result;
	if ( ProbeGroundMove( probe, move.goalEntity.GetEntity( ), GetEnemy( ), destination, travel, result, reset,
						  CONTENTS_AAS_SOLID ) ) {
		return true;
	}
	if ( reset ) {
		// Stop at walls, but reverse both components at a drop.
		const bool drop	 = !idStr::Cmp( result, "drop" );
		jediForwardJK3MP = jkx::JediUnsafeAxisJK3MP( forward, drop );
		jediRightJK3MP	 = jkx::JediUnsafeAxisJK3MP( right, drop );
	}
	return false;
}

bool jkxNPC::JediStrafeJK3MP( idEntity &target, bool defensive ) {
	const int now = gameLocal.time;
	if ( ( !defensive && !jkx::TimerDone( spawnArgs, "noStrafe", now ) ) ||
		 !jkx::TimerDone( spawnArgs, "strafeLeft", now ) || !jkx::TimerDone( spawnArgs, "strafeRight", now ) ) {
		return false;
	}
	if ( !defensive && JediRandomJK3MP( 5 ) ) {
		spawnArgs.SetInt( "noStrafe", now + 1000 + JediRandomJK3MP( 2001 ) );
		return false;
	}
	// Keep pressing a won saber lock while the opponent is in pain.
	if ( spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) && target.IsType( idActor::Type ) &&
		 static_cast<idActor &>( target ).GetPainDebounceTime( ) > now ) {
		return false;
	}
	const int until = now + ( defensive ? 300 + JediRandomJK3MP( 701 ) : 1000 + JediRandomJK3MP( 2001 ) );
	int		  side	= JediRandomJK3MP( 2 ) ? -127 : 127;
	if ( !JediMoveClearJK3MP( jediForwardJK3MP, side, false ) ) {
		side = -side;
		if ( !JediMoveClearJK3MP( jediForwardJK3MP, side, false ) ) {
			return false;
		}
	}
	spawnArgs.SetInt( side < 0 ? "strafeLeft" : "strafeRight", until );
	spawnArgs.SetInt( "noStrafe", until + JediRandomJK3MP( defensive ? 1001 : 4001 ) );
	if ( !defensive ) {
		spawnArgs.SetInt( "walking", until );
	}
	return true;
}

void jkxNPC::JediTimersApplyJK3MP( ) {
	const int now = gameLocal.time;
	idVec3	  point;
	if ( !jediRightJK3MP && JediWatchPointJK3MP( point ) ) {
		const float desired = ( point - jk2::ActorHeadSpot( *this ) ).ToYaw( );
		jediRightJK3MP		= jkx::JediStrafeCommand( desired, idMath::AngleNormalize360( move.current_yaw ),
													  !jkx::TimerDone( spawnArgs, "strafeLeft", now ),
													  !jkx::TimerDone( spawnArgs, "strafeRight", now ) );
	}
	int		  forward		   = spawnArgs.GetInt( "moveforward" );
	int		  back			   = spawnArgs.GetInt( "moveback" );
	int		  none			   = spawnArgs.GetInt( "movenone" );
	int		  left			   = spawnArgs.GetInt( "moveleft" );
	int		  right			   = spawnArgs.GetInt( "moveright" );
	int		  center		   = spawnArgs.GetInt( "movecenter" );
	const int requestedForward = jediForwardJK3MP;
	jediForwardJK3MP		   = jkx::JediForwardCommand( JediRandomJK3MP, now, requestedForward, forward, back, none );
	if ( requestedForward && !jediForwardJK3MP ) {
		jediRightJK3MP = jkx::JediRemainingAxisJK3MP( jediRightJK3MP );
	}
	const int requestedRight = jediRightJK3MP;
	jediRightJK3MP			 = jk2::JediLateralCommand( JediRandomJK3MP, now, requestedRight, left, right, center );
	if ( requestedRight && !jediRightJK3MP ) {
		jediForwardJK3MP = jkx::JediRemainingAxisJK3MP( jediForwardJK3MP );
	}
	spawnArgs.SetInt( "moveforward", forward );
	spawnArgs.SetInt( "moveback", back );
	spawnArgs.SetInt( "movenone", none );
	spawnArgs.SetInt( "moveleft", left );
	spawnArgs.SetInt( "moveright", right );
	spawnArgs.SetInt( "movecenter", center );
	move.fl.idealRunning =
		!jk2::JediWalkButton( jediForwardJK3MP, now, spawnArgs.GetInt( "walking" ), spawnArgs.GetInt( "taunting" ) );
}

void jkxNPC::JediGaitJK3MP( idVec3 &delta ) {
	// A timer or enemy reaction cleared the exact navigation moveDir.
	// Convert the surviving local cmd bytes through PM_CmdScale.
	int forward = jediForwardJK3MP;
	int right	= jediRightJK3MP;
	if ( !move.fl.idealRunning ) {
		const int walk = int( jkx::GaitSpeed( spawnArgs, false ) );
		forward		   = jkx::JediWalkAxisJK3MP( forward, walk );
		right		   = jkx::JediWalkAxisJK3MP( right, walk );
	}
	delta.Set( forward, -right, 0 );
	const int strength = Max( idMath::Abs( forward ), idMath::Abs( right ) );
	if ( strength ) {
		delta.Normalize( );
		const int run =
			jkx::RunSpeedJK3MP( spawnArgs.GetString( "npc_class" ), int( jkx::GaitSpeed( spawnArgs, true ) ) );
		delta *= jkx::DuckWishSpeed( run * ( strength / 127.0f ), run, move.fl.crouching, physicsObj.OnGround( ) ) *
				 MS2SEC( gameLocal.GetMSec( ) );
	}
}

bool jkxNPC::JediStepJK3MP( const idVec3 &spot, bool request, bool retreat, bool contact, bool useSeek ) {
	const bool advance = request && !contact && MoveToEnemy( );
	const bool moving  = advance && move.moveCommand == MOVE_TO_ENEMY;
	if ( !moving && move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	// Contact with the goal ends a native chase, but we can still back away.
	if ( moving || ( request && retreat && ( contact || advance ) ) ) {
		// Reverse the selected route after navigation, as Jedi_Move does.
		idVec3 dir = ( moving && useSeek ? move.seekPos : spot ) - physicsObj.GetOrigin( );
		dir.z	   = 0;
		dir.Normalize( );
		const idMat3 yaw  = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		const int	 sign = retreat ? -1 : 1;
		jediForwardJK3MP  = sign * jkx::MoveCommandByte( dir * yaw[ 0 ] );
		jediRightJK3MP	  = sign * jkx::MoveCommandByte( -( dir * yaw[ 1 ] ) );
	}
	return moving;
}

void jkxNPC::JediPursueJK3MP( idEntity &target, bool destroyer ) {
	const int  now			 = gameLocal.time;
	const bool chase		 = spawnArgs.GetBool( "chaseEnemies", "1" );
	const bool grounded		 = physicsObj.OnGround( );
	const bool actor		 = target.IsType( idActor::Type );
	const bool enemyGrounded = !actor || target.GetPhysics( )->HasGroundContacts( );
	// Only the primary hilt's first blade contributes to codemp reach.
	const idDict			  *primary = jkx::SaberDefinition( spawnArgs.GetString( "saber" ) );
	const float				   blade   = primary ? primary->GetFloat( "saberLength", "32" ) : 0.0f;
	const jkx::jediEnemyInfo_t info	   = jkx::JediEnemyInfo( *this, target, blade );
	const int				   reach   = int( info.distance );
	const idVec3			   spot	   = jkx::ArenaSenseOrigin( target );
	if ( JediJumpingJK3MP( &target ) ) {
		if ( destroyer ) {
			JediDestroyerAttackJK3MP( reach );
			return;
		}
		JediAttackDecideJK3MP( target, reach );
		return;
	}
	jediFocusJK3MP			 = &target;
	const bool	 enemyMove	 = move.moveCommand == MOVE_TO_ENEMY;
	const bool	 blocked	 = enemyMove && move.goalEntity.GetEntity( ) == &target && move.fl.blocked;
	const bool	 contact	 = blocked && move.obstacle.GetEntity( ) == &target;
	const bool	 retry		 = blocked && jediBlockedGoalJK3MP.GetEntity( ) == &target;
	const idVec3 blockedDest = jediBlockedDestJK3MP;
	if ( !chase && enemyMove ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !jkx::JediPowerHeldJK3MP( spawnArgs.GetBool( "force_grip" ), spawnArgs.GetInt( "force_grip_level" ) ) &&
		 !jkx::ClearPathToSpot( *this, &target, info.destination ) ) {
		const bool recent =
			jk2::JediRecentOpponent( now, spawnArgs.GetInt( "enemyLastSeenTime" ),
									 spawnArgs.GetInt( "seenDuelEnemy" ) == gameLocal.GetSpawnId( &target ) );
		if ( recent || JediSightJK3MP( *this, target ) ) {
			if ( JediFacingJumpJK3MP( target, spot ) && JediTryJumpJK3MP( &target, spot ) ) {
				return;
			}
		}
		const bool			  interested = spawnArgs.GetInt( "aggression", "3" ) > 1;
		const bool			  routed	 = interested && chase && grounded && MoveToEnemy( );
		const jk2::jediHunt_t hunt		 = jk2::JediHuntResult( routed, move.fl.done, blocked, interested && !chase );
		if ( hunt == jk2::jediHunt_t::FOLLOW_ROUTE || hunt == jk2::jediHunt_t::HOLD_POSITION ) {
			JediPursuitSpeechJK3MP( *this, target, reach, true );
			return;
		}
		// A route request may clear the obstruction. Combat retries the
		// previous destination without FollowLeader's timer reset.
		if ( retry && JediTryJumpJK3MP( NULL, blockedDest ) ) {
			return;
		}
	}
	// A failed hunt still runs the distance decision and refreshes the
	// sight timestamp. Only grounded clients update the remembered origin.
	if ( jk2::JediUpdateLastSeenLocation( false, actor, grounded, enemyGrounded ) ) {
		spawnArgs.SetVector( "enemyLastSeenLocation", spot );
	}
	spawnArgs.SetInt( "enemyLastSeenTime", now );
	spawnArgs.SetInt( "seenDuelEnemy", gameLocal.GetSpawnId( &target ) );
	if ( destroyer ) {
		// The melee cultist skips roaming and strafing. Jedi_Advance
		// still follows the ordinary blocked-path and jump checks.
		const bool friendly = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player;
		spawnArgs.SetInt( "aggression",
						  jkx::JediClampAggression( spawnArgs.GetInt( "aggression", "3" ) + 5, friendly, false ) );
		if ( chase && grounded && MoveToEnemy( ) ) {
			move.fl.running = true;
		}
		TurnToward( spot );
		JediDestroyerAttackJK3MP( reach );
		return;
	}
	int aggression = spawnArgs.GetInt( "aggression", "3" );
	if ( jkx::JediRefreshRoam( spawnArgs, now, JediRandomJK3MP ) ) {
		if ( spawnArgs.GetBool( "force_rage" ) || spawnArgs.GetInt( "forceRageRecoveryTime" ) > now ) {
			const int change = spawnArgs.GetBool( "force_rage" )
								   ? JediRandomJK3MP( 4 )
								   : jkx::JediRecoveringRageJK3MP( JediRandomJK3MP( 32768 ) );
			aggression =
				jkx::JediClampAggression( aggression + change, jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player,
										  jkx::ForceClass( *this, "desann" ) );
			spawnArgs.SetInt( "aggression", aggression );
		}
		const int delta =
			actor ? jkx::JediRoamAggression(
						jkxWeaponFire::Equipped( target ),
						target.spawnArgs.GetBool( "saber_active", target.IsType( idPlayer::Type ) ? "1" : "0" ), reach,
						target.spawnArgs.GetInt( "attackDebounceTime" ), now, false )
				  : 0;
		if ( delta ) {
			aggression =
				jkx::JediClampAggression( aggression + delta, jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player,
										  jkx::ForceClass( *this, "desann" ) );
			spawnArgs.SetInt( "aggression", aggression );
		}
	}
	JediStrafeJK3MP( target );
	JediCombatEventsJK3MP( );
	const jkx::jediStepMP_t step = JediCombatDistanceJK3MP( target, reach, enemyGrounded );
	if ( step == jkx::jediStepMP_t::Advance && !jkx::JediFlyingBladeJK3MP( spawnArgs ) ) {
		SaberActiveJK3MP( true, true );
	}
	const bool retreat = step == jkx::jediStepMP_t::Retreat;
	const bool request = chase && grounded && step != jkx::jediStepMP_t::Hold &&
						 ( !retreat || jkx::TimerDone( spawnArgs, "noRetreat", now ) );
	const bool moving  = JediStepJK3MP( spot, request, retreat, contact, enemyMove && !blocked );
	const int forward = jediForwardJK3MP;
	const int right	  = jediRightJK3MP;
	if ( actor && jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER ) {
		JediEvasionJK3MP( static_cast<idActor &>( target ), info.moveDirection, info.direction, info.distance );
	}
	JediTimersApplyJK3MP( );
	JediApplyPowersJK3MP( );
	if ( !spawnArgs.GetBool( "saberInFlight" ) && !spawnArgs.GetBool( "saber_inflight" ) &&
		 !jkx::JediPowerHeldJK3MP( spawnArgs.GetBool( "force_grip" ), spawnArgs.GetInt( "force_grip_level" ) ) ) {
		if ( JediAttackDecideJK3MP( target, reach ) ) {
			spawnArgs.Delete( "taunting" );
		} else {
			JediCombatIdleJK3MP( target, reach );
		}
	}
	JediCheckEnemyMovementJK3MP( target, info.distance );
	// Jedi_CheckJumps applies the script veto after all combat requests,
	// including jumps selected by the opponent's last movement.
	if ( spawnArgs.GetBool( "no_acrobatics" ) ) {
		jediChargeJK3MP = 0;
		jediUpJK3MP		= 0;
	}
	if ( !chase || !grounded ) {
		return;
	}
	if ( jediUpJK3MP > 0 || jediChargeJK3MP ) {
		idVec3 launch = physicsObj.GetLinearVelocity( );
		if ( jediChargeJK3MP ) {
			// WP_GetVelocityForForceJump's second VectorMA uses the original
			// velocity, replacing the forward impulse with the lateral one.
			if ( jediRightJK3MP ) {
				const float push = jediForwardJK3MP ? 50.0f : 100.0f;
				launch += viewAxis[ 1 ] * ( jediRightJK3MP > 0 ? -push : push );
			}
			launch.z = Max( -30.0f, launch.z ) + jediChargeJK3MP;
		} else {
			launch.z = jkx::normalJumpVelocity;
		}
		const char *reason = NULL;
		if ( jkx::JediJumpSafe( *this, launch, reason ) ) {
			physicsObj.SetLinearVelocity( launch );
			jediUpJK3MP = 127;
			spawnArgs.SetFloat( "forceJumpZStart", physicsObj.GetOrigin( ).z );
			if ( jediChargeJK3MP ) {
				jkx::PlayClipJK3MP( animator, "BOTH_FORCEJUMP1" );
			}
		} else {
			jediUpJK3MP		= 0;
			jediChargeJK3MP = 0;
		}
	}
	if ( !JediMoveClearJK3MP( jediForwardJK3MP, jediRightJK3MP, true ) ) {
		// A failed local step can still have a safe waypoint route.
		jediMacroJK3MP = moving && !( enemyMove && jediLastMacroJK3MP );
		spawnArgs.SetInt( "strafeLeft", now );
		spawnArgs.SetInt( "strafeRight", now );
	}
	jediCommandJK3MP = !jediMacroJK3MP && ( !moving || forward != jediForwardJK3MP || right != jediRightJK3MP );
	jediRetreatJK3MP = jediCommandJK3MP ? jediForwardJK3MP < 0 : ( !jediMacroJK3MP && retreat );
}

bool jkxNPC::SameSideJK3MP( const idEntity &other ) const {
	return jkx::ArenaNPCSide( *this ) == jkx::ArenaNPCSide( other );
}

bool jkxNPC::JediLockedJK3MP( ) const {
	return arenaSaberMoves.get( ) &&
		   ( arenaSaberMoves->Paired( ) || spawnArgs.GetInt( "saberLockRelease" ) > gameLocal.time );
}

bool jkxNPC::JediRecoverHiltJK3MP( ) {
	idEntity *hilt	 = jediDownedHilt.GetEntity( );
	idEntity *target = GetEnemy( );
	if ( !hilt || !target ) {
		return false;
	}
	// Jedi_Attack checks the stored index, even while the hilt bounces.
	// The stationary and CanPullBack tests belong to FollowLeader only.
	spawnArgs.Delete( "saberBlocked" );
	jediAttackJK3MP = true;
	if ( target->health <= 0 ) {
		return false;
	}
	MoveTo( hilt->GetPhysics( )->GetOrigin( ), 16 );
	jediFocusJK3MP = target;
	if ( target->IsType( idActor::Type ) && jkxWeaponFire::Equipped( *target ) == jkx::weapon_t::WP_SABER ) {
		const idDict			  *primary = ArenaHiltDefinition( spawnArgs, 0 );
		const jkx::jediEnemyInfo_t info =
			jkx::JediEnemyInfo( *this, *target, primary ? primary->GetFloat( "saberLength", "32" ) : 0 );
		JediEvasionJK3MP( static_cast<idActor &>( *target ), info.moveDirection, info.direction, info.distance );
	}
	return true;
}

void jkxNPC::JediBehaviorJK3MP( ) {
	if ( JediLockedJK3MP( ) ) {
		return;
	}
	UpdateGoalJK3MP( );
	if ( jkx::ForceClass( *this, "shadowtrooper" ) ) {
		JediCloakJK3MP(
			jkx::JediCloakStateJK3MP( spawnArgs.GetBool( "cloaked" ),
									  spawnArgs.GetBool( "saber_active" ) && !spawnArgs.GetInt( "saberHolstered" ),
									  jediFlightJK3MP.rank != 0, GetPainDebounceTime( ) - gameLocal.time ) );
	}
	if ( GetPainDebounceTime( ) > gameLocal.time ) {
		if ( GetEnemy( ) && JediRandomJK3MP( 2 ) ) {
			jediFocusJK3MP = GetEnemy( );
		}
		return;
	}
	// idAI::CanMove also rejects a blocked route. Keep that case eligible
	// so Jedi_Hunt can retry the failed waypoint on the next decision.
	if ( aifl.scripted || aifl.action || aifl.pain || move.fl.disabled ||
		 gameLocal.time < spawnArgs.GetInt( "damageMoveUntil" ) ) {
		return;
	}
	const char *behavior = spawnArgs.GetString( "behavior", "bs_default" );
	if ( !idStr::Icmp( behavior, "bs_follow_leader" ) ) {
		JediFollowJK3MP( );
		return;
	}
	if ( *behavior && idStr::Icmp( behavior, "bs_default" ) && idStr::Icmp( behavior, "bs_stand_guard" ) &&
		 idStr::Icmp( behavior, "bs_patrol" ) && idStr::Icmp( behavior, "bs_stand_and_shoot" ) &&
		 idStr::Icmp( behavior, "bs_hunt_and_kill" ) ) {
		return;
	}
	if ( JediAmbushJK3MP( ) || JediRecoverHiltJK3MP( ) || JediVictoryJK3MP( false ) ) {
		return;
	}
	idEntity *target = GetEnemy( );
	if ( target && ( target->IsHidden( ) || target->GetInstance( ) != GetInstance( ) ) ) {
		ClearEnemy( false );
		target = NULL;
	}
	if ( !target || !CheckClassicEnemyJK3MP( ) ) {
		if ( move.moveCommand == MOVE_TO_ENEMY ) {
			StopMove( MOVE_STATUS_DONE );
		}
		JediPatrolJK3MP( );
		return;
	}
	target = GetEnemy( );
	if ( !target || ( move.goalEntity && move.moveCommand != MOVE_TO_ENEMY ) ) {
		return;
	}
	JediPursueJK3MP( *target );
	JediFinishAttackJK3MP( );
	JediMatchSpeedJK3MP( *target );
	const int now = gameLocal.time;
	if ( spawnArgs.GetInt( "enemyCheckDebounceTime" ) < now && spawnArgs.GetInt( "weaponUntil" ) <= now &&
		 jkx::TimerDone( spawnArgs, "forceJumpChasing", now ) ) {
		// NPC_BSJedi_Default temporarily hides the old target from
		// NPC_CheckEnemy without issuing a second first-contact event.
		if ( spawnArgs.GetInt( "mind_trick_until" ) < now ) {
			idEntity *other = PickEnemyJK3MP( );
			if ( other && other != target && SetEnemy( other ) ) {
				previousEnemyJK3MP = target;
				jediFocusJK3MP	   = other;
			}
		}
		spawnArgs.SetInt( "enemyCheckDebounceTime", now + 1000 + JediRandomJK3MP( 2001 ) );
	}
}
