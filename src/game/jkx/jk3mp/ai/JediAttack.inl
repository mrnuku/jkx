// Copyright (C) 2026 JKX
#include "../../mp/SaberInput.h"
#include "../../jk3/weapon/SaberEquipment.h"

static float JediLockRollJK3MP( ) {
	return gameLocal.random.RandomFloat( );
}

bool jkxNPC::JediLockAttackJK3MP( int remaining ) {
	const int now = gameLocal.time;
	if ( now < nextSenseJK3MP ) {
		return false;
	}
	const int			  skill = g_npcspskill.GetInteger( );
	const jk2::jediRank_t rank	= static_cast<jk2::jediRank_t>( spawnArgs.GetInt( "rank" ) );
	nextSenseJK3MP				= now + jkx::BehaviorIntervalJK3MP( jkx::specialistMP_t::Jedi, skill, rank );
	const bool boss = jkx::ForceClass( *this, "desann" ) || !idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" );
	// NPC_AI_Jedi.c rolls attack even on consecutive decisions. ClientThink
	// counts only a rising edge. Interim NPC frames release the command.
	const jk2::lockInput_t input =
		jk2::JediLockInput( remaining, spawnArgs.GetInt( "force_push_level" ), false, rank, skill, boss,
							jkx::ForceClass( *this, "tavion" ), JediRandomJK3MP, JediLockRollJK3MP );
	if ( input == jk2::lockInput_t::PUSH ) {
		JediPowerStartJK3MP( "push" );
	}
	return input == jk2::lockInput_t::ATTACK;
}

void jkxNPC::JediEquipmentStyleJK3MP( ) {
	const idDict *primary = ArenaHiltDefinition( spawnArgs, 0 );
	if ( !primary || !*primary->GetString( "hilt" ) ) {
		return;
	}
	const idDict *secondary = ArenaHiltDefinition( spawnArgs, 1 );
	const bool	  dual		= secondary && *secondary->GetString( "hilt" );
	const bool	  staff		= jkx::HiltStyleJK3( primary->GetString( "saberStyle" ) ) == 7;
	const int	  single	= jkx::HiltStyleJK3( primary->GetString( "singleBladeStyle" ) );
	const int	  current	= spawnArgs.GetInt( "saberAnimLevel" );
	const int	  style =
		jkx::JediEquipmentStyleJK3MP( current, dual, staff, single, spawnArgs.GetInt( "saberHolstered" ) );
	if ( current != style ) {
		spawnArgs.SetInt( "saberAnimLevel", style );
	}
}

void jkxNPC::JediAdjustStyleJK3MP( int requested ) {
	const bool			  hostile = jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy;
	const jk2::jediRank_t rank	  = static_cast<jk2::jediRank_t>( spawnArgs.GetInt( "rank" ) );
	// Named boss styles precede the fixed enemy ranks and offense cap.
	const int style = jkx::ForceClass( *this, "tavion" ) ? 5
					  : jkx::ForceClass( *this, "desann" )
						  ? 4
						  : jk2::JediSaberStyle( hostile, rank, requested, spawnArgs.GetInt( "saber_offense" ) );
	spawnArgs.SetInt( "saberAnimLevel", style );
}

bool jkxNPC::JediAttackDecideJK3MP( idEntity &target, int reach ) {
	const int now = gameLocal.time;
	if ( jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER &&
		 target.spawnArgs.GetInt( "saberLockTime" ) > now && spawnArgs.GetInt( "saberLockTime" ) < now ) {
		return false;
	}
	const int  rank	  = spawnArgs.GetInt( "rank" );
	const bool tavion = jkx::ForceClass( *this, "tavion" );
	const bool reborn = jkx::ForceClass( *this, "reborn" );
	const bool boss	  = jkx::ForceClass( *this, "desann" ) || jkx::ForceClass( *this, "luke" ) ||
						!idStr::Icmp( spawnArgs.GetString( "npc_type" ), "Yoda" );
	const bool press =
		spawnArgs.GetInt( "lock_won_enemy" ) == gameLocal.GetSpawnId( &target ) &&
		JediRandomJK3MP( 31 ) < jk2::JediLockPressChance( rank, boss, tavion, reborn && rank == jk2::RANK_LT_JG );
	jkx::saberMoveName_t pose = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) );
	if ( !jkx::SaberInBrokenParry( pose ) && JediParryingJK3MP( ) ) {
		pose = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberBlocked" ) );
	}
	pose			   = jkx::JediCounterPoseJK3MP( pose, jediParriedJK3MP, jkx::SaberInBrokenParry( pose ) );
	const bool counter = jkx::JediCounterClassJK3MP( tavion, reborn, jkx::ForceClass( *this, "jedi" ), rank ) &&
						 jkx::JediGuardCounterJK3MP( pose );
	const jk2::jediAttack_t request =
		jk2::JediAttackRequest( false, press, counter, reach < 64, !jkx::TimerDone( spawnArgs, "parryTime", now ),
								spawnArgs.GetBool( "dontFire" ) );
	if ( request == jk2::jediAttack_t::HOLD ) {
		return false;
	}
	if ( request != jk2::jediAttack_t::CUT ) {
		if ( press ) {
			spawnArgs.Delete( "lock_won_enemy" );
			spawnArgs.SetInt( "noRetreat", now + 500 + JediRandomJK3MP( 1501 ) );
		} else {
			JediAdjustStyleJK3MP( 1 );
			jediCounterJK3MP = pose;
		}
		spawnArgs.Delete( "weaponUntil" );
		spawnArgs.Delete( "shotTime" );
		spawnArgs.Delete( "attackDebounceTime" );
		spawnArgs.Delete( "saberBlocked" );
	}
	if ( jkx::JediRequestCutJK3MP( request, jediAttackJK3MP, jediAltAttackJK3MP ) ) {
		// ShootThink sets both clocks to now for WP_SABER. Weapon time
		// limits actual swings independently of these input requests.
		if ( now < spawnArgs.GetInt( "shotTime" ) ) {
			return false;
		}
		jediAttackJK3MP = true;
		spawnArgs.SetInt( "shotTime", now );
		spawnArgs.SetInt( "attackDebounceTime", now );
	}
	if ( !jediAttackJK3MP ) {
		return false;
	}
	if ( jk2::JediAttackStrafe( JediRandomJK3MP, request, jediRightJK3MP != 0 ) ) {
		// The shipped strafe test subtracts currentAngles, not the origin.
		const idVec3 offset = jkx::ArenaSenseOrigin( target ) - idVec3( 0, move.current_yaw, 0 );
		jediRightJK3MP		= ( offset * -viewAxis[ 1 ] ) > 0 ? -127 : 127;
	}
	return true;
}

void jkxNPC::JediBattleTauntJK3MP( idEntity &target ) {
	const int			   now		= gameLocal.time;
	const jkx::npcTeamMP_t side		= jkx::ArenaNPCSide( *this );
	const idStr			   key		= va( "jediSpeechDebounceTime%d_%d", GetInstance( ), int( side ) );
	const bool			   training = side == jkx::npcTeamMP_t::Player && jkx::ForceClass( target, "jedi" );
	const bool trainer = jkx::ForceClass( *this, "jedi" ) && spawnArgs.GetInt( "rank" ) == jk2::RANK_COMMANDER;
	const int  event   = jkx::JediTauntEvent( JediRandomJK3MP, now, spawnArgs.GetInt( "chatter" ),
											  spawnArgs.GetInt( "blockedSpeechDebounceTime" ),
											  gameLocal.world->spawnArgs.GetInt( key ), training, trainer );
	if ( event ) {
		AddVoiceEventJK3MP( "snd_taunt", event, 3000 );
		gameLocal.world->spawnArgs.SetInt( key, now + 6000 );
		spawnArgs.SetInt( "blockedSpeechDebounceTime", now + 6000 );
		spawnArgs.SetInt( "chatter", now + 5000 + JediRandomJK3MP( 5001 ) );
	}
}

void jkxNPC::JediCombatIdleJK3MP( idEntity &target, int reach ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetBool( "force_rage" ) || spawnArgs.GetInt( "forceRageRecoveryTime" ) > now ) {
		return;
	}
	const jk2::jediIdle_t choice = jk2::JediCombatIdle(
		JediRandomJK3MP, reach, spawnArgs.GetInt( "aggression", "3" ), jkx::ForceClass( *this, "shadowtrooper" ),
		jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Player, spawnArgs.GetBool( "saber_active" ),
		jkx::TimerDone( spawnArgs, "chatter", now ) && !spawnArgs.GetInt( "forceHandExtend" ),
		!jkx::TimerDone( spawnArgs, "parryTime", now ), jkx::JediFlyingBladeJK3MP( spawnArgs ) );
	if ( choice == jk2::jediIdle_t::NONE ) {
		return;
	}
	if ( choice != jk2::jediIdle_t::VOICE ) {
		SaberActiveJK3MP( true, false );
		spawnArgs.SetInt( "aggression", 3 );
	}
	if ( choice == jk2::jediIdle_t::LOWER_AND_GESTURE ) {
		spawnArgs.SetInt( "forceHandExtend", jkx::handExtendJediTauntJK3MP );
		spawnArgs.SetInt( "forceHandExtendTime", now + 5000 );
		spawnArgs.SetInt( "chatter", now + 5000 + JediRandomJK3MP( 5001 ) );
		spawnArgs.SetInt( "taunting", now + 5500 );
		const int clip = animator.GetAnim( "BOTH_GESTURE1" );
		if ( clip ) {
			animator.PlayAnim( ANIMCHANNEL_TORSO, clip, now, 0 );
		}
	} else {
		JediBattleTauntJK3MP( target );
		if ( choice == jk2::jediIdle_t::LOWER_AND_VOICE ) {
			spawnArgs.SetInt( "taunting", now + 5000 + JediRandomJK3MP( 5001 ) );
		}
	}
}

void jkxNPC::JediFinishAttackJK3MP( ) {
	const int now = gameLocal.time;
	// Jedi_Attack clears steering in the air before the movement
	// command selects the saber cut. Duck takes priority over jump.
	if ( !physicsObj.OnGround( ) || !spawnArgs.GetBool( "chaseEnemies", "1" ) ||
		 ( spawnArgs.GetBool( "force_heal" ) && spawnArgs.GetInt( "force_heal_level" ) < 2 ) ) {
		jediForwardJK3MP = 0;
		jediRightJK3MP	 = 0;
	}
	if ( !jkx::TimerDone( spawnArgs, "duck", now ) ) {
		jediUpJK3MP = -127;
	}
	const jkx::saberMoveName_t pose = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) );
	if ( jkx::SaberInBrokenParry( pose ) ) {
		jediAttackJK3MP = false;
	}
	if ( spawnArgs.GetBool( "dontFire" ) ||
		 ( spawnArgs.GetBool( "saberInWater" ) && !jkx::JediFlyingBladeJK3MP( spawnArgs ) ) ||
		 ( spawnArgs.GetBool( "force_heal" ) && spawnArgs.GetInt( "force_heal_level" ) < 3 ) ) {
		jediAttackJK3MP	   = false;
		jediAltAttackJK3MP = false;
	}
	// The controller advances after idAI::Think. On the exact frame a
	// windup ends, let it commit the strike before accepting another cut.
	const bool busy =
		spawnArgs.GetInt( "weaponUntil" ) > now ||
		( arenaSaberMoves.get( ) && ( arenaSaberMoves->Phase( ) == jkxSaberMoveController::PHASE_START ||
									  arenaSaberMoves->Phase( ) == jkxSaberMoveController::PHASE_TRANSITION ) );
	if ( busy || jediAttackJK3MP || jediAltAttackJK3MP ) {
		spawnArgs.SetInt( "saberLevelDebounce", now + 1000 + JediRandomJK3MP( 4001 ) );
	} else if ( jkx::TimerDone( spawnArgs, "saberLevelDebounce", now ) && !JediRandomJK3MP( 11 ) ) {
		JediAdjustStyleJK3MP( 1 + JediRandomJK3MP( 3 ) );
		spawnArgs.SetInt( "saberLevelDebounce", now + 3000 + JediRandomJK3MP( 7001 ) );
	}
	JediEquipmentStyleJK3MP( );
	if ( !jediAttackJK3MP ) {
		return;
	}
	const int style = spawnArgs.GetInt( "saberAnimLevel" );
	if ( jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy &&
		 jk2::JediAttackVoice( JediRandomJK3MP, style, health, spawnArgs.GetInt( "max_health" ) ) ) {
		AddVoiceEventJK3MP( "snd_combat", 1 + JediRandomJK3MP( 3 ), 1000 );
	}
	SaberActiveJK3MP( true, true );
}

// ClientThink receives both saber buttons after the AI has finished
// choosing its force action, facing and movement for this command.
void jkxNPC::JediWeaponCommandJK3MP( ) {
	const int now = gameLocal.time;
	if ( ( !jediAttackJK3MP && !jediAltAttackJK3MP ) || spawnArgs.GetInt( "weaponUntil" ) > now ||
		 arenaSaberMoves->Phase( ) == jkxSaberMoveController::PHASE_START ||
		 arenaSaberMoves->Phase( ) == jkxSaberMoveController::PHASE_TRANSITION ||
		 spawnArgs.GetInt( "forceHandExtend" ) || spawnArgs.GetInt( "saberLockTime" ) >= now ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_SABER || !GetEnemy( ) || GetEnemy( )->health <= 0 ||
		 jkx::ProtectedTargetJK3MP( *this, *GetEnemy( ) ) ) {
		return;
	}
	if ( jediAltAttackJK3MP && JediThrowJK3MP( *GetEnemy( ) ) ) {
		return;
	}
	const jkx::saberMoveName_t pose = static_cast<jkx::saberMoveName_t>( spawnArgs.GetInt( "saberMove" ) );
	if ( !jediAttackJK3MP || !spawnArgs.GetBool( "saber_active" ) || jkx::SaberInBrokenParry( pose ) ) {
		return;
	}
	const int				   style   = spawnArgs.GetInt( "saberAnimLevel" );
	jkx::saberMoveName_t	   attack  = jkx::LS_NONE;
	const jkx::saberMoveName_t current = jediCounterJK3MP != jkx::LS_NONE ? jediCounterJK3MP : pose;
	if ( current >= jkx::LS_PARRY_UP && current <= jkx::LS_REFLECT_LL ) {
		attack = jkxSaberMoveController::AttackMoveForQuad( jkx::saberMoveData[ current ].endQuad );
	}
	if ( attack == jkx::LS_NONE && jediForwardJK3MP < 0 && !jediRightJK3MP &&
		 !jkx::SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ),
										jkx::gameVariant_t::JK3MP ) ) {
		const bool behind = jkxSaberMoveController::SaberTargetMP( *this, -viewAxis[ 0 ], false, true );
		attack			  = jkx::RearSaberAttack( style, move.fl.crouching || jediUpJK3MP < 0, behind );
	}
	if ( attack == jkx::LS_NONE ) {
		// Academy uses an overhead for a neutral opener.
		const jkx::saberQuadrant_t quadrant =
			jediForwardJK3MP || jediRightJK3MP
				? jkx::SaberStrikeDirection( jediForwardJK3MP, jediRightJK3MP, jkx::SABER_R )
				: jkx::SABER_T;
		attack = jkxSaberMoveController::Start( quadrant );
	}
	ArenaSaberMoves( ).AttackNPCJK3MP( *this, attack, style );
}
