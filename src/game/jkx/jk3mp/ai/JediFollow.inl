// NPC_BSJedi_FollowLeader tries a jump before the ordinary follow
// decision. Do not let ground steering replace a jump still in progress.
void jkxNPC::JediFollowJK3MP( ) {
	const int now = gameLocal.time;
	spawnArgs.Delete( "saberBlocked" );
	if ( !GetEnemy( ) ) {
		JediErosionJK3MP( );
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
	if ( !jkx::TimerDone( spawnArgs, "forceJumpChasing", now ) && !physicsObj.HasGroundContacts( ) ) {
		return;
	}
	if ( guide && move.goalEntity.GetEntity( ) == guide && physicsObj.HasGroundContacts( ) ) {
		const idVec3 spot	 = jkx::ArenaSenseOrigin( *guide );
		idEntity	*blocker = NULL;
		if ( !jkx::ClearPathToGoalJK3MP( *this, guide->GetPhysics( )->GetOrigin( ), guide, blocker ) &&
			 JediSightJK3MP( *this, *guide ) ) {
			jediFocusJK3MP		   = guide;
			const idAngles desired = ( jk2::ActorHeadSpot( *guide ) - jk2::ActorHeadSpot( *this ) ).ToAngles( );
			if ( jk2::JediFacingEnemy(
					 idMath::AngleNormalize360( desired.yaw ), idMath::AngleNormalize360( move.current_yaw ),
					 idMath::AngleNormalize360( desired.pitch ), idMath::AngleNormalize360( lookAng.pitch ) ) &&
				 JediTryJumpJK3MP( guide, spot ) ) {
				return;
			}
		}
		if ( move.fl.blocked && jediBlockedGoalJK3MP.GetEntity( ) == guide &&
			 idMath::Fabs( jediBlockedDestJK3MP.z - jkx::OutcastActorOrigin( *this ).z ) > 64 ) {
			spawnArgs.SetInt( "jumpChaseDebounce", now - 1 );
			if ( JediTryJumpJK3MP( NULL, jediBlockedDestJK3MP ) ) {
				return;
			}
		}
	}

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
					if ( owner.SetSpawnId( event->ownerSpawnId ) && owner &&
						 ValidEnemyJK3MP( *owner.GetEntity( ), false ) ) {
						found = owner.GetEntity( );
					}
				}
			}
			const bool alert = found != NULL;
			if ( !found && guide->IsType( idAI::Type ) ) {
				found = static_cast<idAI *>( guide )->GetEnemy( );
			}
			if ( found && found != this && found->IsType( idActor::Type ) && ValidEnemyJK3MP( *found, false ) &&
				 SetEnemy( found ) ) {
				spawnArgs.SetInt( "enemyCheckDebounceTime", now + 3000 + JediRandomJK3MP( 7001 ) );
				spawnArgs.SetInt( "enemyLastSeenTime", now );
				if ( alert ) {
					spawnArgs.SetInt( "attackDelay", now + 500 + JediRandomJK3MP( 501 ) );
				}
			}
		}
		if ( GetEnemy( ) ) {
			// BS_HUNT_AND_KILL takes over on the next behavior tick.
			if ( guide && move.goalEntity.GetEntity( ) == guide ) {
				StopMove( MOVE_STATUS_DONE );
			}
			return;
		}
	} else {
		if ( spawnArgs.GetInt( "enemyCheckDebounceTime" ) < now ) {
			CheckClassicEnemyJK3MP( );
		}
		if ( GetEnemy( ) && !JediRecoverHiltJK3MP( ) ) {
			JediPursueJK3MP( *GetEnemy( ) );
			JediFinishAttackJK3MP( );
			if ( GetEnemy( ) ) {
				JediMatchSpeedJK3MP( *GetEnemy( ) );
			}
		}
		return;
	}
	if ( !guide || FollowLeaderBlocked( ) ) {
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
