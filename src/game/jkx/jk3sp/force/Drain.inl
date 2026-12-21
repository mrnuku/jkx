// Academy SP wp_saber.cpp. Keep the victim by spawn identity across saves.
static bool Drainable( idActor &caster, idEntity *target ) {
	return target && target != &caster && target->IsType( idActor::Type ) && target->health > 0 &&
		   target->fl.takedamage && !target->IsHidden( ) && !target->spawnArgs.GetBool( "force_immune" ) &&
		   !target->IsType( jkxGroundDroid::Type ) && !target->IsType( jkxImperialProbe::Type ) &&
		   !target->IsType( jkxGalakMech::Type ) && !target->spawnArgs.GetBool( "droid" ) &&
		   !ForceClass( *target, "sand_creature" ) && !ForceClass( *target, "atst" ) &&
		   !ForceClass( *target, "minemonster" ) && !ForceClass( *target, "seeker" ) &&
		   !ForceClass( *target, "sentry" ) && !ForceClass( *target, "saber_droid" ) &&
		   !ForceClass( *target, "assassin_droid" ) && static_cast<idActor *>( target )->team != caster.team &&
		   !jkxSaberMoveController::IsPaired( target );
}

static void StopDrain( idActor &caster ) {
	idDict	  &args = caster.spawnArgs;
	const bool grab = args.GetInt( "force_drain_target" ) != 0;
	args.Delete( "force_drain_target" );
	args.SetInt( "force_drain_ready", gameLocal.time + ( args.GetInt( "force_drain_level" ) == 1 ? 3000 : 1000 ) );
	if ( caster.health > 0 && !gameLocal.inCinematic && caster.IsType( idPlayer::Type ) ) {
		StartJK2ForceGesture( static_cast<idPlayer &>( caster ),
							  grab ? "BOTH_FORCE_DRAIN_GRAB_END" : "BOTH_FORCE_DRAIN_RELEASE", 0 );
	}
}

static bool CheckForceDraineeStopMe( idActor &caster, idEntity &victim, bool grab ) {
	if ( !victim.IsType( jkxJedi::Type ) || !static_cast<jkxJedi &>( victim ).BreakForceJK3( caster, true, grab ) ) {
		return false;
	}
	victim.spawnArgs.Delete( "force_drain_grabbed" );
	ForcePowerStopJK3( caster, campaignPower_t::Drain );
	caster.spawnArgs.SetInt( "force_drain_ready", gameLocal.time + 4000 );
	return true;
}

static void ForceDrainDamage( idActor &caster, idEntity &victim, int rank, bool grab, const idVec3 &direction ) {
	const int absorb = ActiveRank( victim, campaignPower_t::Absorb );
	const int amount = DrainAmount( rank, grab, absorb );
	if ( absorb ) {
		AbsorbConversion( victim, rank, 0 );
	}
	if ( !amount ) {
		return;
	}
	idDict	 &args		= victim.spawnArgs;
	const int available = victim.IsType( idPlayer::Type ) || victim.IsType( jkxJedi::Type )
							  ? GetForcePower( args )
							  : args.GetInt( "forcePower" );
	const int drain		= Min( available, amount );
	const int damage	= Min( victim.health, amount - drain );
	if ( drain ) {
		args.SetInt( "forcePower", available - drain );
		args.SetInt( "force_regen_at", gameLocal.time + 800 );
	}
	if ( damage ) {
		victim.Damage( &caster, &caster, direction, "damage_force_drain", damage, INVALID_JOINT );
	}
	const int maximum = caster.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( caster ).inventory.maxHealth
														: caster.spawnArgs.GetInt( "health", "100" );
	const int previousHealth = caster.health;
	caster.health = Max( caster.health, Min( rank == 3 ? maximum * 5 / 4 : maximum, caster.health + drain + damage ) );
	if ( caster.health > maximum && caster.health > previousHealth && caster.IsType( idPlayer::Type ) ) {
		caster.spawnArgs.SetBool( "overchargedHealth", true );
	}
	args.SetInt( "force_drained_until", gameLocal.time + 250 );
	ForceSoundJK3( victim, "drained" );
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_DRAIN actor=%s target=%s grab=%d energy=%d damage=%d hp=%d t=%d\n", caster.GetName( ),
						  victim.GetName( ), int( grab ), drain, damage, caster.health, gameLocal.time );
	}
}

static idEntity *DrainTrace( idActor &caster, const idVec3 &start, const idVec3 &end ) {
	trace_t trace;
	gameLocal.TracePoint( &caster, trace, start, end, MASK_SHOT_BOUNDINGBOX, &caster );
	return trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
}

bool ForceDrainJK3( idActor &caster, const idVec3 &forward, bool held ) {
	idDict	  &args	  = caster.spawnArgs;
	const int  now	  = gameLocal.time;
	const int  rank	  = args.GetInt( "force_drain_level" );
	const bool active = ActiveRank( caster, campaignPower_t::Drain ) != 0;
	if ( !active && ( !held || args.GetInt( "leanofs" ) || ForceStartBlockedSP( caster, forceActionSP_t::Drain ) ) ) {
		return false;
	}
	if ( !AcademyForce( caster ) || rank < 1 || rank > 3 || caster.health <= 0 || gameLocal.inCinematic ||
		 args.GetInt( "force_lightning_until" ) > now || args.GetInt( "force_grip_target" ) ||
		 jkxSaberMoveController::IsPaired( &caster ) || GetForcePower( args ) < ( active ? 1 : 25 ) ||
		 args.GetInt( "force_drain_ready" ) > now ) {
		ForcePowerStopJK3( caster, campaignPower_t::Drain );
		return false;
	}
	const idVec3 eye = caster.GetEyePosition( );
	if ( !active ) {
		idEntity  *target = DrainTrace( caster, eye, eye + forward * 64.0f );
		const bool grab	  = !args.GetBool( "saber_active" ) && Drainable( caster, target ) &&
							CanHoldJK3( *target, true ) && caster.GetPhysics( )->HasGroundContacts( ) &&
							target->GetPhysics( )->HasGroundContacts( );
		if ( !grab && rank == 1 ) {
			return false;
		}
		if ( grab ) {
			if ( target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->RepelDrain( caster, rank ) ) {
				return false;
			}
			args.SetInt( "force_drain_target", gameLocal.GetSpawnId( target ) );
		} else {
			ForcePowerStopJK3( caster, campaignPower_t::Protect );
			ForcePowerStopJK3( caster, campaignPower_t::Absorb );
		}
		ForcePowerDrain( caster, grab ? 10 : 1 );
		jkxCampaign::RecordPower( caster, "drain" );
		ForceSoundJK3( caster, "drain" );
		args.SetInt( "force_drain_tick", now + ( grab ? 250 : 0 ) );
		args.SetInt( "force_drain_until", now + ( rank == 1 ? 5000 : 500 ) );
		const char *clip = grab ? "BOTH_FORCE_DRAIN_GRAB_START" : "BOTH_FORCE_DRAIN_START";
		if ( caster.IsType( idPlayer::Type ) ) {
			StartJK2ForceGesture( static_cast<idPlayer &>( caster ), clip, 0 );
		} else {
			idAnimator &rig	 = *caster.GetAnimator( );
			const int	anim = rig.GetAnim( grab ? "BOTH_FORCE_DRAIN_GRAB_HOLD" : "BOTH_FORCE_DRAIN_HOLD" );
			if ( anim ) {
				rig.CycleAnim( ANIMCHANNEL_TORSO, anim, now, 80 );
			}
		}
	}
	if ( held && rank > 1 ) {
		args.SetInt( "force_drain_until", now + 500 );
	}
	args.SetInt( "force_regen_at", now + 500 );
	args.SetInt( "force_weapon_until", now + 100 );
	idEntityPtr<idEntity> ref;
	if ( args.GetInt( "force_drain_target" ) ) {
		ref.SetSpawnId( args.GetInt( "force_drain_target" ) );
		idEntity *target = ref.GetEntity( );
		if ( !Drainable( caster, target ) ||
			 ( target->GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetOrigin( ) ).LengthSqr( ) > 96 * 96 ||
			 DrainTrace( caster, eye, target->GetPhysics( )->GetAbsBounds( ).GetCenter( ) ) != target ) {
			ForcePowerStopJK3( caster, campaignPower_t::Drain );
			return false;
		}
		if ( CheckForceDraineeStopMe( caster, *target, true ) ) {
			return false;
		}
		args.SetInt( "force_stand_until", now + 100 );
		target->spawnArgs.SetInt( "force_drain_grabbed", now + 100 );
		SetForceLookTarget( caster, *target );
	}
	if ( args.GetInt( "force_drain_tick" ) > now ) {
		if ( ref.GetEntity( ) && gameLocal.random.RandomInt( 5 ) == 0 ) {
			ForcePowerDrain( caster, 1 );
		}
		return true;
	}
	args.SetInt( "force_drain_tick", now + 200 );
	int drained = 0;
	if ( ref.GetEntity( ) ) {
		ForceDrainDamage( caster, *ref.GetEntity( ), rank, true, forward );
		const bool fast = rank > 2 || ref.GetEntity( )->IsType( idPlayer::Type );
		args.SetInt( "force_drain_tick", now + ( fast ? 100 + gameLocal.random.RandomInt( 401 )
													  : 200 + gameLocal.random.RandomInt( 601 ) ) );
		drained = 3;
	} else if ( rank == 2 ) {
		idEntity *target = DrainTrace( caster, eye, eye + forward * 512.0f );
		if ( Drainable( caster, target ) ) {
			if ( CheckForceDraineeStopMe( caster, *target, false ) ) {
				return false;
			}
			ForceDrainDamage( caster, *target, rank, false, forward );
			++drained;
		}
	} else {
		const idVec3 hand = LightningHand( caster );
		idEntity	*targets[ MAX_GENTITIES ];
		const int	 count =
			gameLocal.EntitiesTouchingBounds( &caster, idBounds( eye ).Expand( 512 ), -1, targets, MAX_GENTITIES );
		for ( int i = 0; i < count; ++i ) {
			idEntity *target = targets[ i ];
			if ( !Drainable( caster, target ) ) {
				continue;
			}
			const idVec3 center = target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
			idVec3		 dir	= center - hand;
			if ( dir.Normalize( ) < 512 && dir * forward >= 0.5f && DrainTrace( caster, hand, center ) == target ) {
				if ( CheckForceDraineeStopMe( caster, *target, false ) ) {
					continue;
				}
				ForceDrainDamage( caster, *target, rank, false, dir );
				++drained;
			}
		}
	}
	ForcePowerDrain( caster, Max( 1, drained ) );
	return true;
}
