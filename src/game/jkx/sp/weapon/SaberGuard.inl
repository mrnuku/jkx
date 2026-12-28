// Copyright (C) 2026 JKX
// Included alongside the controller's contact-pass and reaction types.
static bool ActiveGuardHiltSP( const idActor &actor, bool secondary ) {
	if ( !actor.spawnArgs.GetBool( "saber_active", "1" ) ) {
		return false;
	}
	if ( actor.IsType( idPlayer::Type ) ) {
		return actor.spawnArgs.GetInt( secondary ? "sab_mask2" : "sab_mask1", "-1" ) != 0;
	}
	return !secondary || actor.spawnArgs.GetInt( "saberAnimLevel" ) == 6;
}

static int GuardDisarmBonusSP( const idActor &actor, int blade ) {
	int	 bonuses[ 2 ] = { };
	bool active[ 2 ]  = { };
	for ( int i = 0; i < 2; ++i ) {
		const idDict *hilt = ActorHiltJK3( actor, i != 0 );
		if ( hilt && ActiveGuardHiltSP( actor, i != 0 ) ) {
			active[ i ]	 = true;
			bonuses[ i ] = hilt->GetInt( ImpactGroup2JK3( *hilt, blade ) ? "disarmBonus2" : "disarmBonus" );
		}
	}
	return DisarmBonusJK3SP( active[ 0 ], bonuses[ 0 ], active[ 1 ], bonuses[ 1 ] );
}

static int GuardContactStrengthSP( const heldBlade_t &blade, idActor &actor, bool tracing, int power ) {
	const bool	  attacking = AttackingAtClash( blade.move, power, blade.specialAttack, true );
	const bool	  defending = DefendingAtClash( blade.move );
	const char	 *pose		= actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	  kata = pose && ( !idStr::Icmp( pose, "BOTH_A1_SPECIAL" ) || !idStr::Icmp( pose, "BOTH_A2_SPECIAL" ) ||
								   !idStr::Icmp( pose, "BOTH_A3_SPECIAL" ) );
	const idDict *second = ActorHiltJK3( actor, true );
	const idDict *hilt	 = tracing && blade.index >= 8 ? second : ActorHiltJK3( actor, false );
	const char	 *group	 = attacking ? "breakParryBonus" : "parryBonus";
	const bool	  extra = !tracing && ( attacking || defending ) && second && jk2::RandomInteger( gameLocal.random, 2 );
	// OpenJK extends the tracing attack bonus to the second blade group.
	// The defender still uses the primary hilt and a random offhand bonus.
	const bool group2 = tracing && attacking && hilt && ImpactGroup2JK3( *hilt, blade.index );
	return GuardPowerJK3SP( power, kata, attacking, defending, hilt && hilt->GetBool( "twoHanded" ),
							second && ActiveGuardHiltSP( actor, true ),
							hilt ? hilt->GetInt( group2 ? "breakParryBonus2" : group ) : 0, extra,
							extra ? second->GetInt( group ) : 0 );
}

static void PrepareGuardSP( const heldBlade_t &swing, const heldBlade_t &guard, contactPass_t &pass ) {
	idActor *attacker = swing.actor.GetEntity( );
	idActor *defender = guard.actor.GetEntity( );
	if ( !attacker || !defender || swing.baseDamage <= 0 ) {
		return;
	}
	pass.superBreakSP = !ParryFallSP( *attacker ) || !ParryFallSP( *defender );
	// Only Outcast weakens specials against master defenders. Academy left
	// that block commented out and added the per-hilt strength checks.
	pass.attackPowerSP = attacker->GetGameTitle( ) == GAME_JK3
							 ? GuardContactStrengthSP( swing, *attacker, true, swing.power )
							 : ClashPower( swing.power, swing.specialAttack, MasterSaberDefender( *defender ) );
	pass.guardPowerSP  = defender->GetGameTitle( ) == GAME_JK3
							 ? GuardContactStrengthSP( guard, *defender, false, guard.posePower )
							 : guard.posePower;
}

static bool GuardCanLoseHiltSP( const idActor &target ) {
	const idDict *hilt = ImpactHiltJK3( target, 0 );
	return target.spawnArgs.GetInt( "saber_defense" ) < 2 && ( !hilt || hilt->GetBool( "disarmable", "1" ) );
}

static bool BrokenDisarmSP( const heldBlade_t &swing, idActor &attacker, idActor &defender, saberMoveName_t guard ) {
	if ( gameLocal.isMultiplayer ) {
		return false;
	}
	if ( attacker.GetGameTitle( ) != GAME_JK3 ) {
		return GuardCanLoseHiltSP( defender ) &&
			   BrokenGuardDisarm( swing.move, swing.power, swing.specialAttack, guard,
								  !attacker.IsType( idPlayer::Type ), g_saberRealisticCombat.GetBool( ),
								  defender.spawnArgs.GetInt( "saber_defense" ), []( int count ) {
									  return jk2::RandomInteger( gameLocal.random, count );
								  } );
	}
	if ( !AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guard, true ) ||
		 !GuardCanLoseHiltSP( defender ) ) {
		return false;
	}
	return GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ),
						   3 - GuardDisarmBonusSP( attacker, swing.index ) ) <= 0;
}

static bool KnockDisarmSP( const heldBlade_t &swing, idActor &attacker, idActor &defender ) {
	if ( gameLocal.isMultiplayer || !GuardCanLoseHiltSP( attacker ) ) {
		return false;
	}
	if ( attacker.GetGameTitle( ) != GAME_JK3 ) {
		return CanDisarmOnParry( !attacker.IsType( idPlayer::Type ), g_saberRealisticCombat.GetBool( ),
								 attacker.spawnArgs.GetInt( "saber_defense" ) );
	}
	// Raven can knock only the right-hand saber loose. Manual player
	// defense also requires the extra one-in-three roll.
	return swing.index < 8 &&
		   GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ), GuardDisarmBonusSP( defender, 0 ) + 1 ) > 0 &&
		   ( !defender.IsType( idPlayer::Type ) || cvarSystem->GetCVarBool( "g_saberAutoBlocking" ) ||
			 !jk2::RandomInteger( gameLocal.random, 3 ) );
}

static void ResolveGuardSP( const heldBlade_t &swing, const heldBlade_t &guard, const contactPass_t &pass,
							reaction_t &reaction, reaction_t &outgoing ) {
	idActor *attacker = swing.actor.GetEntity( );
	idActor *defender = guard.actor.GetEntity( );
	if ( !attacker || !defender || pass.superBreakSP ) {
		return;
	}
	const bool academy = attacker->GetGameTitle( ) == GAME_JK3;
	const int  power   = pass.attackPowerSP;
	const int  defense = defender->spawnArgs.GetInt( "saber_defense" );
	const int  offense = attacker->spawnArgs.GetInt( "saber_offense" );
	if ( !guard.activeDefense ) {
		const int  margin = offense - defense;
		const int  roll	  = power > 2 ? 0 : GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ), margin + 1 );
		const bool follow = power > 2 || roll != 0;
		if ( power <= 2 && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "DUEL_PASSIVE_GUARD t=%d attacker=%s defender=%s power=%d margin=%d roll=%d follow=%d\n",
							  gameLocal.time, attacker->GetName( ), defender->GetName( ), power, margin, roll,
							  int( follow ) );
		}
		reaction.broken			= true;
		outgoing.blocksOutgoing = !follow;
		outgoing.carriesThrough = follow;
		reaction.attackerRecoil =
			!follow && outgoing.attacker < 0 &&
					jkxSaberMoveController::Phase( swing.move ) == jkxSaberMoveController::PHASE_STRIKE
				? SaberBounceForAttack( saberMoveData[ swing.move ].startQuad )
				: LS_NONE;
		return;
	}
	if ( outgoing.attacker >= 0 ||
		 !AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guard.move, academy ) ) {
		return;
	}
	const int rank = academy ? defender->spawnArgs.GetInt( "saber_offense" ) : guard.style;
	const int roll = power < 3 && ( academy || guard.style != 5 ) && pass.guardPowerSP <= 2 && defense > 2
						 ? jk2::RandomInteger( gameLocal.random, rank + 1 )
						 : 0;
	if ( CanKnockAwaySP( academy, guard.style, power, pass.guardPowerSP, defense, roll ) ) {
		const saberMoveName_t knockaway = static_cast<saberMoveName_t>( LS_K1_T_ + reaction.move - LS_PARRY_UP );
		const saberMoveName_t recoil = static_cast<saberMoveName_t>( LS_V1_BR + saberMoveData[ swing.move ].startQuad );
		// Each participant independently checks PM_HasAnimation. A missing
		// recoil must not prevent the defender from making the knockaway.
		reaction.move			= knockaway;
		reaction.attackerRecoil = recoil;
		return;
	}
	idVec3		direction;
	const float dot = power < 3 ? DeflectionDot( swing, guard, pass.guard, direction ) : 0.0f;
	if ( dot <= -0.25f || dot >= 0.25f ) {
		const float	 yaw	= attacker->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( attacker )->viewAngles.yaw
																 : attacker->viewAxis[ 0 ].ToYaw( );
		const idMat3 facing = idAngles( 0.0f, yaw, 0.0f ).ToMat3( );
		const float	 right	= direction * -facing[ 1 ];
		reaction.attackerRecoil = DeflectionMove( right, direction.z );
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "DUEL_GLANCE t=%d actor=%s dot=%.6f right=%.6f up=%.6f move=%d\n", gameLocal.time,
							  attacker->GetName( ), dot, right, direction.z, int( reaction.attackerRecoil ) );
		}
		return;
	}
	bool follow = StrongGuardBreakSP( academy, power, pass.guardPowerSP );
	// Against an equally strong Academy guard the break still needs a roll.
	// A strong hit always carries through once it breaks the parry.
	if ( !follow && power > 2 ) {
		if ( GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ), swing.posePower - defense + 1 ) <= 0 ) {
			return;
		}
		follow = true;
	}
	if ( !follow && !WeakGuardBreak( dot, swing.posePower, defense, offense, follow, []( int count ) {
			 return GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ), count );
		 } ) ) {
		if ( power < 3 ) {
			reaction.attackerRecoil = swing.controller->Bounce( );
		}
		return;
	}
	reaction.broken			= true;
	outgoing.blocksOutgoing = !follow;
	outgoing.carriesThrough = follow;
	reaction.attackerRecoil = follow ? LS_NONE : swing.controller->Bounce( );
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "DUEL_GUARD_BREAK t=%d attacker=%s defender=%s power=%d defense=%d dot=%.3f follow=%d\n",
						  gameLocal.time, attacker->GetName( ), defender->GetName( ), power, defense, dot,
						  int( follow ) );
	}
}
