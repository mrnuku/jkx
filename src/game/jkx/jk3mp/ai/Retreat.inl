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
	if ( jkx::TimerDone( spawnArgs, "flee", now ) || aifl.scripted || WaitingForOrder( ) ||
		 jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) {
		spawnArgs.Delete( "fleeUnarmed" );
		spawnArgs.Delete( "fleeDanger" );
		jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
		return false;
	}
	const int next = jkx::FleeNeighborJK3MP( *this, spawnArgs.GetVector( "fleeDanger" ) );
	idVec3	  position;
	if ( jkx::SearchPositionJK3MP( *this, next, position ) &&
		 ( aas ? MoveTo( position, 0 ) : StartMove( MOVE_TO_POSITION, position, 0, NULL, NULL, 0 ) ) ) {
		return true;
	}
	// NPC_BSFlee surrenders only after an unarmed escape fails. The
	// original reuses pushed speech because there is no surrender bank.
	StopMove( MOVE_STATUS_DONE );
	if ( spawnArgs.GetInt( "weaponUntil" ) <= now && spawnArgs.GetInt( "forceHandExtendTime" ) <= now ) {
		if ( spawnArgs.GetInt( "surrenderTime" ) < now - 5000 ) {
			spawnArgs.Delete( "squadSpeech" );
			AddVoiceEventJK3MP( "snd_pushed", DecisionDelay( 1, 3 ), 3000 );
		}
		spawnArgs.SetInt( "surrenderTime", now + 1000 );
	}
	return true;
}
