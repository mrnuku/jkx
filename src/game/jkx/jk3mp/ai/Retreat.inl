// Copyright (C) 2026 JKX
// NPC_ST_InvestigateEvent searches around the stimulus only when the
// standing bounds cannot expand there. NPC_SetMoveGoal alone does not
// claim the point as a squad reservation.
idEntity *jkxNPC::InvestigationPointJK3MP( const idVec3 &suspicion ) {
	idEntity *best	  = NULL;
	float	  closest = Square( 512.0f );
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( point->GetInstance( ) != GetInstance( ) || !point->spawnArgs.GetBool( "combat_point" ) ) {
			continue;
		}
		// NPC_CollectCombatPoints skips marked investigation points when
		// CP_INVESTIGATE is requested, despite the opposite source comment.
		if ( point->spawnArgs.GetInt( "spawnflags" ) & ( 4 | 8 ) ) {
			continue;
		}
		const float distance = ( point->GetPhysics( )->GetOrigin( ) - suspicion ).LengthSqr( );
		idVec3		destination;
		int			area;
		int			cost;
		if ( distance < closest && RouteToFreePoint( *point, destination, area, cost ) ) {
			closest = distance;
			best	= point;
		}
	}
	return best;
}

bool jkxNPC::StartFleeJK3MP( idEntity *enemyActor, const idVec3 &danger, int minTime, int maxTime, bool great ) {
	if ( aifl.scripted || AdvanceFightOrder( ) || CinematicOrder( ) ) {
		return false;
	}
	if ( ActivateBehaviorSlot( "fleescript" ) ) {
		return true;
	}
	if ( enemyActor && enemyActor != this && enemyActor->GetInstance( ) == GetInstance( ) &&
		 enemyActor != GetEnemy( ) ) {
		SetEnemy( enemyActor );
	}
	const bool			unarmed = jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE;
	const jk2::squad_t *group	= jkx::CurrentSquadJK3MP( *this );
	const bool			alone	= !group || group->members.Num( ) <= 1;
	if ( MoveToRetreatPoint( false, &danger, great || unarmed || ( alone && health <= 10 ) ) ) {
		spawnArgs.Set( "behavior", "bs_hunt_and_kill" );
		spawnArgs.Delete( "tempBehavior" );
		spawnArgs.Delete( "fleeUnarmed" );
	} else if ( unarmed ) {
		ReleaseCombatPoint( );
		spawnArgs.SetBool( "fleeUnarmed", true );
		spawnArgs.SetVector( "fleeDanger", danger );
	} else {
		// An armed trooper without a routed combat point stands its ground.
		return false;
	}
	spawnArgs.SetInt( "attackDelay", gameLocal.time + DecisionDelay( 500, 2500 ) );
	jkx::OrderJK3MP( *this, jk2::squadState_t::RETREAT );
	spawnArgs.SetInt( "flee", gameLocal.time + DecisionDelay( minTime, maxTime ) );
	spawnArgs.SetInt( "panic", gameLocal.time + DecisionDelay( 1000, 4000 ) );
	if ( idStr::Icmp( spawnArgs.GetString( "npc_class" ), "protocol" ) ) {
		spawnArgs.SetInt( "duck", gameLocal.time );
	}
	return true;
}

bool jkxNPC::UpdateRetreatJK3MP( ) {
	const int now = gameLocal.time;
	const bool	 armed		 = jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE;
	const bool	 interrupted = armed || aifl.scripted || WaitingForOrder( ) || ForcedMarch( );
	const idVec3 danger		 = spawnArgs.GetVector( "fleeDanger" );
	if ( interrupted || jkx::TimerDone( spawnArgs, "flee", now ) ) {
		spawnArgs.Delete( "fleeUnarmed" );
		spawnArgs.Delete( "fleeDanger" );
		jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
		// BSFlee clears its temporary override at expiry, but still finishes
		// this command. A new StartFlee decision belongs to the next tick.
		if ( interrupted ) {
			return false;
		}
	}
	const int  next = jkx::FleeNeighborJK3MP( *this, danger );
	idVec3	   position;
	const bool reverse = !jkx::SearchPositionJK3MP( *this, next, position );
	bool	   moved   = false;
	if ( !reverse ) {
		const bool following = move.moveCommand == MOVE_TO_POSITION && move.moveDest.Compare( position, 0.01f );
		moved = following
					? move.fl.moving && !move.fl.blocked
					: jkx::SquadRouteJK3MP( *this, position, NULL ) &&
						  StartMove( MOVE_TO_POSITION, position, PointReachableAreaNum( position ), NULL, NULL, 0 );
		if ( moved ) {
			move.fl.running = true;
			return true;
		}
	}
	// NPC_CheckSurrender has no live affirmative branches. NPC_BSFlee
	// alone reaches NPC_Surrender when this unarmed actor cannot escape.
	StopMove( MOVE_STATUS_DONE );
	const bool prone = spawnArgs.GetInt( "forceHandExtend" ) == handKnockdownJK3MP ||
					   jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), now );
	if ( jkx::SurrenderJK3MP( armed, moved, reverse, spawnArgs.GetInt( "weaponUntil" ) > now, prone ) ) {
		if ( jkx::SurrenderCueJK3MP( spawnArgs.GetInt( "surrenderTime" ), now ) ) {
			spawnArgs.Delete( "blockedSpeechDebounceTime" );
			AddVoiceEventJK3MP( "snd_pushed", DecisionDelay( 1, 3 ), 3000 );
		}
		spawnArgs.SetInt( "surrenderTime", now + 1000 );
	}
	return true;
}
