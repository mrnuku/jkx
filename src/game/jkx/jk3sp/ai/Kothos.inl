// Copyright (C) 2026 JKX
#include "Specialist.h"
#include "Twins.h"

static void TwinShieldJK3( jkxJedi &actor ) {
	if ( jkx::BoltPulseJK3SP( actor.spawnArgs, "twinShieldEnd", "twinShieldNext", 200 ) ) {
		ShieldEffectJK3( actor, "fx_kothosRecharge" );
	}
}

void jkxJedi::HoldTwinPoseJK3( int anim, bool restore ) {
	if ( !anim || !animator.NumFrames( anim ) ) {
		return;
	}
	const int		   last		  = animator.NumFrames( anim ) - 1;
	const frameBlend_t frame	  = { 0, last, last, 1.0f, 0.0f };
	const int		   channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	int				   applied	  = 0;
	for ( int channel : channels ) {
		const idAnimBlend *current = animator.CurrentAnim( channel );
		if ( jkx::RoshSetKneelFrameJK3( restore, current->AnimNum( ) == anim, current->GetEndTime( ) ) ) {
			animator.SetFrame( channel, anim, frame );
			++applied;
		}
	}
	if ( restore && applied && DebugActions( ) ) {
		gameLocal.Printf( "JEDI_TWIN_RESTORE actor=%s frame=%d channels=%d\n", GetName( ), last, applied );
	}
}

// Complete on the last pulse, even if Rosh already thought this frame.
// A cinematic that replaced our pose still owns its animation channels.
bool jkxJedi::FinishTwinHealJK3( bool rise ) {
	spawnArgs.Delete( "waitingForTwins" );
	if ( aifl.scripted &&
		 !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_FORCEHEAL_START" ) ) {
		ScriptedStop( );
	}
	if ( rise && !aifl.scripted && StartSpecialJK3( "BOTH_FORCEHEAL_STOP", NULL, 0 ) ) {
		jkx::SetForceInvincibleSP( spawnArgs, false, phaseEnd );
		return true;
	}
	// On interruption the rise may not own either channel. Only remove
	// our frozen kneel, never a cinematic pose which replaced it.
	const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		const idAnimBlend *current = animator.CurrentAnim( channel );
		if ( current->GetEndTime( ) < 0 && !idStr::Icmp( current->AnimFullName( ), "BOTH_FORCEHEAL_START" ) ) {
			animator.Clear( channel, gameLocal.time, 0 );
		}
	}
	return false;
}

// Raven Academy AI_Jedi.cpp, Jedi_InSpecialMove and Kothos_HealRosh.
// Timers and pulse count use saved spawn args. Resolve living partners again after removal or reload.
bool jkxJedi::UpdateTwinsJK3( bool due ) {
	const int			  now		= gameLocal.time;
	const bool			  rosh		= spawnArgs.GetBool( "darkRosh" );
	const bool			  waiting	= spawnArgs.GetBool( "waitingForTwins" );
	const bool			  suspended = cinematic || gameLocal.inCinematic || IsHidden( ) || saberMoves.Paired( ) ||
									  IsFrozenSolid( ) || spawnArgs.GetInt( "force_grip_until" ) > now;
	constexpr const char *kneel		= "BOTH_FORCEHEAL_START";
	if ( waiting ) {
		if ( suspended || !RoshPartner( *this, true ) || health >= spawnArgs.GetInt( "max_health" ) ) {
			return FinishTwinHealJK3( !suspended );
		}
		// The native clip finishes once. Raven holds its final pose until
		// the heal completes, rather than replaying the descent.
		const int anim = GetAnim( ANIMCHANNEL_TORSO, kneel );
		if ( aifl.scripted && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != anim ) {
			return FinishTwinHealJK3( false );
		}
		if ( now >= phaseEnd ) {
			HoldTwinPoseJK3( anim, false );
		}
		physicsObj.SetLinearVelocity( vec3_zero );
		SetPainDebounceTime( now + 500 );
		return true;
	}
	if ( suspended || aifl.scripted || saberMoves.Committed( ) || SaberInFlight( ) ) {
		spawnArgs.Delete( "twinWeaponLockUntil" );
		spawnArgs.Delete( "twinSupport" );
		return false;
	}
	if ( rosh ) {
		if ( !due || !jkx::RoshWaitJK3( health, spawnArgs.GetInt( "max_health" ), RoshPartner( *this, true ) != NULL,
										jkx::ForceInvincibleSP( spawnArgs, now ) ) ) {
			return false;
		}
		StopMove( MOVE_STATUS_DONE );
		physicsObj.SetLinearVelocity( vec3_zero );
		SetPainDebounceTime( now + 500 );
		if ( WeaponBusy( ) || !StartPhase( RECOVER, kneel, false, false ) ) {
			return true;
		}
		spawnArgs.SetBool( "saber_active", false );
		spawnArgs.SetBool( "waitingForTwins", true );
		return true;
	}
	jkxJedi *partner = RoshPartner( *this, false );
	if ( !partner || partner->IsHidden( ) ) {
		spawnArgs.Delete( "twinWeaponLockUntil" );
		spawnArgs.Delete( "twinSupport" );
		return false;
	}
	if ( !due ) {
		return spawnArgs.GetBool( "twinSupport" );
	}
	const idVec3 origin	   = physicsObj.GetOrigin( );
	const idVec3 goal	   = partner->GetPhysics( )->GetOrigin( );
	idEntity	*threat	   = GetEnemy( );
	const int	 skill	   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int	 maximum   = partner->spawnArgs.GetInt( "max_health" );
	const bool	 needsHeal = partner->spawnArgs.GetBool( "waitingForTwins" ) && !partner->CinematicOwnsBehavior( ) &&
							 partner->health < maximum;
	trace_t		 trace;
	const bool	 ready		 = jkx::TimerDone( spawnArgs, "healRoshDebounce", now );
	const bool	 attackReady = jkx::TimerDone( spawnArgs, "attackDelay", now );
	const bool	 healing	 = needsHeal && ready;
	gameLocal.TracePoint( this, trace, healing ? partner->GetEyePosition( ) : GetEyePosition( ),
						  healing ? GetEyePosition( ) : partner->GetEyePosition( ), MASK_OPAQUE, this );
	const jkx::twinOrder_t order =
		jkx::KothosOrder( skill, needsHeal, ready, ( goal - origin ).LengthSqr( ),
						  trace.fraction == 1.0f || trace.c.entityNum == partner->entityNumber,
						  threat && threat->health > 0 ? ( threat->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( )
													   : idMath::INFINITY );
	spawnArgs.SetBool( "twinSupport", true );
	// Keep scripted lock_player_weapons independent. This lock belongs
	// only to the current support decision, never to the next behavior.
	if ( jkx::KothosLockJK3( healing, attackReady ) ) {
		spawnArgs.SetInt( "twinWeaponLockUntil", spawnArgs.GetInt( "nextDuelThink" ) );
	} else {
		spawnArgs.Delete( "twinWeaponLockUntil" );
	}
	if ( order != jkx::twinOrder_t::RETREAT ) {
		spawnArgs.Delete( "kothosBlockedSince" );
	}
	if ( order == jkx::twinOrder_t::HEAL ) {
		StopMove( MOVE_STATUS_DONE );
		EndForceChannel( false );
		spawnArgs.Delete( "gripping" );
		spawnArgs.Delete( "holdLightning" );
		spawnArgs.Delete( "draining" );
		jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
		FaceDuelOpponent( *partner );
		const char *clip = "BOTH_FORCE_2HANDEDLIGHTNING_HOLD";
		if ( phaseEnd <= now || idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), clip ) ) {
			if ( !StartPhase( RECOVER, clip, false, true ) ) {
				return true;
			}
		}
		phaseEnd = now + 1000;
		// The two visual requests belong to this pulse, independent of
		// the amount restored. Keep presentation draws off the AI stream.
		idRandom	 visual( now ^ ( entityNumber * 7919 ) );
		const idVec3 end = jkx::OutcastActorOrigin( *partner );
		for ( int i = 0; i < 2; ++i ) {
			const bool	line   = i == 1;
			const char *effect = line ? "fx_kothosLine" : "fx_kothosBeam";
			const char *hand   = jkx::KothosHandJK3( line, jk2::RandomInteger( visual, 2 ) != 0 );
			const char *marker = !idStr::Icmp( hand, "rhand" ) ? "*r_hand" : "*l_hand";
			idVec3		start;
			if ( *spawnArgs.GetString( effect ) && jkx::GetBoltPosition( *this, marker, hand, start ) &&
				 start != end ) {
				gameLocal.PlayEffect( spawnArgs, effect, start, ( end - start ).ToNormal( ).ToMat3( ), false, end );
			}
		}
		const int before = partner->health;
		partner->health	 = jkx::KothosHealJK3( before, maximum, skill, JediRandomInt( 4 + skill ) );
		jkx::SetForceInvincibleSP( partner->spawnArgs, false, now + 500 );
		const bool rising = partner->health == maximum && partner->FinishTwinHealJK3( true );
		partner->spawnArgs.SetInt( "twinShieldEnd", rising ? partner->phaseEnd : now + 500 );
		TwinShieldJK3( *partner );
		if ( skill ) {
			jkx::SetForceInvincibleSP( spawnArgs, false, now + 500 );
			spawnArgs.SetInt( "twinShieldEnd", now + 500 );
			TwinShieldJK3( *this );
		}
		const int count = spawnArgs.GetInt( "healRoshCount", "100" ) - 1;
		spawnArgs.SetInt( "healRoshCount", count > 0 ? count : 100 );
		if ( count <= 0 ) {
			spawnArgs.SetInt( "healRoshDebounce", now + 5000 + JediRandomInt( 5001 ) );
		}
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JEDI_TWIN t=%d actor=%s partner=%s health=%d->%d count=%d\n", now, GetName( ),
							  partner->GetName( ), before, partner->health, count );
		}
	} else if ( order == jkx::twinOrder_t::FOLLOW ) {
		MoveTo( goal, healing ? 192.0f : 384.0f );
		FaceDuelOpponent( *partner );
	} else if ( order == jkx::twinOrder_t::RETREAT && threat ) {
		// Kothos_Retreat lets the ordinary Jedi AI take over only after
		// a full second of blocked steering, not on the first failed probe.
		const bool backing = move.fl.moving && move.moveCommand == MOVE_OUT_OF_RANGE && move.goalEntity == threat;
		const bool blocked = backing && move.fl.blocked;
		if ( blocked || ( !backing && !Evade( *threat ) ) ) {
			if ( !spawnArgs.FindKey( "kothosBlockedSince" ) ) {
				spawnArgs.SetInt( "kothosBlockedSince", now );
			} else if ( jkx::KothosBlockedJK3( now, spawnArgs.GetInt( "kothosBlockedSince" ) ) ) {
				spawnArgs.Delete( "twinSupport" );
				spawnArgs.Delete( "twinWeaponLockUntil" );
				return false;
			}
		} else {
			spawnArgs.Delete( "kothosBlockedSince" );
		}
		FaceDuelOpponent( *threat );
		const bool pain = GetPainDebounceTime( ) > now;
		if ( threat->IsType( idActor::Type ) && CombatPhase( ) != FORCE_CAST && attackReady &&
			 ( pain || ( health < 100 && JediRandomInt( 31 + 10 * skill ) > 20 ) ||
			   !JediRandomInt( 81 - 20 * skill ) ) ) {
			spawnArgs.Delete( "twinWeaponLockUntil" );
			idActor					&target	  = static_cast<idActor &>( *threat );
			const jkx::twinDefense_t defense  = jkx::TwinDefenseJK3( JediRandomInt( 8 + skill ) );
			int						 duration = 0;
			switch ( defense ) {
				case jkx::twinDefense_t::Push:
					StartForcePower( FORCE_PUSH, target, spawnArgs.GetInt( "force_push_level" ) );
					duration = jkx::TwinWeaponTimeJK3( true, skill, JediRandomInt( 2001 ) );
					break;
				case jkx::twinDefense_t::Drain:
					// ForceDrain2 starts before weaponTime is assigned. Waiting for
					// the next actor update would block the cast for its entire hold.
					jkx::ForceDrainJK3( *this, idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( ), true );
					duration = jkx::TwinWeaponTimeJK3( false, skill, JediRandomInt( 3001 ) );
					spawnArgs.SetInt( "draining", now + duration );
					break;
				case jkx::twinDefense_t::Grip:
					if ( jk2::ActorInFOV( *this, target, idAngles( lookAng.pitch, move.current_yaw, 0.0f ).ToForward( ),
										  20, 30 ) ) {
						duration = jkx::TwinWeaponTimeJK3( false, skill, JediRandomInt( 3001 ) );
						spawnArgs.SetInt( "gripping", now + 3000 );
						StartForcePower( FORCE_GRIP, target, spawnArgs.GetInt( "force_grip_level" ) );
					}
					break;
				case jkx::twinDefense_t::Lightning: {
					const int rank = spawnArgs.GetInt( "force_lightning_level" );
					StartForcePower( FORCE_LIGHTNING, target, rank );
					if ( rank > 1 ) {
						duration = jkx::TwinWeaponTimeJK3( false, skill, JediRandomInt( 3001 ) );
						spawnArgs.SetInt( "holdLightning", now + duration );
					} else {
						duration = phaseEnd - now;
					}
					break;
				}
			}
			if ( duration > 0 ) {
				spawnArgs.SetInt( "force_weapon_until", now + duration );
				if ( !pain && health >= 100 ) {
					spawnArgs.SetInt( "attackDelay", now + duration );
				}
			}
		}
		TimersApply( *threat );
	} else {
		StopMove( MOVE_STATUS_DONE );
		if ( threat ) {
			FaceDuelOpponent( *threat );
		}
	}
	return true;
}
