// Copyright (C) 2026 JKX
#include "Mechanical.h"

void jkxJedi::SaberDroidPatrolJK3( ) {
	const int now = gameLocal.time;
	if ( spawnArgs.GetInt( "mind_trick_until" ) < now ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckPlayerTeamStealth( ) ) {
			return;
		}
		// Looking for opponents and listening for alerts are independent script flags.
		if ( !spawnArgs.GetBool( "ignore_alerts" ) ) {
			const jkx::alertEvent_t *alert = jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::SUSPICIOUS );
			if ( alert && alert->level >= jkx::alertLevel_t::DISCOVERED ) {
				idEntityPtr<idEntity> source;
				source.SetSpawnId( alert->ownerSpawnId );
				idEntity *hostile = HostileEnemy( source.GetEntity( ), true );
				if ( hostile && SetEnemy( static_cast<idActor *>( hostile ) ) ) {
					spawnArgs.SetInt( "attackDelay", now + 500 + JediRandomInt( 2001 ) );
				}
			} else if ( alert && alert->level >= jkx::alertLevel_t::SUSPICIOUS ) {
				spawnArgs.SetVector( "investigateGoal", alert->position );
				int duration = 500 + JediRandomInt( 501 );
				if ( alert->level == jkx::alertLevel_t::SUSPICIOUS ) {
					duration += 500 + JediRandomInt( 2001 );
				}
				spawnArgs.SetInt( "investigateDebounceTime", now + duration );
			}
			if ( !jkx::TimerDone( spawnArgs, "investigateDebounceTime", now ) ) {
				TurnToward( physicsObj.GetOrigin( ) +
							( spawnArgs.GetVector( "investigateGoal" ) - GetEyePosition( ) ) );
				return;
			}
		}
	}
	// The native move already owns the patrol goal. UpdatePatrolOrder would
	// run a second, unrestricted acquisition pass on the same tick.
	if ( move.fl.moving ) {
		move.fl.idealRunning = false;
	} else if ( !saberMoves.Committed( ) && spawnArgs.GetBool( "saber_active" ) &&
				jkx::TimerDone( spawnArgs, "attackDelay", now ) && jkx::TimerDone( spawnArgs, "inactiveDelay", now ) ) {
		spawnArgs.SetBool( "saber_active", false );
		PlayBladeSwitchSound( false, SND_CHANNEL_WEAPON );
		StartPhase( RECOVER, "BOTH_TURNOFF" );
	}
}

void jkxJedi::SaberDroidAttackJK3( ) {
	const int now = gameLocal.time;
	if ( now < GetPainDebounceTime( ) ) {
		return;
	}
	if ( !CheckEnemySP( ) || !GetEnemy( ) ) {
		if ( GetEnemy( ) ) {
			ClearEnemy( false );
		}
		SaberDroidPatrolJK3( );
		return;
	}
	idEntity	  &target	 = *GetEnemy( );
	const idVec3   delta	 = target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	const bool	   visible	 = CanSee( &target, false );
	const idAngles direction = delta.ToAngles( );
	const idAngles facing	 = viewAxis.ToAngles( );
	const bool	   close =
		visible && jkx::SaberDroidInRange( delta.LengthSqr( ), idMath::AngleDelta( facing.yaw, direction.yaw ),
										   idMath::AngleDelta( facing.pitch, direction.pitch ) );
	if ( visible ) {
		enemy.lastVisibleTime = now;
		if ( close ) {
			enemy.lastKnownPosition = target.GetPhysics( )->GetOrigin( );
		}
	}
	const float reach	= physicsObj.GetBounds( )[ 1 ].x + target.GetPhysics( )->GetBounds( )[ 1 ].x + 32.0f;
	const bool	ready	= jkx::TimerDone( spawnArgs, "taunting", now ) && now >= phaseEnd;
	const bool	advance = jkx::SaberDroidAdvance( close, delta.LengthSqr( ), reach, saberMoves.Committed( ),
												  spawnArgs.GetInt( "droidSwing", "-1" ) );
	if ( ready && advance && !spawnArgs.GetBool( "no_enemy_chase" ) ) {
		// SaberDroid_Move keeps a live goal, falling back to the enemy only
		// when there is none. Chasing shortens the post-attack cooldown.
		if ( ( move.fl.moving && move.goalEntity && move.goalEntity.GetEntity( ) != &target ) || MoveToEnemy( ) ) {
			move.range = 30.0f;
			spawnArgs.SetInt( "attackDelay", Max( now, saberMoves.EndTime( ) ) );
			if ( !visible ) {
				TurnToward( move.seekPos );
			}
		}
	} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( visible ) {
		FaceDuelOpponent( target );
	}
	if ( ready && close && !saberMoves.Committed( ) && !heldSaberInWater && !spawnArgs.GetBool( "no_ranged_fire" ) &&
		 !spawnArgs.GetBool( "force_fire" ) && jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		const int				   swing	 = JediRandomInt( 4 );
		const jkx::saberMoveName_t attacks[] = { jkx::LS_A_TR2BL, jkx::LS_A_BL2TR, jkx::LS_A_L2R, jkx::LS_A_L2R };
		const int				   styles[]	 = { 2, 1, 1, 3 };
		saberAnimLevel						 = styles[ swing ];
		if ( StartPhase( READY, saberMoves.Clip( attacks[ swing ], saberAnimLevel ), false, false,
						 attacks[ swing ] ) ) {
			spawnArgs.SetInt( "droidSwing", swing );
			animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 0 );
			int delay = JediRandomInt( 1001 );
			if ( Rank( ) <= jk2::RANK_CREWMAN ) {
				delay += JediRandomInt( ( 3 - idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ) * 2 + 1 ) * 500;
			}
			spawnArgs.SetInt( "attackDelay", saberMoves.EndTime( ) + delay );
		}
	}
}

void jkxJedi::SaberDroidJK3( ) {
	if ( !GetEnemy( ) ) {
		SaberDroidPatrolJK3( );
	} else {
		if ( !spawnArgs.GetBool( "saber_active" ) && !heldSaberInWater ) {
			IgniteBlade( GetEnemy( ), false );
			const char *pose = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
			if ( !idStr::Icmp( pose, "BOTH_TURNOFF" ) || !idStr::Icmp( pose, "BOTH_STAND1" ) ||
				 !idStr::Icmp( pose, "idle" ) ) {
				StartPhase( RECOVER, "BOTH_TURNON" );
			}
		}
		SaberDroidAttackJK3( );
		spawnArgs.SetInt( "inactiveDelay", gameLocal.time + 2000 + JediRandomInt( 2001 ) );
	}
	if ( !saberMoves.Committed( ) ) {
		if ( saberMoves.Current( ) != jkx::LS_READY ) {
			saberMoves.Reset( );
			tactic = READY;
		}
		saberAnimLevel = 2;
		spawnArgs.Delete( "droidSwing" );
	}
}
