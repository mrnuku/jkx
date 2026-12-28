// Copyright (C) 2026 JKX
// Academy SP wp_saber.cpp. Keep the victim by spawn identity across saves.
static bool Drainable( idActor &caster, idEntity *target ) {
	return target && target != &caster && target->IsType( idActor::Type ) && target->health > 0 &&
		   target->fl.takedamage && !target->IsHidden( ) && !target->spawnArgs.GetBool( "force_immune" ) &&
		   !target->spawnArgs.GetBool( "no_force" ) && !MechanicalActorSP( *target ) &&
		   !ForceClass( *target, "sand_creature" ) && !ForceClass( *target, "vehicle" ) &&
		   !ForceClass( *target, "minemonster" ) &&
		   ( static_cast<idActor *>( target )->team != caster.team || ForceEnemySP( caster ) == target ) &&
		   !jkxSaberMoveController::IsPaired( target );
}

static void StopDrain( idActor &caster ) {
	idDict	  &args = caster.spawnArgs;
	const bool grab = args.GetInt( "force_drain_target" ) != 0;
	if ( grab ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( args.GetInt( "force_drain_target" ) );
		if ( ref.GetEntity( ) ) {
			ref.GetEntity( )->spawnArgs.Delete( "force_drain_grabbed" );
		}
	}
	args.Delete( "force_drain_target" );
	args.SetInt( "force_drain_ready", gameLocal.time + ( args.GetInt( "force_drain_level" ) == 1 ? 3000 : 1000 ) );
	if ( caster.health <= 0 || gameLocal.inCinematic ) {
		return;
	}
	// WP_ForcePowerStop selects from the current torso, not the victim
	// pointer. A counter, pain or a script may already own the channel.
	idAnimator &rig	 = *caster.GetAnimator( );
	const char *pose = rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	close =
		!idStr::Icmp( pose, "BOTH_FORCE_DRAIN_GRAB_HOLD" ) || !idStr::Icmp( pose, "BOTH_FORCE_DRAIN_GRAB_START" );
	if ( !close && idStr::Icmp( pose, "BOTH_FORCE_DRAIN_HOLD" ) && idStr::Icmp( pose, "BOTH_FORCE_DRAIN_START" ) ) {
		if ( caster.IsType( idPlayer::Type ) &&
			 !idStr::Cmpn( args.GetString( "force_pose" ), "BOTH_FORCE_DRAIN_", 17 ) ) {
			ClearForcePoseSP( static_cast<idPlayer &>( caster ) );
		}
		return;
	}
	const char *release = close ? "BOTH_FORCE_DRAIN_GRAB_END" : "BOTH_FORCE_DRAIN_RELEASE";
	if ( caster.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( caster );
		if ( CanUseJK2Force( &player ) && !idStr::Cmpn( args.GetString( "force_pose" ), "BOTH_FORCE_DRAIN_", 17 ) ) {
			StartJK2ForceGesture( player, release, 0 );
		}
	} else if ( const int anim = rig.GetAnim( release ) ) {
		rig.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 80 );
		if ( close ) {
			rig.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 80 );
		}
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
							  ? CampaignForcePower( victim )
							  : args.GetInt( "forcePower" );
	const int drain		= Min( available, amount );
	// Raven disabled the no-kill clamp. Health credit precedes G_Damage
	// and includes the whole remainder, even on a killing blow.
	const int damage = amount - drain;
	if ( drain ) {
		args.SetInt( "forcePower", available - drain );
	}
	const int maximum = caster.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( caster ).inventory.maxHealth
														: caster.spawnArgs.GetInt( "health", "100" );
	const int previousHealth = caster.health;
	caster.health			 = DrainHealthJK3( caster.health, maximum, rank, amount );
	if ( caster.health > maximum && caster.health > previousHealth && caster.IsType( idPlayer::Type ) ) {
		caster.spawnArgs.SetBool( "overchargedHealth", true );
	}
	args.SetInt( "force_regen_at", gameLocal.time + 800 );
	args.SetInt( "force_drained_until", gameLocal.time + 250 );
	if ( gameLocal.random.RandomInt( 3 ) == 0 ) {
		ForceSoundJK3( victim, "drained" );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "FORCE_DRAIN actor=%s target=%s grab=%d energy=%d damage=%d hp=%d t=%d\n", caster.GetName( ),
						  victim.GetName( ), int( grab ), drain, damage, caster.health, gameLocal.time );
	}
	if ( damage ) {
		victim.Damage( &caster, &caster, direction, "damage_force_drain", damage, INVALID_JOINT );
	}
}

static void DeactivateDrainSaber( idActor &actor ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( false );
		}
	} else if ( actor.spawnArgs.GetBool( "saber_active" ) ) {
		// Avoid taking scripted saber ownership during a temporary hold.
		actor.spawnArgs.SetBool( "saber_active", false );
	}
}

static idEntity *DrainTrace( idActor &caster, const idVec3 &start, const idVec3 &end ) {
	trace_t trace;
	gameLocal.TracePoint( &caster, trace, start, end, MASK_SHOT_BOUNDINGBOX, &caster );
	return trace.fraction > 0.0f && trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
}

bool ForceDrainJK3( idActor &caster, const idVec3 &forward, bool held ) {
	idDict	  &args	  = caster.spawnArgs;
	const int  now	  = gameLocal.time;
	const int  rank	  = args.GetInt( "force_drain_level" );
	const bool active = ActiveRank( caster, campaignPower_t::Drain ) != 0;
	const bool zoom =
		caster.IsType( idPlayer::Type ) && ( static_cast<idPlayer &>( caster ).IsZoomed( ) ||
											 args.GetBool( "binoculars_active" ) || args.GetBool( "goggles_active" ) );
	if ( !active && ( !held || zoom || args.GetInt( "leanofs" ) || args.GetInt( "force_weapon_until" ) > now ||
					  ForceStartBlockedSP( caster, forceActionSP_t::Drain ) ) ) {
		return false;
	}
	if ( !AcademyForce( caster ) || rank < 1 || rank > 3 || caster.health <= 0 || gameLocal.inCinematic ||
		 args.GetInt( "force_lightning_until" ) > now || args.GetInt( "force_grip_target" ) ||
		 jkxSaberMoveController::IsPaired( &caster ) || CampaignForcePower( caster ) < ( active ? 1 : 25 ) ||
		 args.GetInt( "force_drain_ready" ) > now ) {
		ForcePowerStopJK3( caster, campaignPower_t::Drain );
		return false;
	}
	const idVec3 eye = caster.GetEyePosition( );
	if ( !active ) {
		idEntity  *target = DrainTrace( caster, eye, eye + forward * drainGrabRangeJK3 );
		const bool grab	  = Drainable( caster, target ) && CanHoldJK3( *target, true ) &&
							caster.GetPhysics( )->HasGroundContacts( ) && target->GetPhysics( )->HasGroundContacts( );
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
		ForcePowerDrain( caster, DrainStartCostJK3( rank, grab ) );
		jkx::RecordPower( caster, "drain" );
		ForceSoundJK3( caster, "drain" );
		args.SetInt( "force_drain_tick", rank == 1 ? 0 : now );
		args.SetInt( "force_drain_until", now + 500 );
		const char *clip = grab ? "BOTH_FORCE_DRAIN_GRAB_START" : "BOTH_FORCE_DRAIN_HOLD";
		if ( grab ) {
			InterruptForceSaberSP( caster );
		}
		if ( caster.IsType( idPlayer::Type ) ) {
			StartJK2ForceGesture( static_cast<idPlayer &>( caster ), clip, 0 );
		} else {
			idAnimator &rig	 = *caster.GetAnimator( );
			const int	anim = rig.GetAnim( clip );
			if ( anim ) {
				if ( grab ) {
					rig.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 80 );
					rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 80 );
				} else {
					rig.CycleAnim( ANIMCHANNEL_TORSO, anim, now, 80 );
				}
			}
		}
	}
	if ( held ) {
		args.SetInt( "force_drain_until", now + 500 );
	}
	const bool grabbing = args.GetInt( "force_drain_target" ) != 0;
	if ( active && grabbing && !caster.IsType( idPlayer::Type ) ) {
		idAnimator		  &rig	 = *caster.GetAnimator( );
		const idAnimBlend *torso = rig.CurrentAnim( ANIMCHANNEL_TORSO );
		const int		   hold	 = rig.GetAnim( "BOTH_FORCE_DRAIN_GRAB_HOLD" );
		if ( hold && torso->AnimNum( ) != hold &&
			 DrainHoldJK3( !idStr::Icmp( torso->AnimFullName( ), "BOTH_FORCE_DRAIN_GRAB_START" ),
						   torso->IsDone( now ) ) ) {
			rig.CycleAnim( ANIMCHANNEL_TORSO, hold, now, 80 );
			rig.CycleAnim( ANIMCHANNEL_LEGS, hold, now, 80 );
		}
	}
	if ( grabbing && ( !active || ( held && rank > 1 && !zoom && !args.GetInt( "leanofs" ) ) ) ) {
		DeactivateDrainSaber( caster );
		const float scale = caster.IsType( idPlayer::Type ) && args.GetInt( "force_speed_until" ) > now
								? PlayerForceTimeScale( static_cast<idPlayer &>( caster ) )
								: 1.0f;
		args.SetInt( "force_weapon_until", now + GripWeaponTimeSP( scale ) );
	}
	idEntityPtr<idEntity> ref;
	if ( grabbing ) {
		ref.SetSpawnId( args.GetInt( "force_drain_target" ) );
		idEntity *target = ref.GetEntity( );
		// Once grabbed, Raven checks separation rather than retracing
		// the original eye ray as the victim moves against the caster.
		if ( !Drainable( caster, target ) ||
			 !KeepDrainGrabJK3(
				 ( target->GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetOrigin( ) ).LengthSqr( ) ) ) {
			ForcePowerStopJK3( caster, campaignPower_t::Drain );
			return false;
		}
		if ( JetEscapeJK3( caster, *target, true, args.GetInt( "force_drain_tick" ) ) ) {
			ForcePowerStopJK3( caster, campaignPower_t::Drain );
			return false;
		}
		if ( CheckForceDraineeStopMe( caster, *target, true ) ) {
			return false;
		}
		if ( GrabConversionJK3( caster, *target, rank ) == 0 ) {
			ForcePowerStopJK3( caster, campaignPower_t::Drain );
			return false;
		}
		DeactivateDrainSaber( *static_cast<idActor *>( target ) );
		args.SetInt( "force_stand_until", now + 100 );
		target->spawnArgs.SetInt( "force_drain_grabbed", now + 100 );
		SetForceLookTarget( caster, *target );
	}
	if ( !DrainPulseDueJK3( grabbing, now, args.GetInt( "force_drain_tick" ) ) ) {
		// A ranged beam spends at least one point per command, even
		// between pulses. A close grab only rolls for an extra drain.
		if ( !grabbing || gameLocal.random.RandomInt( 5 ) == 0 ) {
			ForcePowerDrain( caster, 1 );
		}
		if ( !grabbing ) {
			args.SetInt( "force_regen_at", now + 500 );
		}
		return true;
	}
	int drained = 0;
	if ( ref.GetEntity( ) ) {
		const int residual = GrabConversionJK3( caster, *ref.GetEntity( ), rank );
		if ( residual < 0 || gameLocal.random.RandomInt( 4 - residual ) + residual < 3 ) {
			const bool fast = rank > 2 || ref.GetEntity( )->IsType( idPlayer::Type );
			static_cast<idActor *>( ref.GetEntity( ) )->SetPainDebounceTime( 0 );
			ForceDrainDamage( caster, *ref.GetEntity( ), rank, true, forward );
			if ( ref.GetEntity( ) ) {
				static_cast<idActor *>( ref.GetEntity( ) )->SetPainDebounceTime( now + 2000 );
			}
			args.SetInt( "force_drain_tick", now + ( fast ? 100 + gameLocal.random.RandomInt( 401 )
														  : 200 + gameLocal.random.RandomInt( 601 ) ) );
		}
		drained = 3;
	} else if ( rank == 2 ) {
		idEntity *target = TraceForceRaySP( caster, forward, true );
		if ( !target ) {
			// A miss returns before the pulse and recovery deadlines.
			ForcePowerDrain( caster, 1 );
			return true;
		}
		if ( Drainable( caster, target ) ) {
			if ( CheckForceDraineeStopMe( caster, *target, false ) ) {
				ForcePowerDrain( caster, 1 );
				return false;
			}
			ForceDrainDamage( caster, *target, rank, false, forward );
			++drained;
		}
	} else {
		const idVec3 hand = LightningHand( caster );
		const idVec3 origin = caster.GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetGravityNormal( ) * 24.0f;
		idEntity	*targets[ MAX_GENTITIES ];
		const int	 count =
			gameLocal.EntitiesTouchingBounds( &caster, idBounds( origin ).Expand( 512 ), -1, targets, MAX_GENTITIES );
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( hand );
		for ( int i = 0; i < count; ++i ) {
			idEntity *target = targets[ i ];
			if ( !Drainable( caster, target ) ) {
				continue;
			}
			const idBounds bounds = target->GetPhysics( )->GetAbsBounds( );
			const idVec3   center = bounds.GetCenter( );
			idVec3		   dir	  = center - origin;
			dir.Normalize( );
			// Like Lightning, measure to the bounds and aim at their center.
			// Drain checks the hand PVS but traces from the caster origin.
			if ( !LightningTarget( bounds.ShortestDistance( origin ), dir * forward, 512.0f ) ||
				 !gameLocal.pvs.InCurrentPVS( pvs, center ) ) {
				continue;
			}
			trace_t hit;
			gameLocal.TracePoint( &caster, hit, origin, center, MASK_SHOT_RENDERMODEL, &caster );
			if ( hit.fraction < 1.0f && gameLocal.GetTraceEntity( hit ) != target ) {
				continue;
			}
			if ( target->IsType( jkxJedi::Type ) && target->spawnArgs.GetInt( "force_jump_level" ) > 0 &&
				 gameLocal.random.RandomInt( 5 ) == 0 &&
				 !static_cast<jkxJedi *>( target )->DodgeEvasion( caster, origin, center ) ) {
				continue;
			}
			if ( CheckForceDraineeStopMe( caster, *target, false ) ) {
				continue;
			}
			ForceDrainDamage( caster, *target, rank, false, dir );
			++drained;
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( !grabbing ) {
		args.SetInt( "force_drain_tick", now + 200 );
		args.SetInt( "force_regen_at", now + 500 );
	}
	ForcePowerDrain( caster, Max( 1, drained ) );
	return true;
}
