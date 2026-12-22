#include "Specialist.h"

// Raven Academy AI_Jedi.cpp, Jedi_InSpecialMove and Kothos_HealRosh.
// Timers and pulse count use saved spawn args. Resolve living partners again after removal or reload.
bool jkxJedi::UpdateTwinsJK3( bool due ) {
	const int  now		 = gameLocal.time;
	const bool rosh		 = spawnArgs.GetBool( "darkRosh" );
	const bool waiting	 = spawnArgs.GetBool( "waitingForTwins" );
	const bool suspended = cinematic || gameLocal.inCinematic || IsHidden( ) || saberMoves.Paired( ) ||
						   IsFrozenSolid( ) || spawnArgs.GetInt( "force_grip_until" ) > now;
	if ( waiting ) {
		if ( suspended || !RoshPartner( *this, true ) || health >= spawnArgs.GetInt( "max_health" ) ) {
			spawnArgs.Delete( "waitingForTwins" );
			if ( aifl.scripted &&
				 !idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_FORCEHEAL_START" ) ) {
				ScriptedStop( );
			}
			if ( !suspended && !aifl.scripted && StartSpecialJK3( "BOTH_FORCEHEAL_STOP", NULL, 0 ) ) {
				spawnArgs.SetInt( "twinInvincibleUntil", phaseEnd );
				return true;
			}
			return false;
		}
		return true;
	}
	if ( suspended || aifl.scripted || saberMoves.Committed( ) || SaberInFlight( ) ) {
		return false;
	}
	if ( rosh ) {
		if ( health != 1 || spawnArgs.GetInt( "max_health" ) <= 1 || !due || WeaponBusy( ) ||
			 !RoshPartner( *this, true ) || !StartPhase( RECOVER, "BOTH_FORCEHEAL_START", false, false ) ) {
			return false;
		}
		StopMove( MOVE_STATUS_DONE );
		physicsObj.SetLinearVelocity( vec3_zero );
		spawnArgs.SetBool( "saber_active", false );
		spawnArgs.SetBool( "waitingForTwins", true );
		return true;
	}
	jkxJedi *partner = RoshPartner( *this, false );
	if ( !partner || partner->IsHidden( ) ) {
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
	const bool	 needsHeal = partner->spawnArgs.GetBool( "waitingForTwins" ) && partner->health < maximum;
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, GetEyePosition( ), partner->GetEyePosition( ), MASK_OPAQUE, this );
	const jkx::twinOrder_t order = jkx::KothosOrder(
		skill, needsHeal, spawnArgs.GetInt( "healRoshDebounce" ) <= now, ( goal - origin ).LengthSqr( ),
		trace.fraction == 1.0f || trace.c.entityNum == partner->entityNumber,
		threat && threat->health > 0 ? ( threat->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( )
									 : idMath::INFINITY );
	spawnArgs.SetBool( "twinSupport", true );
	if ( order != jkx::twinOrder_t::RETREAT ) {
		spawnArgs.Delete( "kothosBlockedSince" );
	}
	if ( order == jkx::twinOrder_t::HEAL ) {
		StopMove( MOVE_STATUS_DONE );
		EndForceChannel( false );
		spawnArgs.Delete( "draining" );
		jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t::Drain );
		FaceDuelOpponent( *partner );
		const char *clip = "BOTH_FORCE_2HANDEDLIGHTNING_HOLD";
		if ( phaseEnd <= now || idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), clip ) ) {
			if ( !StartPhase( RECOVER, clip, false, true ) ) {
				return true;
			}
		}
		const int before = partner->health;
		partner->health	 = Min( maximum, before + 1 + skill * 2 + JediRandomInt( 4 + skill ) );
		partner->spawnArgs.SetInt( "twinInvincibleUntil", now + 500 );
		if ( skill ) {
			spawnArgs.SetInt( "twinInvincibleUntil", now + 500 );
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
		MoveTo( goal, needsHeal ? 192.0f : 384.0f );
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
				return false;
			}
		} else {
			spawnArgs.Delete( "kothosBlockedSince" );
		}
		FaceDuelOpponent( *threat );
		const bool pain = GetPainDebounceTime( ) > now;
		if ( threat->IsType( idActor::Type ) && CombatPhase( ) != FORCE_CAST &&
			 jkx::TimerDone( spawnArgs, "attackDelay", now ) &&
			 ( pain || ( health < 100 && JediRandomInt( 31 + 10 * skill ) > 20 ) ||
			   !JediRandomInt( 81 - 20 * skill ) ) ) {
			idActor					&target	  = static_cast<idActor &>( *threat );
			const jkx::twinDefense_t defense  = jkx::TwinDefenseJK3( JediRandomInt( 8 + skill ) );
			int						 duration = 0;
			switch ( defense ) {
				case jkx::twinDefense_t::Push:
					StartForcePower( FORCE_PUSH, target, spawnArgs.GetInt( "force_push_level" ) );
					duration = jkx::TwinWeaponTimeJK3( true, skill, JediRandomInt( 2001 ) );
					break;
				case jkx::twinDefense_t::Drain:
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
