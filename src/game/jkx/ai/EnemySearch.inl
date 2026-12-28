// Copyright (C) 2026 JKX
static bool ValidSearchEnemySP( jkxNPC &observer, idEntity *target, bool academy ) {
	if ( !target || target == &observer || target->health <= 0 || target->fl.notarget || target->IsHidden( ) ) {
		return false;
	}
	if ( !target->IsType( idActor::Type ) ) {
		return target->IsType( jkxCeilingTurret::Type ) &&
			   static_cast<jkxCeilingTurret *>( target )->ProtectedTeam( ) != ActorSideSP( observer );
	}
	idActor &actor = *static_cast<idActor *>( target );
	// NPC_ValidEnemy in Outcast's extended scan only rejects the observer's
	// own side. Its older ValidEnemy lock test still checks enemyTeam.
	return academy ? StealthEnemySP( observer, actor, true ) : ActorSideSP( actor ) != ActorSideSP( observer );
}

bool jkxNPC::ValidOpponentSP( idEntity *target ) {
	return ValidSearchEnemySP( *this, target, AcademyBehavior( ) );
}

bool jkxNPC::CheckEnemySP( bool checkAlerts ) {
	const bool academy = AcademyBehavior( );
	if ( combat.fl.ignoreEnemies || spawnArgs.GetInt( "mind_trick_until" ) > gameLocal.time ) {
		if ( enemy.ent && jkx::ClearOnFailedSearchSP( academy, combat.fl.ignoreEnemies ) ) {
			ClearEnemy( );
		}
		return false;
	}
	idEntity  *current = GetEnemy( );
	const bool valid   = ValidSearchEnemySP( *this, current, academy );
	if ( spawnArgs.GetBool( "locked_enemy" ) ) {
		const bool locked = current && current->health > 0 && !current->fl.notarget && EnemySideSP( *this ) != -1 &&
							( !current->IsType( idActor::Type ) ||
							  ActorSideSP( *static_cast<idActor *>( current ) ) == EnemySideSP( *this ) );
		if ( academy ? valid : locked ) {
			return true;
		}
		spawnArgs.Delete( "locked_enemy" );
	}
	if ( ReconsiderPlayerSP( ) || valid ) {
		return true;
	}
	// Raven's extended search is bounded by visrange rather than shootDistance.
	// It accepts only the first 256 entries from the spatial query.
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	const float	 range	= spawnArgs.GetFloat( "vis_range", "1024" );
	idEntity	*nearby[ 256 ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( origin, origin ).Expand( range ), -1, nearby, 256 );
	idEntity *best	  = NULL;
	float	  closest = idMath::INFINITY;
	for ( int i = 0; i < count; ++i ) {
		idEntity *candidate = nearby[ i ];
		if ( !ValidSearchEnemySP( *this, candidate, academy ) || !IsAllowedTarget( candidate ) ) {
			continue;
		}
		idActor		*actor	  = candidate->IsType( idActor::Type ) ? static_cast<idActor *>( candidate ) : NULL;
		const idVec3 spot	  = actor ? jkx::OutcastActorOrigin( *actor ) : candidate->GetPhysics( )->GetOrigin( );
		const float	 distance = ( spot - origin ).LengthSqr( );
		if ( distance < closest && distance <= Square( range ) &&
			 ( actor ? TargetVisibleSP( *actor, true ) : CanSee( candidate, true ) ) ) {
			closest = distance;
			best	= candidate;
		}
	}
	if ( !best && checkAlerts && !spawnArgs.GetBool( "ignore_alerts" ) ) {
		const jkx::alertEvent_t *event = jkx::CheckAlertEvents( *this, -1, jkx::alertLevel_t::DISCOVERED, true );
		idEntityPtr<idEntity>	 owner;
		if ( event && owner.SetSpawnId( event->ownerSpawnId ) && owner && owner.GetEntity( ) != this ) {
			if ( owner.GetEntity( ) == gameLocal.GetLocalPlayer( ) ) {
				best = owner.GetEntity( );
			} else if ( owner->IsType( idAI::Type ) &&
						ActorSideSP( *static_cast<idAI *>( owner.GetEntity( ) ) ) == ActorSideSP( *this ) ) {
				best = static_cast<idAI *>( owner.GetEntity( ) )->GetEnemy( );
			}
		}
	}
	if ( ValidSearchEnemySP( *this, best, academy ) && SetEnemy( best ) ) {
		return true;
	}
	if ( current && jkx::ClearOnFailedSearchSP( academy, false ) ) {
		ClearEnemy( );
	}
	return false;
}

void jkxNPC::TrackPursuit( ) {
	if ( !enemy.ent->IsType( idActor::Type ) || enemy.ent->health <= 0 ) {
		return;
	}
	idActor	  &target	= *static_cast<idActor *>( enemy.ent.GetEntity( ) );
	const bool hunting	= !idStr::Icmp( spawnArgs.GetString( "behavior" ), "bs_hunt_and_kill" );
	const bool pursuing = move.goalEntity.GetEntity( ) == &target || move.moveCommand == MOVE_TO_ENEMY;
	const bool hidden	= target.spawnArgs.GetFloat( "hiddenDist" ) != 0;
	if ( !hidden && !( hunting && pursuing ) ) {
		return;
	}
	const int  spawnId	  = gameLocal.GetSpawnId( &target );
	const bool sameTarget = spawnArgs.GetInt( "pursuitTarget" ) == spawnId;
	const int  previous	  = sameTarget ? spawnArgs.GetInt( "pursuitNode", "-1" ) : -1;
	const bool arena	  = gameLocal.isMultiplayer;
	// A blocked route alone never sets NPCAI_LOST in the Academy server.
	if ( hidden && !SharesPVS( target ) ) {
		// NPC_CheckEnemy tests range first. A far target can be replaced
		// without abandoning the chase when there is no closer opponent.
		const float distance = ( target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
		if ( jkx::SearchForReplacement( jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_SABER, distance,
										RangedWeaponDistance( ) ) ) {
			return;
		}
		if ( jkx::SearchLastWaypointSP( hunting, pursuing, previous ) ) {
			if ( arena ) {
				ActivateOrderJK3MP( "bs_search" );
			} else {
				spawnArgs.SetBool( "temporarySearch", true );
			}
			SearchStart( previous );
		}
		ClearEnemy( );
		return;
	}
	// Keep the last reachable node while pursuing, never sample the hidden
	// target's new position when the observer has already lost contact.
	if ( hunting && pursuing && ( !sameTarget || gameLocal.time >= spawnArgs.GetInt( "pursuitNext" ) ) ) {
		const int node = arena				  ? jkx::SearchTargetNodeJK3MP( *this, target.GetPhysics( )->GetOrigin( ) )
						 : AcademyBehavior( ) ? SearchNodeJK3( previous, target.GetPhysics( )->GetOrigin( ) )
											  : jk2::NearestWaypoint( target, previous );
		spawnArgs.SetInt( "pursuitNext", gameLocal.time + 100 );
		if ( !sameTarget || ( node >= 0 && node != previous ) ) {
			spawnArgs.SetInt( "pursuitTarget", spawnId );
			spawnArgs.SetInt( "pursuitNode", node );
		}
	}
}
