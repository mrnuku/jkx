// Copyright (C) 2026 JKX
#include "../force/ThrowImpulse.h"
#include "../jk3/combat/BoltPolicy.h"

// Raven G_KickTrace and G_GrabSomeMofos use the current pose, independently
// of weapon fire and the saber blade's own contact and wound clocks.
namespace jkx {
static idCVar d_saberKickTweak( "d_saberKickTweak", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
								"Use posed Academy arena kick contacts and reduced damage" );

static kickPose_t KickPose( const char *clip ) {
	static const char *const names[] = { "",
										 "BOTH_A7_KICK_F",
										 "BOTH_A7_KICK_B",
										 "BOTH_A7_KICK_R",
										 "BOTH_A7_KICK_L",
										 "BOTH_A7_KICK_S",
										 "BOTH_A7_KICK_BF",
										 "BOTH_A7_KICK_RL",
										 "BOTH_A7_KICK_F_AIR",
										 "BOTH_A7_KICK_B_AIR",
										 "BOTH_A7_KICK_R_AIR",
										 "BOTH_A7_KICK_L_AIR",
										 "BOTH_A7_HILT",
										 "BOTH_GETUP_BROLL_B",
										 "BOTH_A7_SOULCAL",
										 "BOTH_ARIAL_F1",
										 "BOTH_ARIAL_LEFT",
										 "BOTH_ARIAL_RIGHT",
										 "BOTH_CARTWHEEL_LEFT",
										 "BOTH_CARTWHEEL_RIGHT",
										 "BOTH_JUMPATTACK7",
										 "BOTH_BUTTERFLY_FL1",
										 "BOTH_BUTTERFLY_FR1",
										 "BOTH_BUTTERFLY_LEFT",
										 "BOTH_BUTTERFLY_RIGHT" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == int( kickPose_t::BUTTERFLY_RIGHT ) + 1 );
	if ( !clip || !clip[ 0 ] ) {
		return kickPose_t::NONE;
	}
	for ( int i = 1; i <= int( kickPose_t::BUTTERFLY_RIGHT ); ++i ) {
		if ( !idStr::Icmp( names[ i ], clip ) ) {
			return static_cast<kickPose_t>( i );
		}
	}
	return !idStr::Icmp( clip, "BOTH_GETUP_BROLL_F" ) || !idStr::Icmp( clip, "BOTH_GETUP_FROLL_B" ) ||
				   !idStr::Icmp( clip, "BOTH_GETUP_FROLL_F" )
			   ? kickPose_t::GETUP
			   : kickPose_t::NONE;
}

static bool ContactPoint( idActor &actor, kickPose_t pose, bool second, idVec3 &point ) {
	const bool			left   = KickLeftJK3( pose, gameLocal.isMultiplayer, second );
	const bool			hand   = pose == kickPose_t::HILT;
	const bool			knee   = pose == kickPose_t::BACKFLIP && !second;
	const char		   *joint  = hand ? "rhand" : knee ? "rtibia" : left ? "ltalus" : "rtalus";
	const char		   *marker = ContactMarkerJK3( hand, knee, left );
	return GetBoltPosition( actor, marker, joint, point );
}

void ContactThrowSP( idActor &target, const idVec3 &direction, float strength ) {
	const bool academy = target.GetGameTitle( ) == GAME_JK3;
	if ( target.fl.noknockback || ( academy && ( ForceClass( target, "atst" ) || ForceClass( target, "rancor" ) ||
												 ForceClass( target, "sand_creature" ) ) ) ) {
		return;
	}
	idPhysics &physics = *target.GetPhysics( );
	idVec3	   impulse =
		direction * ThrowSpeedSP( g_knockback.GetFloat( ), strength, target.spawnArgs.GetFloat( "physicsBounce" ) );
	if ( g_gravity.GetFloat( ) > 0 ) {
		impulse.x *= 0.8f;
		impulse.y *= 0.8f;
		impulse.z *= ThrowVerticalScaleSP( academy, physics.HasGroundContacts( ), true );
	}
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) + impulse );
	if ( target.IsType( idPlayer::Type ) ) {
		static_cast<idPhysics_Player *>( static_cast<idPlayer &>( target ).GetPlayerPhysics( ) )
			->SetKnockBack( ThrowHoldSP( strength ) );
	} else if ( target.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time ) {
		target.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + ThrowHoldSP( strength ) );
	}
}

void WallKickJK2( idPlayer &player, int number, const idVec3 &velocity ) {
	idEntity *hit = gameLocal.entities[ number ];
	if ( !hit || hit == &player || !hit->IsType( idActor::Type ) || hit->health <= 0 || !hit->fl.takedamage ) {
		return;
	}
	idActor	   &target	  = static_cast<idActor &>( *hit );
	idVec3		direction = -velocity;
	const float strength  = direction.Normalize( );
	target.Damage( &player, &player, direction, "damage_grab_sp", 10, INVALID_JOINT );
	if ( target.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( target ).ContactFall( );
	}
	ContactThrowSP( target, direction, strength );
	player.StartSound( va( "snd_kick%d", 1 + gameLocal.random.RandomInt( 4 ) ), SND_CHANNEL_BODY, 0, false, NULL );
}

static bool CanBeEnemyJK3MP( idPlayer &actor, idActor &other ) {
	if ( &actor == &other || actor.GetInstance( ) != other.GetInstance( ) ) {
		return false;
	}
	const bool npc = other.IsType( jkxNPC::Type );
	if ( !npc && ( !other.IsType( idPlayer::Type ) || static_cast<idPlayer &>( other ).spectating ) ) {
		return false;
	}
	return GrappleEnemyMP( npc, DuelIsolatedMP( actor, other ), gameLocal.IsTeamGame( ), actor.team == other.team,
						   gameLocal.serverInfo.GetBool( "si_teamDamage" ) );
}

static idEntity *ContactTrace( idActor &actor, const idVec3 &start, const idVec3 &end, float radius, bool posed,
							   trace_t &trace ) {
	const idBounds bounds = idBounds( vec3_origin ).Expand( radius );
	const int	   mask	  = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE;
	gameLocal.TraceBounds( &actor, trace, start, start, bounds, mask, &actor );
	if ( trace.fraction < 1 ) {
		return NULL;
	}
	gameLocal.TraceBounds( &actor, trace, start, end, bounds, mask, &actor );
	idEntity *hit = trace.fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( hit && posed && hit->IsType( idActor::Type ) ) {
		saberTracePose_t	pose;
		saberBodyInterval_t interval;
		const int			contacts = pose.Bind( *static_cast<idActor *>( hit ) )
										   ? pose.Trace( *hit->GetRenderEntity( ), start, end, radius, interval )
										   : TraceSaberBody( *hit, start, end, &interval, 1, NULL, radius );
		if ( !contacts ) {
			return NULL;
		}
	}
	return hit;
}

static void KickTraceMP( jkxMultiplayerPlayer &actor, idEntity &hit, const idVec3 &direction, kickPose_t pose,
						 int timeLeft, int damage, float push ) {
	idDict	 &args = actor.spawnArgs;
	const int id   = gameLocal.GetSpawnId( &hit );
	if ( args.GetInt( "jkKickUntil" ) > gameLocal.time && args.GetInt( "jkKickIndex" ) == id ) {
		return;
	}
	args.SetInt( "jkKickIndex", id );
	args.SetInt( "jkKickUntil", gameLocal.time + timeLeft );
	actor.StartSound( pose == kickPose_t::HILT ? "snd_saber_slam"
											   : va( "snd_kick%d", 1 + gameLocal.random.RandomInt( 4 ) ),
					  SND_CHANNEL_BODY, 0, true, NULL );
	jkxMultiplayerPlayer *victim =
		hit.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &hit ) : NULL;
	if ( hit.fl.takedamage ) {
		if ( victim ) {
			victim->RememberPusher( &actor );
		}
		hit.Damage( &actor, &actor, direction, "damage_kick", d_saberKickTweak.GetBool( ) ? damage / 5 : damage,
					INVALID_JOINT );
	}
	if ( !victim || !CanBeEnemyJK3MP( actor, *victim ) || victim->IsInVehicle( ) ||
		 static_cast<idPhysics_Player *>( victim->GetPlayerPhysics( ) )->GetKnockBack( ) > 0 ) {
		return;
	}
	if ( victim->health <= 0 ) {
		push *= 4;
	} else if ( push >= 75 && !gameLocal.random.RandomInt( 3 ) ) {
		push = 300;
	}
	idVec3 velocity = victim->GetPhysics( )->GetLinearVelocity( ) + direction * push;
	velocity.z		= 200;
	victim->GetPhysics( )->SetLinearVelocity( velocity );
	if ( victim->health <= 0 || victim->KnockedDown( ) || victim->OperatingGun( ) ) {
		return;
	}
	if ( d_saberKickTweak.GetBool( ) ) {
		if ( jk2::InKnockdown( *victim->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ||
			 jk2::InKnockdown( *victim->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO ), gameLocal.time ) ) {
			return;
		}
		if ( victim->weapon && victim->weapon->IsType( jkxWeaponSaber::Type ) &&
			 victim->weapon->GetNextAttackTime( ) <= gameLocal.time && victim->GetPhysics( )->HasGroundContacts( ) &&
			 !static_cast<jkxWeaponSaber *>( victim->weapon )->HeldMoves( ).Committed( ) ) {
			return;
		}
	}
	victim->KnockDown( 700 );
}

static void KickTraceSP( idActor &actor, idEntity &hit, const trace_t &trace, const idVec3 &direction, kickPose_t pose,
						 int damage, float push ) {
	idDict &args = actor.spawnArgs;
	if ( args.GetInt( "lastKickedEntNum", "-1" ) != hit.entityNumber ) {
		args.Delete( "kickSoundDebounce" );
		args.SetInt( "lastKickedEntNum", hit.entityNumber );
	}
	idActor *victim = hit.IsType( idActor::Type ) ? static_cast<idActor *>( &hit ) : NULL;
	if ( victim ) {
		const idAnimBlend &legs = *victim->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
		const char		  *clip = legs.AnimFullName( );
		if ( victim->spawnArgs.GetInt( "kickedDebounce" ) > gameLocal.time ||
			 victim->spawnArgs.GetInt( "dodgeMoveUntil" ) > gameLocal.time ||
			 ( victim->IsType( idPlayer::Type ) &&
			   static_cast<idPhysics_Player *>( static_cast<idPlayer *>( victim )->GetPlayerPhysics( ) )
					   ->GetKnockBack( ) > 0 ) ||
			 ( jk2::InKnockdown( legs, gameLocal.time ) && idStr::Icmpn( clip, "BOTH_GETUP", 10 ) &&
			   idStr::Icmpn( clip, "BOTH_FORCE_GETUP", 16 ) ) ||
			 ( !legs.IsDone( gameLocal.time ) && !idStr::Icmpn( clip, "BOTH_ROLL_", 10 ) ) ) {
			return;
		}
		if ( hit.fl.takedamage && hit.health > 1 ) {
			hit.Damage( &actor, &actor, direction, "damage_kick", Min( damage, hit.health - 1 ), INVALID_JOINT );
		}
		victim->spawnArgs.SetInt( "kickedDebounce", gameLocal.time + 1000 );
	} else if ( !( ( pose >= kickPose_t::FRONT && pose <= kickPose_t::LEFT ) ||
				   ( pose >= kickPose_t::RL && pose <= kickPose_t::AIR_LEFT ) ) ) {
		return;
	}
	if ( args.GetInt( "kickSoundDebounce" ) <= gameLocal.time ) {
		if ( pose == kickPose_t::HILT ) {
			actor.StartSound( "snd_saber_slam", SND_CHANNEL_BODY, 0, false, NULL );
		} else {
			const idVec3 point =
				victim ? trace.endpos + direction * ( 5 + gameLocal.random.RandomFloat( ) * 5 ) : trace.endpos;
			gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk3/melee/kick_impact", false ), point,
								  ( victim ? -direction : trace.c.normal ).ToMat3( ) );
		}
		args.SetInt( "kickSoundDebounce", gameLocal.time + 2000 );
	}
	if ( !victim ) {
		return;
	}
	if ( victim->health <= 0 ) {
		ContactThrowSP( *victim, direction, pose == kickPose_t::HILT || pose == kickPose_t::GETUP ? push : push * 4 );
		return;
	}
	if ( pose == kickPose_t::HILT ) {
		if ( push >= 150 && !gameLocal.random.RandomInt( 2 ) ) {
			ContactThrowSP( *victim, direction, push / 3 );
			jkxNPC::StaffKnockdown( *victim, direction, false, 300, &actor );
		}
	} else {
		const bool getup = pose == kickPose_t::GETUP;
		if ( !getup || !victim->GetPhysics( )->HasGroundContacts( ) ) {
			ContactThrowSP( *victim, direction, push );
		}
		const bool strong = getup || ( push >= 150 && !gameLocal.random.RandomInt( 3 ) );
		jkxNPC::StaffKnockdown( *victim, direction, false, strong ? 300.0f : push, &actor );
	}
	if ( pose == kickPose_t::HILT || ( pose == kickPose_t::GETUP && victim->GetPhysics( )->HasGroundContacts( ) ) ) {
		if ( victim->IsType( idPlayer::Type ) ) {
			static_cast<idPhysics_Player *>( static_cast<idPlayer *>( victim )->GetPlayerPhysics( ) )
				->SetKnockBack( 100, true );
		} else {
			victim->spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + 100 );
		}
	}
}

void UpdateKickJK3( idActor &actor ) {
	if ( gameLocal.isClient || actor.health <= 0 || actor.GetGameTitle( ) != GAME_JK3 || actor.IsHidden( ) ) {
		return;
	}
	jkxMultiplayerPlayer *arena =
		actor.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &actor ) : NULL;
	if ( gameLocal.isMultiplayer && !arena ) {
		return;
	}
	idAnimator		  &rig		 = *actor.GetAnimator( );
	const idAnimBlend &legs		 = *rig.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *request	 = arena ? arena->GrapplePoseMP( ) : NULL;
	const bool		   commanded = KickPose( request ) != kickPose_t::NONE;
	kickPose_t		   pose		 = KickPose( commanded ? request : legs.AnimFullName( ) );
	if ( pose == kickPose_t::NONE || ( arena && pose > kickPose_t::GETUP ) ) {
		return;
	}
	if ( !commanded && !idStr::Icmp( rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_A7_HILT" ) ) {
		pose = kickPose_t::HILT;
	}
	const int length   = NominalAnimLength( rig, commanded ? rig.GetAnim( request ) : legs.AnimNum( ) );
	int		  deadline = commanded ? arena->GrappleUntilMP( ) : legs.GetEndTime( );
	if ( !commanded && actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
			if ( moves.StartTime( ) == legs.GetStartTime( ) && moves.Current( ) != LS_READY ) {
				deadline = moves.EndTime( );
			}
		}
	}
	const int  remaining = deadline - gameLocal.time;
	const int  elapsed	 = length - remaining;
	const bool bolt		 = rig.GetJointHandle( "rtalus" ) != INVALID_JOINT;
	const int  windows =
		KickWindowsJK3( pose, elapsed, remaining, arena != NULL, bolt, ( gameLocal.framenum & 1 ) != 0 );
	if ( !windows ) {
		return;
	}
	const idVec3   origin = OutcastActorOrigin( actor );
	const idBounds bounds = actor.GetPhysics( )->GetBounds( );
	const float	   yaw =
		actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).viewAngles.yaw : actor.viewAxis[ 0 ].ToYaw( );
	for ( int i = 0; i < 2; ++i ) {
		if ( !( windows & ( 1 << i ) ) ) {
			continue;
		}
		idVec3	   end;
		idVec3	   direction;
		const bool found = ContactPoint( actor, pose, i != 0, end );
		if ( found ) {
			direction	= end - origin;
			direction.z = 0;
			if ( !direction.Normalize( ) ) {
				continue;
			}
			if ( pose == kickPose_t::SPIN || pose == kickPose_t::BF || pose == kickPose_t::RL ) {
				end += direction * 8;
			}
		} else {
			float offset = 0;
			if ( pose == kickPose_t::SPIN ) {
				offset = -45.0f * ( ( elapsed - 400 ) / 100 );
			} else if ( pose == kickPose_t::RIGHT || ( pose == kickPose_t::RL && !i ) ) {
				offset = -90;
			} else if ( pose == kickPose_t::LEFT || pose == kickPose_t::RL ) {
				offset = 90;
			} else if ( pose == kickPose_t::BACK || ( pose == kickPose_t::BF && elapsed >= 350 ) ) {
				offset = 180;
			}
			direction = idAngles( 0, yaw + offset, 0 ).ToForward( );
		}
		idVec3 start = origin;
		// Academy MP intentionally discards the bolt endpoint and extrudes
		// the flattened direction at half standing height.
		if ( arena || !found ) {
			start.z += ( bounds[ 1 ].z - bounds[ 0 ].z - 24 ) * 0.5f;
			float distance = bounds[ 1 ].x * 1.5f + 24;
			if ( arena ) {
				distance += pose == kickPose_t::BF ? 20 : pose == kickPose_t::RL ? 10 : 0;
			}
			end = start + direction * distance;
		} else {
			start.z = end.z;
		}
		trace_t	  trace;
		idEntity *hit = ContactTrace( actor, start, end, 2, arena && d_saberKickTweak.GetBool( ), trace );
		if ( !hit ) {
			continue;
		}
		const int	damage = ( arena ? 10 : 3 ) + gameLocal.random.RandomInt( 6 );
		const float push   = ( KickStrongJK3( pose, arena != NULL ) ? 75 : 50 ) + 50 * gameLocal.random.RandomFloat( );
		if ( arena ) {
			KickTraceMP( *arena, *hit, direction, pose, remaining, damage, push );
		} else {
			KickTraceSP( actor, *hit, trace, direction, pose, damage, int( push * 2 ) );
		}
	}
}

static idActor *ContactPeer( const idActor &actor, const char *key ) {
	idEntityPtr<idEntity> peer;
	const int			  id = actor.spawnArgs.GetInt( key );
	if ( !id || !peer.SetSpawnId( id ) ) {
		return NULL;
	}
	idEntity *other = peer.GetEntity( );
	return other && other->IsType( idActor::Type ) && other->GetInstance( ) == actor.GetInstance( )
			   ? static_cast<idActor *>( other )
			   : NULL;
}

static void ClearPair( idActor &actor ) {
	actor.spawnArgs.Delete( "jkPairOwner" );
	actor.spawnArgs.Delete( "jkPairTarget" );
	actor.spawnArgs.Delete( "jkPairType" );
	actor.spawnArgs.Delete( "jkPairStage" );
	actor.spawnArgs.Delete( "jkPairUntil" );
	actor.spawnArgs.Delete( "jkPairBeat" );
}

static int ActivePairPoseSP( idPlayer &actor ) {
	idAnimator &rig	 = *actor.GetAnimator( );
	const int	pose = GrabAnimation( rig, va( "BOTH_KYLE_PA_%d", actor.spawnArgs.GetInt( "jkPairType" ) ) );
	return rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == pose ? pose : 0;
}

void ResetSpecialContactJK3( idPlayer &actor ) {
	if ( !gameLocal.isMultiplayer && actor.spawnArgs.FindKey( "jkPairTarget" ) ) {
		idActor *target = ContactPeer( actor, "jkPairTarget" );
		if ( target && ContactPeer( *target, "jkPairOwner" ) == &actor ) {
			ClearPair( *target );
		}
		const int pose = ActivePairPoseSP( actor );
		if ( pose ) {
			actor.StopSaberAttackPose( pose );
		}
	}
	ClearPair( actor );
	actor.spawnArgs.Delete( "jkKickUntil" );
	actor.spawnArgs.Delete( "jkKickIndex" );
}

static bool GrabContactMP( jkxMultiplayerPlayer &actor, int forward ) {
	const int pair = GrapplePairJK3( true, forward );
	idVec3	  hand;
	if ( !ContactPoint( actor, kickPose_t::HILT, false, hand ) ) {
		return false;
	}
	trace_t	  trace;
	idEntity *hit = ContactTrace( actor, OutcastActorOrigin( actor ), hand, 4, true, trace );
	if ( hit && hit->health > 0 && pair &&
		 ( hit->IsType( jkxMultiplayerPlayer::Type ) || hit->IsType( jkxNPC::Type ) ) ) {
		idActor				 &target	 = static_cast<idActor &>( *hit );
		jkxNPC				 *npc		 = hit->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( hit ) : NULL;
		jkxMultiplayerPlayer *player	 = npc ? NULL : static_cast<jkxMultiplayerPlayer *>( hit );
		const char			 *pose		 = player ? player->GrapplePoseMP( ) : NULL;
		const char			 *attack	 = pair == 1 ? "BOTH_KYLE_PA_1" : "BOTH_KYLE_PA_2";
		const char			 *receive	 = pair == 1 ? "BOTH_PLAYER_PA_1" : "BOTH_PLAYER_PA_2";
		const int attackTime = NominalAnimLength( *actor.GetAnimator( ), actor.GetAnimator( )->GetAnim( attack ) );
		const int targetTime = NominalAnimLength( *target.GetAnimator( ), target.GetAnimator( )->GetAnim( receive ) );
		if ( CanBeEnemyJK3MP( actor, target ) && attackTime && targetTime &&
			 GrappleHeightJK3( true, OutcastActorOrigin( actor ).z - OutcastActorOrigin( target ).z ) &&
			 ( !npc || npc->GrappleUntilMP( ) <= gameLocal.time ) &&
			 ( !pose || !idStr::Icmp( pose, "BOTH_KYLE_GRAB" ) || KickPose( pose ) != kickPose_t::NONE ) &&
			 actor.SetGrapplePoseMP( attack, 0 ) ) {
			const int extra = Max( 0, attackTime - targetTime );
			if ( !( npc ? npc->SetGrapplePoseMP( receive, extra ) : player->SetGrapplePoseMP( receive, extra ) ) ) {
				actor.SetGrapplePoseMP( "BOTH_KYLE_MISS", 0 );
				return false;
			}
			actor.spawnArgs.SetInt( "jkPairTarget", gameLocal.GetSpawnId( &target ) );
			target.spawnArgs.SetInt( "jkPairOwner", gameLocal.GetSpawnId( &actor ) );
			actor.spawnArgs.SetInt( "jkPairType", pair );
			actor.spawnArgs.SetInt( "jkPairStage", 0 );
			return true;
		}
	}
	if ( actor.GrappleUntilMP( ) - gameLocal.time < 300 ) {
		actor.SetGrapplePoseMP( "BOTH_KYLE_MISS", 0 );
	}
	return false;
}

static bool PairPoseMP( idActor &actor ) {
	if ( actor.IsType( jkxNPC::Type ) ) {
		return static_cast<jkxNPC &>( actor ).GrappleChannelsMP( );
	}
	return actor.IsType( jkxMultiplayerPlayer::Type ) &&
		   static_cast<jkxMultiplayerPlayer &>( actor ).GrappleChannelsMP( );
}

static bool UpdatePairMP( idActor &actor ) {
	const bool			  victim	= actor.spawnArgs.FindKey( "jkPairOwner" ) != NULL;
	idActor				 *other		= ContactPeer( actor, victim ? "jkPairOwner" : "jkPairTarget" );
	jkxNPC				 *npc		= actor.IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( &actor ) : NULL;
	jkxMultiplayerPlayer *player	= npc ? NULL : static_cast<jkxMultiplayerPlayer *>( &actor );
	const int			  remaining = ( npc ? npc->GrappleUntilMP( ) : player->GrappleUntilMP( ) ) - gameLocal.time;
	idVec3				  dir		= other ? OutcastActorOrigin( *other ) - OutcastActorOrigin( actor ) : vec3_origin;
	const bool			  mutual	= other && ( !victim || other->IsType( jkxMultiplayerPlayer::Type ) ) &&
									  ContactPeer( *other, victim ? "jkPairTarget" : "jkPairOwner" ) == &actor;
	const bool			  held		= PairPoseMP( actor );
	if ( !GrapplePairIntactMP( mutual, held && other && PairPoseMP( *other ), dir.z, dir.LengthSqr( ) ) ) {
		ClearPair( actor );
		if ( held && remaining > 100 ) {
			if ( npc ) {
				npc->SetGrapplePoseMP( "BOTH_KYLE_MISS", 0 );
			} else {
				player->SetGrapplePoseMP( "BOTH_KYLE_MISS", 0 );
			}
		}
		return false;
	}
	if ( npc ) {
		npc->FaceGrapplerMP( dir.ToAngles( ) );
		npc->SaberActiveJK3MP( true, false );
	} else {
		player->SetViewAngles( dir.ToAngles( ) );
	}
	if ( victim ) {
		const float	 gap	 = other->spawnArgs.GetInt( "jkPairType" ) == 1 ? 46.0f : 34.0f;
		idPhysics	&physics = *actor.GetPhysics( );
		const idVec3 spot =
			physics.GetOrigin( ) + dir + static_cast<jkxMultiplayerPlayer *>( other )->viewAngles.ToForward( ) * gap;
		trace_t trace;
		gameLocal.TraceBounds( &actor, trace, physics.GetOrigin( ), spot, physics.GetBounds( ), physics.GetClipMask( ),
							   &actor );
		if ( trace.fraction == 1 ) {
			actor.SetOrigin( spot );
		}
		return true;
	}
	const int pair	 = actor.spawnArgs.GetInt( "jkPairType" );
	const int stage	 = actor.spawnArgs.GetInt( "jkPairStage" );
	const int amount = GrappleBeatMP( pair, stage, remaining );
	if ( !amount ) {
		return true;
	}
	actor.spawnArgs.SetInt( "jkPairStage", stage + 1 );
	jkxNPC				 *receiver = other->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( other ) : NULL;
	jkxMultiplayerPlayer *peer	   = receiver ? NULL : static_cast<jkxMultiplayerPlayer *>( other );
	if ( amount < 0 ) {
		other->StartSound( receiver ? "snd_pain100" : "snd_pain_huge", SND_CHANNEL_VOICE, 0, true, NULL );
	} else {
		// Death targets may remove a scripted NPC before Damage returns.
		idEntityPtr<idActor> target( other );
		other->Damage( &actor, &actor, vec3_origin, "academy_melee_damage", amount, INVALID_JOINT );
		if ( !target.GetEntity( ) ) {
			ClearPair( actor );
			return false;
		}
		if ( receiver && receiver->health > 0 && stage < 2 ) {
			receiver->RestoreGrappleMP( receiver->GrappleUntilMP( ) - gameLocal.time );
		}
	}
	if ( stage == 2 ) {
		ClearPair( actor );
		ClearPair( *other );
		if ( pair == 1 ) {
			dir.Normalize( );
			dir *= 500;
			dir.z = 200;
			other->GetPhysics( )->SetLinearVelocity( other->GetPhysics( )->GetLinearVelocity( ) + dir );
			if ( receiver && receiver->health > 0 ) {
				receiver->RestoreGrappleMP( 0 );
				receiver->ApplyThrowJK3MP( 1300, true, 1300 );
			} else if ( peer ) {
				peer->ShortenGrappleMP( 0 );
				if ( peer->health > 0 ) {
					peer->KnockDown( 1300 );
				}
			}
		} else if ( receiver ) {
			if ( receiver->health > 0 ) {
				receiver->RestoreGrappleMP( 1000 );
			} else if ( !receiver->IsActiveAF( ) ) {
				idAnimator &rig	 = *receiver->GetAnimator( );
				const int	anim = rig.GetAnim( "BOTH_DEADFLOP1" );
				if ( anim ) {
					rig.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
				}
			}
		} else if ( peer->health > 0 ) {
			peer->ShortenGrappleMP( 1000 );
		}
	}
	return true;
}

bool HoldGrappleVictimMP( jkxNPC &actor ) {
	return UpdatePairMP( actor );
}

static bool GrabContactSP( idPlayer &actor, int forward ) {
	idVec3 hand;
	if ( !ContactPoint( actor, kickPose_t::HILT, false, hand ) ) {
		return false;
	}
	idEntity *nearby[ 128 ];
	const int count	 = GetEntsNearBolt( actor, hand, 100, nearby );
	float	best   = 100 * 100 + 1;
	jkxNPC *target = NULL;
	for ( int i = 0; i < count; ++i ) {
		if ( !nearby[ i ]->IsType( jkxNPC::Type ) ) {
			continue;
		}
		jkxNPC &npc = *static_cast<jkxNPC *>( nearby[ i ] );
		if ( npc.health <= 0 || npc.IsHidden( ) || npc.IsInVehicle( ) || npc.spawnArgs.FindKey( "jkPairOwner" ) ||
			 !npc.GetPhysics( )->HasGroundContacts( ) || !npc.CanReceiveGrapple( ) ||
			 !GrappleHeightJK3( false, OutcastActorOrigin( actor ).z - OutcastActorOrigin( npc ).z ) ||
			 !GrabAnimation( *npc.GetAnimator( ), "BOTH_PLAYER_PA_1" ) ) {
			continue;
		}
		const float distance = ( OutcastActorOrigin( npc ) - hand ).LengthSqr( );
		if ( distance < best ) {
			best   = distance;
			target = &npc;
		}
	}
	if ( !target ) {
		return false;
	}
	const int pair	  = GrapplePairJK3( false, forward );
	const int attack  = GrabAnimation( *actor.GetAnimator( ), va( "BOTH_KYLE_PA_%d", pair ) );
	const int receive = GrabAnimation( *target->GetAnimator( ), va( "BOTH_PLAYER_PA_%d", pair ) );
	const int grab	  = actor.GetAnimator( )->GetAnim( "BOTH_KYLE_GRAB" );
	if ( !attack || !receive || ( pair == 3 && !GrabAnimation( *target->GetAnimator( ), "BOTH_PLAYER_PA_3_FLY" ) ) ||
		 !actor.StartSaberAttackPose( attack, 0, true, grab ) ) {
		return false;
	}
	idVec3 dir = target->GetPhysics( )->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
	float  gap = dir.Normalize( ) - 46.0f;
	AlignLock( actor, *target, dir, gap * 0.5f, idAngles( 0, dir.ToYaw( ), 0 ) );
	dir = actor.GetPhysics( )->GetOrigin( ) - target->GetPhysics( )->GetOrigin( );
	gap = dir.Normalize( ) - 46.0f;
	AlignLock( *target, actor, dir, gap, idAngles( 0, dir.ToYaw( ), 0 ) );
	actor.spawnArgs.SetInt( "jkPairUntil", gameLocal.time + actor.GetAnimator( )->AnimLength( attack ) );
	actor.spawnArgs.SetInt( "jkPairType", pair );
	actor.spawnArgs.SetInt( "jkPairTarget", gameLocal.GetSpawnId( target ) );
	target->spawnArgs.SetInt( "jkPairOwner", gameLocal.GetSpawnId( &actor ) );
	target->spawnArgs.SetInt( "jkPairType", pair );
	target->spawnArgs.SetBool( "saber_active", false );
	idAnimator &rig = *target->GetAnimator( );
	rig.PlayAnim( ANIMCHANNEL_TORSO, receive, gameLocal.time, 0 );
	rig.PlayAnim( ANIMCHANNEL_LEGS, receive, gameLocal.time, 0 );
	target->spawnArgs.SetInt( "jkPairUntil", gameLocal.time + rig.AnimLength( receive ) + 200 );
	if ( pair == 2 ) {
		target->spawnArgs.SetInt( "forcePushTime", gameLocal.time + NominalAnimLength( rig, receive ) );
	}
	return true;
}

bool HoldGrappleVictimJK3( idActor &actor ) {
	idActor	 *owner = ContactPeer( actor, "jkPairOwner" );
	const int pair	= actor.spawnArgs.GetInt( "jkPairType" );
	if ( !owner || !owner->IsType( idPlayer::Type ) || owner->health <= 0 || actor.health <= 0 || pair < 1 ||
		 pair > 4 || gameLocal.inCinematic ) {
		ClearPair( actor );
		return false;
	}
	const int			left = actor.spawnArgs.GetInt( "jkPairUntil" ) - gameLocal.time;
	const grappleBeat_t beat = GrappleBeatSP( pair, left );
	if ( beat.time && actor.spawnArgs.GetInt( "jkPairBeat" ) != beat.time ) {
		actor.spawnArgs.SetInt( "jkPairBeat", beat.time );
		const int amount = beat.minimum + gameLocal.random.RandomInt( beat.maximum - beat.minimum + 1 );
		const int damage = beat.lethal ? amount : Min( actor.health - 1, amount );
		if ( damage > 0 ) {
			actor.Damage( owner, owner, vec3_origin, "damage_grab_sp", damage, INVALID_JOINT );
		}
		if ( actor.health <= 0 ) {
			ClearPair( actor );
			return false;
		}
	}
	if ( left > 100 ) {
		return true;
	}
	if ( pair == 1 || pair == 3 ) {
		const idVec3 direction = idAngles( 10, actor.viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
		ContactThrowSP( actor, direction, -100 );
		if ( pair == 3 ) {
			idAnimator &rig	   = *actor.GetAnimator( );
			const int	flight = GrabAnimation( rig, "BOTH_PLAYER_PA_3_FLY" );
			if ( flight ) {
				rig.PlayAnim( ANIMCHANNEL_TORSO, flight, gameLocal.time, 0 );
				rig.PlayAnim( ANIMCHANNEL_LEGS, flight, gameLocal.time, 0 );
				actor.spawnArgs.SetInt( "jkPairType", 4 );
				actor.spawnArgs.SetInt( "jkPairUntil", gameLocal.time + rig.AnimLength( flight ) );
				actor.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 500 );
				return true;
			}
		}
	}
	ClearPair( actor );
	if ( pair == 1 && actor.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( actor ).ContactFall( );
	}
	return false;
}

bool UpdateSpecialContactJK3( idPlayer &actor, const usercmd_t &cmd ) {
	if ( gameLocal.isClient || actor.GetGameTitle( ) != GAME_JK3 || actor.health <= 0 || actor.spectating ) {
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		if ( !actor.IsType( jkxMultiplayerPlayer::Type ) ) {
			return false;
		}
		jkxMultiplayerPlayer &arena = static_cast<jkxMultiplayerPlayer &>( actor );
		if ( actor.spawnArgs.FindKey( "jkPairOwner" ) || actor.spawnArgs.FindKey( "jkPairTarget" ) ) {
			return UpdatePairMP( arena );
		}
		const char *pose = arena.GrapplePoseMP( );
		if ( pose && !idStr::Icmp( pose, "BOTH_KYLE_GRAB" ) ) {
			return GrabContactMP( arena, cmd.forwardmove );
		}
	} else {
		if ( actor.spawnArgs.FindKey( "jkPairUntil" ) ) {
			const int pose = ActivePairPoseSP( actor );
			if ( !pose || gameLocal.inCinematic ) {
				ResetSpecialContactJK3( actor );
				return false;
			}
			if ( gameLocal.time < actor.spawnArgs.GetInt( "jkPairUntil" ) ) {
				return true;
			}
			// A completed attack leaves the victim's extra 200 ms intact.
			actor.StopSaberAttackPose( pose );
			ClearPair( actor );
			return false;
		}
		const int grab = actor.spawnArgs.GetInt( "jkGrabUntil" );
		if ( grab > 0 && grab <= gameLocal.time + 200 ) {
			return GrabContactSP( actor, cmd.forwardmove );
		}
	}
	UpdateKickJK3( actor );
	return false;
}
} // namespace jkx
