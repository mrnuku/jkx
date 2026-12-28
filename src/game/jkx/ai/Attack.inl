// Copyright (C) 2026 JKX
void jkxNPC::RecordShotSP( jkx::weapon_t weapon, bool alternate ) {
	const bool academy = AcademyBehavior( );
	const int  skill   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( spawnArgs.GetBool( "playerControlled" ) || CinematicDirectFire( ) ) {
		// Direct FireWeapon calls don't schedule NPC inputs. Preserve the
		// existing observer deadline without advancing either random stream.
		const int debounce = jk2::RangedAttackDebounce( weapon, alternate, skill );
		if ( debounce ) {
			spawnArgs.SetInt( "attackDebounceTime", gameLocal.time + debounce );
		}
		return;
	}
	const bool dual	   = academy && weapon == jkx::weapon_t::WP_BLASTER_PISTOL && HasOffhandPistolJK3( );
	const bool single  = spawnArgs.FindKey( "burstSpacing" ) != NULL;
	const int  spacing =
		single ? spawnArgs.GetInt( "burstSpacing" )
			   : jkx::ShotSpacingSP( weapon, academy, alternate, skill,
									 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "saboteur" ), dual );
	if ( !single && spacing <= 0 ) {
		return;
	}
	// The initial shot starts the count. Only subsequent inputs consume it.
	// The alternate E-11 already schedules these inputs as animation events.
	int count = 0;
	if ( !single && ( dual || ( weapon == jkx::weapon_t::WP_REPEATER && !alternate ) ||
					  ( weapon == jkx::weapon_t::WP_BLASTER && alternate ) ) ) {
		count = spawnArgs.GetInt( "burstCount" );
		if ( count > 0 ) {
			--count;
		} else {
			count = dual ? DecisionDelay( 4, 12 ) : weapon == jkx::weapon_t::WP_REPEATER ? DecisionDelay( 3, 10 ) : 3;
		}
	}
	spawnArgs.SetInt( "burstCount", count );
	const int delay =
		jkx::NPCShotDelaySP( academy, spacing, count, academy && !count ? DecisionDelay( -150, 150 ) : 0 );
	spawnArgs.SetInt( "shotTime", gameLocal.time + delay );
	if ( !count && alternate && weapon == jkx::weapon_t::WP_BLASTER ) {
		// Replace the estimate made when the three follow-ups were queued.
		// A negative Academy jitter can permit the next burst earlier.
		spawnArgs.SetInt( "authored_e11_next", gameLocal.time + delay );
	}
	const int jitter = academy && weapon != jkx::weapon_t::WP_BOT_LASER ? DecisionDelay( -100, 100 ) : 0;
	spawnArgs.SetInt( "attackDebounceTime",
					  gameLocal.time + jkx::NPCDebounceSP( weapon, academy, spacing, skill, jitter ) );
}

bool jkxNPC::CanAttackEnemy( idEntity &target, bool stationary ) {
	// Raven passes stationary from StandTrackAndShoot but tests the same
	// facing ray while moving. Never substitute a clear line to the head.
	if ( target.fl.notarget || ProtectedOpponent( &target ) || target.health <= 0 ) {
		return false;
	}
	idActor		   *actor  = target.IsType( idActor::Type ) ? static_cast<idActor *>( &target ) : NULL;
	idVec3			spot   = actor ? jk2::ActorHeadSpot( *actor ) : target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idBounds &bounds = target.GetPhysics( )->GetBounds( );
	idVec3			offset = spawnArgs.GetVector( "aimOfs" );
	if ( spawnArgs.GetInt( "aimErrorDebounceTime" ) < gameLocal.time ) {
		for ( int i = 0; i < 2; ++i ) {
			offset[ i ] =
				0.3f * ( bounds[ 0 ][ i ] + gameLocal.random.RandomFloat( ) * ( bounds[ 1 ][ i ] - bounds[ 0 ][ i ] ) );
		}
		offset.z = -Max( 0.0f, bounds[ 1 ].z - ( actor ? 24.0f : 0.0f ) ) * gameLocal.random.RandomFloat( );
		spawnArgs.SetVector( "aimOfs", offset );
		spawnArgs.SetInt( "aimErrorDebounceTime", gameLocal.time + DecisionDelay( 250, 2000 ) );
	}
	spot += offset;
	TurnToward( spot );
	const idVec3 muzzle	  = InfantryMuzzle( spawnArgs.GetString( "weapon_attack", "e11" ) );
	const float	 distance = ( spot - muzzle ).Length( );
	if ( distance > RangedWeaponDistance( ) || spawnArgs.FindKey( "weapon_charge_attack" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || spawnArgs.GetBool( "weapon_none" ) ||
		 !( actor ? TargetVisibleSP( *actor, true ) : CanSee( &target, true ) ) ) {
		return false;
	}
	if ( target.IsType( idAI::Type ) && static_cast<idAI &>( target ).GetEnemy( ) == this &&
		 target.spawnArgs.GetInt( "attackDebounceTime" ) > gameLocal.time &&
		 spawnArgs.GetFloat( "evasion", "3" ) > gameLocal.random.RandomFloat( ) * 4.0f ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "squadDuck", true );
		spawnArgs.SetInt( "duck", gameLocal.time + npcDecisionMsec );
		return false;
	}
	const idVec3 end = muzzle + distance * viewAxis[ 0 ];
	trace_t		 trace;
	gameLocal.TracePoint( this, trace, muzzle, end, MASK_SHOT_BOUNDINGBOX, this );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( hit && hit != &target && hit->spawnArgs.GetBool( "breakable_glass" ) ) {
		const idVec3 start = trace.endpos;
		gameLocal.TracePoint( this, trace, start, end, MASK_SHOT_BOUNDINGBOX, hit );
		hit = gameLocal.GetTraceEntity( trace );
	}
	const idActor *victim = hit && hit->IsType( idActor::Type ) ? static_cast<idActor *>( hit ) : NULL;
	float		   scale  = 1.0f;
	if ( hit != &target && !( victim && actor && victim->team == actor->team ) ) {
		if ( victim && victim->team == team ) {
			return false;
		}
		scale *= 0.5f;
		if ( hit && ( hit->health <= 30 || hit->spawnArgs.GetBool( "breakable_glass" ) ) ) {
			// Shoot through weak props, except a barrel which would catch
			// the shooter inside its own explosion.
			if ( !idStr::Icmp( hit->spawnArgs.GetString( "source_classname" ), "object_cargo_barrel1" ) &&
				 hit->spawnArgs.GetInt( "splashDamage" ) ) {
				if ( ( physicsObj.GetOrigin( ) - hit->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) <
					 Square( hit->spawnArgs.GetFloat( "splashRadius" ) ) ) {
					return false;
				}
				scale *= 2.0f;
			}
		} else {
			const float tolerance = 128.0f - 16.0f * spawnArgs.GetFloat( "aim", "3" );
			const float miss	  = ( end - spot ).Length( );
			if ( tolerance <= 0 ) {
				return false;
			}
			if ( miss > gameLocal.random.RandomFloat( ) * tolerance ) {
				scale *= 0.75f;
				if ( miss > gameLocal.random.RandomFloat( ) * tolerance ) {
					return false;
				}
			}
			scale *= ( tolerance - miss + 1.0f ) / tolerance;
		}
	}
	if ( !jkx::NPCCheckAttack( spawnArgs.GetFloat( "aggression", "3" ), scale, gameLocal.random.RandomFloat( ),
							   gameLocal.time, spawnArgs.GetInt( "shotTime" ) ) ) {
		return false;
	}
	return PerformAction( &actionRangedAttack, NULL, &actionTimerRangedAttack );
}
