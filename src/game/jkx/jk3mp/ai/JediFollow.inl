// Copyright (C) 2026 JKX
// NPC_BSJedi_FollowLeader tries a jump before the ordinary follow
// decision. Do not let ground steering replace a jump still in progress.
void jkxNPC::JediFollowJK3MP( ) {
	const int now = gameLocal.time;
	spawnArgs.Delete( "saberBlocked" );
	if ( !GetEnemy( ) ) {
		JediErosionJK3MP( );
	}
	jkxDeadSaber *hilt = static_cast<jkxDeadSaber *>( jediDownedHilt.GetEntity( ) );
	if ( hilt && jkx::JediFollowHiltJK3MP( hilt->Velocity( ).LengthSqr( ) ) ) {
		// FollowLeader waits for a stationary hilt. Only break formation
		// to get it back immediately when there is a live opponent.
		jediAttackJK3MP = true;
		if ( GetEnemy( ) && GetEnemy( )->health > 0 ) {
			const idVec3 spot = hilt->GetPhysics( )->GetOrigin( );
			if ( !MoveTo( spot, 16 ) ) {
				jediFocusJK3MP = hilt;
				JediTryJumpJK3MP( hilt, spot );
			}
			return;
		}
	}
	idActor *guide = GetLeader( );
	if ( !guide ) {
		const char *assigned = spawnArgs.GetString( "leader" );
		if ( *assigned ) {
			idEntity *named = gameLocal.FindEntity( assigned );
			if ( named && named != this && named->IsType( idActor::Type ) && named->GetInstance( ) == GetInstance( ) ) {
				SetLeader( named );
				guide = GetLeader( );
			}
		}
	}
	if ( guide && ( guide->health <= 0 || guide->GetInstance( ) != GetInstance( ) ) ) {
		if ( move.goalEntity.GetEntity( ) == guide ) {
			StopMove( MOVE_STATUS_DONE );
		}
		SetLeader( NULL );
		guide = NULL;
	}
	idEntity *goal = move.goalEntity.GetEntity( );
	if ( goal && JediJumpingJK3MP( goal ) ) {
		return;
	}
	if ( goal && goal != this && goal->GetInstance( ) == GetInstance( ) ) {
		const idVec3 spot	 = jkx::ArenaSenseOrigin( *goal );
		idEntity	*blocker = NULL;
		if ( !jkx::ClearPathToGoalJK3MP( *this, goal->GetPhysics( )->GetOrigin( ), goal, blocker ) &&
			 JediSightJK3MP( *this, *goal ) ) {
			jediFocusJK3MP = goal;
			if ( JediFacingJumpJK3MP( *goal, spot ) && JediTryJumpJK3MP( goal, spot ) ) {
				return;
			}
		}
		if ( jk2::JediRetryFollowJump( move.fl.blocked, jediBlockedGoalJK3MP.GetEntity( ) == goal,
									   jediBlockedDestJK3MP.z - jkx::OutcastActorOrigin( *this ).z ) ) {
			spawnArgs.SetInt( "jumpChaseDebounce", now - 1 );
			if ( JediTryJumpJK3MP( NULL, jediBlockedDestJK3MP ) ) {
				jediFocusJK3MP = goal;
				return;
			}
		}
	}

	FollowLeaderJK3MP( guide, true );
}

void jkxNPC::GuardLeaderJK3MP( ) {
	if ( !GetEnemy( ) && jkx::GuardScan( gameLocal.random.RandomFloat( ) ) ) {
		const jkx::npcTeamMP_t	 side	= jkx::ArenaNPCSide( *this, true );
		const jkx::guardSearch_t search = jkx::GuardSearch(
			side == jkx::npcTeamMP_t::Free, side == jkx::npcTeamMP_t::Neutral, side == jkx::npcTeamMP_t::Player );
		if ( search != jkx::guardSearch_t::None ) {
			if ( idEntity *opponent = PickEnemyJK3MP( search == jkx::guardSearch_t::PlayerFirst ) ) {
				SetEnemy( opponent );
			}
		}
	}
	// NPC_BSStandGuard clears the temporary order on contact, including
	// an enemy supplied by pain before the guard had a chance to scan.
	if ( GetEnemy( ) ) {
		spawnArgs.Delete( "temporaryStandGuard" );
		if ( !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_stand_guard" ) ) {
			spawnArgs.Set( "behavior", "bs_stand_and_shoot" );
		}
	}
}

void jkxNPC::FollowLeaderJK3MP( idActor *guide, bool jedi ) {
	const int now = gameLocal.time;
	if ( guide && ( guide->health <= 0 || guide->GetInstance( ) != GetInstance( ) ) ) {
		if ( move.goalEntity.GetEntity( ) == guide ) {
			StopMove( MOVE_STATUS_DONE );
		}
		SetLeader( NULL );
		guide = NULL;
	}
	if ( !guide ) {
		spawnArgs.SetBool( "temporaryStandGuard", true );
		GuardLeaderJK3MP( );
		return;
	}
	spawnArgs.Delete( "temporaryStandGuard" );
	const bool armed	= jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE;
	idEntity *opponent = GetEnemy( );
	if ( opponent && ( opponent->health <= 0 || opponent->fl.notarget || opponent->IsHidden( ) ||
					   opponent->GetInstance( ) != GetInstance( ) ) ) {
		ClearEnemy( opponent->health <= 0 );
		if ( spawnArgs.GetInt( "enemyCheckDebounceTime" ) > now + 1000 ) {
			spawnArgs.SetInt( "enemyCheckDebounceTime", now + 1000 + JediRandomJK3MP( 1001 ) );
		}
	} else if ( !opponent ) {
		if ( spawnArgs.GetInt( "mind_trick_until" ) < now && CheckClassicEnemyJK3MP( ) ) {
			spawnArgs.SetInt( "enemyCheckDebounceTime", now + 3000 + JediRandomJK3MP( 7001 ) );
		} else if ( guide ) {
			idEntity *found = NULL;
			if ( !spawnArgs.GetBool( "ignore_alerts" ) && spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
				const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this );
				idEntityPtr<idEntity>	 owner;
				if ( event && event->level >= jkx::alertLevel_t::SUSPICIOUS ) {
					spawnArgs.SetInt( "lastAlertID", event->id );
					if ( owner.SetSpawnId( event->ownerSpawnId ) && owner && owner->IsType( idActor::Type ) &&
						 owner->health > 0 &&
						 jkx::ArenaNPCSide( *owner.GetEntity( ) ) == jkx::ArenaNPCSide( *this, true ) &&
						 ValidEnemyJK3MP( *owner.GetEntity( ), false ) ) {
						found = owner.GetEntity( );
					}
				}
			}
			const bool alert = found != NULL;
			if ( !found && guide->IsType( idAI::Type ) ) {
				found = static_cast<idAI *>( guide )->GetEnemy( );
			}
			if ( found && found != this && found->IsType( idActor::Type ) && found->health > 0 &&
				 jkx::ArenaNPCSide( *found ) == jkx::ArenaNPCSide( *this, true ) && ValidEnemyJK3MP( *found, false ) &&
				 SetEnemy( found ) ) {
				spawnArgs.SetInt( "enemyCheckDebounceTime", now + 3000 + JediRandomJK3MP( 7001 ) );
				spawnArgs.SetInt( "enemyLastSeenTime", now );
				if ( alert ) {
					spawnArgs.SetInt( "attackDelay", now + 500 + JediRandomJK3MP( 501 ) );
				}
			}
		}
	} else if ( armed && spawnArgs.GetInt( "enemyCheckDebounceTime" ) < now &&
				( spawnArgs.GetInt( "mind_trick_until" ) < now || spawnArgs.GetInt( "tempBehavior" ) != 2 ) ) {
		CheckClassicEnemyJK3MP( );
	}
	if ( armed && GetEnemy( ) ) {
		if ( jedi && spawnArgs.GetInt( "tempBehavior" ) != 2 ) {
			// A saber user breaks formation on the next decision. Explicit
			// temporary follow is the exception.
			if ( !opponent ) {
				if ( move.goalEntity.GetEntity( ) == guide ) {
					StopMove( MOVE_STATUS_DONE );
				}
			} else {
				JediPursueJK3MP( *GetEnemy( ) );
				JediFinishAttackJK3MP( );
				if ( GetEnemy( ) ) {
					JediMatchSpeedJK3MP( *GetEnemy( ) );
				}
			}
			return;
		}
		if ( GetEnemy( )->IsType( idActor::Type ) ) {
			FollowerFireJK3MP( *static_cast<idActor *>( GetEnemy( ) ) );
		}
	} else {
		TurnToward( jk2::ActorHeadSpot( *guide ) );
	}
	if ( FollowLeaderBlocked( ) ) {
		return;
	}
	const float	 follow = spawnArgs.GetFloat( "follow_distance" ) > 0 ? spawnArgs.GetFloat( "follow_distance" ) : 96.0f;
	const idVec3 delta	= jkx::ArenaSenseOrigin( *guide ) - jkx::OutcastActorOrigin( *this );
	const float	 distance			 = delta.Length( );
	const bool	 visible			 = SharesPVS( *guide ) && JediSightJK3MP( *this, *guide );
	const jkx::jediFollowStep_t step = jkx::JediFollowStepJK3MP( follow, delta.ToVec2( ).Length( ), distance, visible );
	if ( step == jkx::jediFollowStep_t::Walk || step == jkx::jediFollowStep_t::Run ) {
		MoveToEntity( guide, follow * 0.5f );
		move.fl.idealRunning = step == jkx::jediFollowStep_t::Run;
	} else if ( step == jkx::jediFollowStep_t::Back ) {
		MoveToEntity( guide, 0 );
		jediRetreatJK3MP = true;
	} else if ( move.goalEntity.GetEntity( ) == guide || move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
}

void jkxNPC::FollowerFireJK3MP( idActor &target ) {
	const jkx::weapon_t weapon	   = jkxWeaponFire::Equipped( *this );
	const int			now		   = gameLocal.time;
	const int			skill	   = g_npcspskill.GetInteger( );
	const float			horizontal = spawnArgs.GetFloat( "hfov", "90" );
	const float			vertical   = spawnArgs.GetFloat( "vfov", "60" );
	if ( !jk2::ActorInFOV( *this, target, viewAxis[ 0 ], horizontal, vertical ) || !JediSightJK3MP( *this, target ) ) {
		jkx::InfantryAimJK3MP( spawnArgs, -1, now, skill );
		return;
	}
	const idVec3   eyes	  = jk2::ActorHeadSpot( *this );
	const idVec3   muzzle = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, eyes, viewAxis );
	idVec3		   offsets;
	idVec3		   errors;
	const idAngles desired	= jkx::FollowerAimPoint( spawnArgs, target, muzzle, offsets, errors );
	idAngles	   aim		= viewAxis[ 0 ].ToAngles( );
	const float	   yawError = idMath::Fabs( idMath::AngleDelta(
		aim.yaw, ( jkx::ArenaSenseOrigin( target ) - jkx::OutcastActorOrigin( *this ) ).ToYaw( ) ) );
	jkx::TurnFollowerAim( aim, desired, errors );
	TurnToward( muzzle + aim.ToForward( ) * 512.0f );
	const bool clear = CanShootAt( target, muzzle );
	jkx::InfantryAimJK3MP( spawnArgs, clear ? 2 : 1, now, skill );
	if ( !clear || jkx::ProtectedTargetJK3MP( *this, target ) ||
		 !jkx::FollowFireJK3MP( yawError, horizontal, vertical ) || spawnArgs.GetBool( "dontFire" ) ||
		 now < spawnArgs.GetInt( "weaponUntil" ) || now < spawnArgs.GetInt( "shotTime" ) ||
		 !jkx::TimerDone( spawnArgs, "attackDelay", now ) ) {
		return;
	}
	if ( weapon == jkx::weapon_t::WP_SABER ) {
		jediAttackJK3MP = true;
	} else if ( jkx::InfantryWeaponJK3MP( weapon ) ) {
		const bool alternate = spawnArgs.GetBool( "alt_fire" );
		jkx::InfantryShotDelayJK3MP( spawnArgs, weapon, alternate );
		CheckAttackScript( );
		if ( health <= 0 || GetEnemy( ) != &target || target.health <= 0 ||
			 weapon != jkxWeaponFire::Equipped( *this ) ) {
			return;
		}
		ShootInfantryJK3MP( weapon, alternate, false, eyes, muzzle, muzzle + aim.ToForward( ) * 512.0f );
	}
}

void jkxNPC::AlliedPatrolJK3MP( ) {
	// ST_Attack's player-team fallback leaves the current goal intact
	// and walks. Only a strictly expired vigilance timer allows a scan.
	const int now = gameLocal.time;
	if ( jkx::PatrolDue( now, spawnArgs.GetInt( "enemyCheckDebounceTime" ) ) ) {
		spawnArgs.SetInt( "enemyCheckDebounceTime",
						  jkx::PatrolDeadline( now, spawnArgs.GetFloat( "vigilance", "0.1" ) ) );
		if ( CheckClassicEnemyJK3MP( ) ) {
			spawnArgs.Set( "behavior", "bs_hunt_and_kill" );
			return;
		}
	}
	spawnArgs.Delete( "investigateSoundDebounceTime" );
	UpdateGoalJK3MP( );
	if ( move.fl.moving && !move.fl.noWalk ) {
		move.fl.idealRunning = false;
	}
}
