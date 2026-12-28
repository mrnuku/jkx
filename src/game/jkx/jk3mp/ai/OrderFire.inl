// Copyright (C) 2026 JKX
// Both orders submit a server shot. The behavior owns selection and
// facing, while the existing infantry weapon path owns timing and effects.
void jkxNPC::OrderFireJK3MP( idActor &target, const idVec3 &muzzle, const idVec3 &aim ) {
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *this );
	const bool			allowed = !spawnArgs.GetBool( "dontFire" ) && !jkx::ProtectedTargetJK3MP( *this, target );
	if ( !jkx::OrderFireReadyJK3MP( allowed, gameLocal.time, spawnArgs.GetInt( "weaponUntil" ),
									spawnArgs.GetInt( "shotTime" ), spawnArgs.GetInt( "attackDelay" ) ) ||
		 !jkx::InfantryWeaponJK3MP( weapon ) || weapon == jkx::weapon_t::WP_MELEE ) {
		return;
	}
	const float distance = ( aim - muzzle ).LengthSqr( );
	if ( jkx::InfantryRocketUnsafeJK3MP( weapon, distance ) ) {
		return;
	}
	const bool alternate = jkx::InfantryAlternateJK3MP( weapon, spawnArgs.GetBool( "alt_fire" ), distance );
	jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
	CheckAttackScript( );
	if ( GetEnemy( ) == &target && health > 0 && target.health > 0 && weapon == jkxWeaponFire::Equipped( *this ) ) {
		ShootInfantryJK3MP( weapon, alternate, false, jk2::ActorHeadSpot( *this ), muzzle, aim );
	}
}

void jkxNPC::NavigationFireJK3MP( ) {
	// Native ScriptedMove owns the arena goal. The campaign-only
	// BeginNavGoal flag is never set by the server's SET_NAVGOAL stub.
	if ( gameLocal.isClient || !aifl.scripted || !move.goalEntity ||
		 move.goalEntity->GetInstance( ) != GetInstance( ) || aifl.action || aifl.dead ||
		 spawnArgs.GetBool( "inactive" ) || spawnArgs.GetBool( "passive" ) || combat.fl.ignoreEnemies ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || spawnArgs.GetBool( "anim_hold_upper" ) || painTime > gameLocal.time ||
		 health <= 0 || IsHidden( ) || WaitingForOrder( ) ) {
		return;
	}
	// NPC_BSDefault keeps an existing enemy with LOOK off. A nav task
	// suppresses autonomous movement, never replace its goal to chase.
	idEntity *target = GetEnemy( );
	if ( target && !ValidEnemyJK3MP( *target, true ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	if ( !target && spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckClassicEnemyJK3MP( ) ) {
		target = GetEnemy( );
	}
	if ( !target || !target->IsType( idActor::Type ) ) {
		return;
	}
	idActor		&actor	= *static_cast<idActor *>( target );
	const idVec3 aim	= jkx::ArenaSenseOrigin( actor );
	const idVec3 eyes	= jk2::ActorHeadSpot( *this );
	const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( jkxWeaponFire::Equipped( *this ), true, eyes, viewAxis );
	TurnToward( aim );
	idVec3		delta	 = aim - jkx::OutcastActorOrigin( *this );
	const float distance = delta.LengthSqr( );
	delta.Normalize( );
	if ( jkx::BobaFacingJK3MP( distance, delta * viewAxis[ 0 ] ) && CanShootAt( actor, muzzle ) ) {
		OrderFireJK3MP( actor, muzzle, aim );
	}
}

// NPC_CheckCanAttack traces through one weak pane. EntIsGlass is a
// separate test from the glass flag used by ST_Attack.
static bool ShotThroughGlassJK3MP( const idEntity *hit ) {
	return hit && hit->health <= 100 && hit->spawnArgs.GetInt( "count" ) == 1 &&
		   !idStr::Icmp( hit->spawnArgs.GetString( "source_classname" ), "func_breakable" );
}

static idEntity *TrackTraceJK3MP( jkxNPC &self, idActor &target, trace_t &trace, const idVec3 &from, const idVec3 &to,
								  int mask ) {
	gameLocal.TracePoint( &self, trace, from, to, mask, &self );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( hit != &target && ShotThroughGlassJK3MP( hit ) ) {
		const idVec3 start = trace.endpos;
		gameLocal.TracePoint( &self, trace, start, to, mask, hit );
		hit = gameLocal.GetTraceEntity( trace );
	}
	return hit;
}

static bool TrackVisibleJK3MP( jkxNPC &self, idActor &target, const idVec3 &eyes, const idVec3 &forward ) {
	// CHECK_360 | CHECK_FOV omits CHECK_VISRANGE. CanSee probes
	// origin, head and legs, with one glass retry per probe.
	const idVec3 center	  = jkx::ArenaSenseOrigin( target );
	const idVec3 points[] = { center, jk2::ActorHeadSpot( target ), center - idVec3( 0, 0, 12 ) };
	for ( const idVec3 &point : points ) {
		trace_t trace;
		TrackTraceJK3MP( self, target, trace, eyes, point, MASK_OPAQUE );
		if ( trace.fraction == 1 || trace.c.entityNum == target.entityNumber ) {
			return jk2::ActorInFOV( self, target, forward, self.spawnArgs.GetFloat( "hfov", "90" ),
									self.spawnArgs.GetFloat( "vfov", "60" ) );
		}
	}
	return false;
}

void jkxNPC::RunAndShootJK3MP( ) {
	// Both search exits call the classic enemy check again. RunAndShoot
	// uses StandTrackAndShoot with canDuck false, so it only ducks when
	// defending against an opponent's attack inside CheckCanAttack.
	if ( !gameLocal.isServer || !CheckClassicEnemyJK3MP( ) ) {
		return;
	}
	idEntity		   *target = GetEnemy( );
	const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *this );
	if ( !target || !target->IsType( idActor::Type ) || target->fl.notarget || !jkx::InfantryWeaponJK3MP( weapon ) ) {
		return;
	}
	idActor		  &actor  = *static_cast<idActor *>( target );
	const int	   now	  = gameLocal.time;
	const idVec3   eyes	  = jk2::ActorHeadSpot( *this );
	const idVec3   muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, viewAxis );
	idVec3		   offsets;
	idVec3		   errors;
	const idAngles desired = jkx::FollowerAimPoint( spawnArgs, actor, muzzle, offsets, errors );
	const idVec3   spot	   = jk2::ActorHeadSpot( actor ) + offsets;
	const float	   range   = ( spot - muzzle ).Length( );
	idAngles	   aim	   = viewAxis[ 0 ].ToAngles( );
	jkx::TurnFollowerAim( aim, desired, errors );
	TurnToward( muzzle + aim.ToForward( ) * 512.0f );
	if ( range > RangedWeaponDistance( ) || spawnArgs.GetInt( "weaponUntil" ) > now ||
		 spawnArgs.GetBool( "dontFire" ) || jkx::ProtectedTargetJK3MP( *this, actor ) ||
		 !TrackVisibleJK3MP( *this, actor, eyes, viewAxis[ 0 ] ) ) {
		return;
	}
	if ( actor.IsType( idAI::Type ) && static_cast<idAI &>( actor ).GetEnemy( ) == this &&
		 actor.spawnArgs.GetInt( "attackButtonUntil" ) > now &&
		 spawnArgs.GetFloat( "evasion", "3" ) > 4 * gameLocal.random.RandomFloat( ) ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "infantryDuck", true );
		spawnArgs.SetInt( "duck", now + 100 );
		return;
	}
	// The angles updated this command are pending. Test the current
	// facing ray rather than granting an unobstructed aimed shot.
	const idVec3		   end = muzzle + viewAxis[ 0 ] * range;
	trace_t				   trace;
	idEntity			  *hit	   = TrackTraceJK3MP( *this, actor, trace, muzzle, end, MASK_SHOT_BOUNDINGBOX );
	const jkx::npcTeamMP_t hostile = jkx::ArenaNPCSide( *this, true );
	const jkx::npcTeamMP_t side =
		hit && hit->IsType( idActor::Type ) ? jkx::ArenaNPCSide( *hit ) : jkx::npcTeamMP_t::Free;
	float scale = 1.0f;
	if ( hit != target && ( side == jkx::npcTeamMP_t::Free || side != hostile ) ) {
		if ( side != jkx::npcTeamMP_t::Free && side == jkx::ArenaNPCSide( *this ) ) {
			return;
		}
		// In codemp ENTITYNUM_NONE and WORLD both have zero health,
		// entering the weak-obstruction branch. Barrel logic is disabled.
		scale = 0.5f;
		if ( hit && hit->health > 30 && !ShotThroughGlassJK3MP( hit ) ) {
			const float tolerance = 128.0f - 16.0f * spawnArgs.GetFloat( "aim", "3" );
			const float miss	  = ( end - spot ).Length( );
			const bool	retry	  = miss > gameLocal.random.RandomFloat( ) * tolerance;
			scale = jkx::TrackScaleJK3MP( tolerance, miss, retry, retry ? gameLocal.random.RandomFloat( ) : 0 );
			if ( scale <= 0 ) {
				return;
			}
		}
	}
	// The search transition goes through NPC_CheckAttack, not the
	// Stormtrooper attackDelay or launcher safety gate.
	if ( !jkx::NPCCheckAttack( spawnArgs.GetFloat( "aggression", "3" ), scale, gameLocal.random.RandomFloat( ), now,
							   spawnArgs.GetInt( "shotTime" ) ) ) {
		return;
	}
	const bool alternate = spawnArgs.GetBool( "alt_fire" );
	jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
	CheckAttackScript( );
	if ( GetEnemy( ) == target && health > 0 && target->health > 0 && weapon == jkxWeaponFire::Equipped( *this ) ) {
		ShootInfantryJK3MP( weapon, alternate, false, eyes, muzzle, muzzle + aim.ToForward( ) * range );
	}
}
