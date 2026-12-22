void jkxJedi::SaberDroidJK3( ) {
	const int now = gameLocal.time;
	if ( !saberMoves.Committed( ) && saberMoves.Current( ) != jkx::LS_READY ) {
		saberMoves.Reset( );
		saberAnimLevel = 2;
		tactic		   = READY;
	}
	if ( GetEnemy( ) && GetEnemy( )->health <= 0 ) {
		ClearEnemy( false );
	}
	if ( !GetEnemy( ) ) {
		if ( spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
			idEntity *target = NearestVisibleEnemy( true );
			if ( target && SetEnemy( static_cast<idActor *>( target ) ) ) {
				return;
			}
			const jkx::alertEvent_t *alert =
				spawnArgs.GetBool( "ignore_alerts" ) ? NULL : jkx::CheckAlertEvents( *this );
			if ( alert && alert->level >= jkx::alertLevel_t::DISCOVERED ) {
				idEntityPtr<idEntity> source;
				source.SetSpawnId( alert->ownerSpawnId );
				idEntity *hostile = HostileEnemy( source.GetEntity( ), true );
				if ( hostile && SetEnemy( static_cast<idActor *>( hostile ) ) ) {
					spawnArgs.SetInt( "attackDelay", now + 500 + JediRandomInt( 2001 ) );
					return;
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
				TurnToward( spawnArgs.GetVector( "investigateGoal" ) );
				return;
			}
		}
		UpdatePatrolOrder( );
		if ( !move.fl.moving && !saberMoves.Committed( ) && spawnArgs.GetBool( "saber_active" ) &&
			 jkx::TimerDone( spawnArgs, "attackDelay", now ) && jkx::TimerDone( spawnArgs, "inactiveDelay", now ) ) {
			spawnArgs.SetBool( "saber_active", false );
			PlayBladeSwitchSound( false, SND_CHANNEL_WEAPON );
			StartPhase( RECOVER, "BOTH_TURNOFF" );
		}
		return;
	}
	idEntity &target = *GetEnemy( );
	if ( !spawnArgs.GetBool( "saber_active" ) && !heldSaberInWater ) {
		IgniteBlade( &target, false );
		StartPhase( RECOVER, "BOTH_TURNON" );
	}
	const idVec3 delta	 = target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
	const bool	 visible = CanSee( &target, false );
	const bool	 close	 = visible && delta.LengthSqr( ) <= 4096.0f && target.IsType( idActor::Type ) &&
						   jk2::ActorInFOV( *this, *static_cast<idActor *>( &target ), viewAxis[ 0 ], 90, 45 );
	const float	 reach	 = physicsObj.GetBounds( )[ 1 ].x + target.GetPhysics( )->GetBounds( )[ 1 ].x + 32.0f;
	const bool ready = jkx::TimerDone( spawnArgs, "taunting", now ) && now >= phaseEnd && now >= GetPainDebounceTime( );
	if ( ready && ( !close || delta.LengthSqr( ) >= reach * reach ) &&
		 ( !saberMoves.Committed( ) || spawnArgs.GetInt( "droidSwing" ) == 3 ) &&
		 !spawnArgs.GetBool( "no_enemy_chase" ) ) {
		if ( MoveToEnemy( ) ) {
			spawnArgs.SetInt( "attackDelay", Max( now, saberMoves.EndTime( ) ) );
		}
	} else {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( visible ) {
		FaceDuelOpponent( target );
	}
	if ( ready && close && !saberMoves.Committed( ) && !heldSaberInWater && !spawnArgs.GetBool( "no_ranged_fire" ) &&
		 !spawnArgs.GetBool( "fire_weapon" ) && jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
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
	spawnArgs.SetInt( "inactiveDelay", now + 2000 + JediRandomInt( 2001 ) );
}
