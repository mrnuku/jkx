// Academy AI_HazardTrooper.cpp. SCF_NO_GROUPS bypasses the stormtrooper
// commander and selects the smaller troop. Rebuild slots from living actors
// so scripted takeovers, disarms and removal cannot strand an old order.
bool jkxStormtrooper::TrooperThinkJK3( ) {
	if ( !jkx::TroopEligible( jkxWeaponFire::Equipped( *this ), spawnArgs.GetBool( "no_groups" ) ) ) {
		return false;
	}
	const idVec3	 origin = physicsObj.GetOrigin( );
	jkxStormtrooper *head	= this;
	int				 index	= 0;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent && ent != this; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( jkxStormtrooper::Type ) || ent->health <= 0 || ent->IsHidden( ) ||
			 !ent->spawnArgs.GetBool( "no_groups" ) ) {
			continue;
		}
		jkxStormtrooper *member = static_cast<jkxStormtrooper *>( ent );
		if ( !member->AcademyBehavior( ) || member->team != team || member->GetEnemy( ) != GetEnemy( ) ||
			 member->aifl.scripted || member->leader || member->ForcedMarch( ) ||
			 !jkx::TroopEligible( jkxWeaponFire::Equipped( *member ), true ) ) {
			continue;
		}
		const idVec3 position = member->GetPhysics( )->GetOrigin( );
		if ( ( position - origin ).LengthSqr( ) >= 1000 * 1000 ) {
			continue;
		}
		if ( index == 0 ) {
			trace_t trace;
			gameLocal.TraceBounds( this, trace, origin, position, physicsObj.GetBounds( ), MASK_SOLID, this );
			if ( trace.fraction < 1.0f && trace.c.entityNum != member->entityNumber ) {
				continue;
			}
			head = member;
		}
		index = ( index + 1 ) % 7;
	}
	if ( !index ) {
		head = this;
	}
	const bool	 hazard = !idStr::Icmp( head->spawnArgs.GetString( "npc_class" ), "hazard_trooper" );
	const idVec3 anchor = head->GetPhysics( )->GetOrigin( );
	idVec3		 back	= anchor - head->enemy.lastKnownPosition;
	back.z				= 0;
	back.Normalize( );
	const idVec3 order = anchor + back * ( 75.0f * jkx::TroopRow( index ) ) +
						 back.Cross( idVec3( 0, 0, 1 ) ) * jkx::TroopSide( index, hazard );
	TurnToward( enemy.lastKnownPosition );
	if ( DebugActions( ) && spawnArgs.GetInt( "troopSlot", "-1" ) != index ) {
		gameLocal.Printf( "JK3_TROOP actor=%s head=%s slot=%d goal=%s\n", GetName( ), head->GetName( ), index,
						  order.ToString( ) );
	}
	spawnArgs.SetInt( "troopSlot", index );
	if ( RangedChaseEnabled( ) && !IsHoldingPosition( ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) ) {
		if ( !index && !enemy.fl.visible && move.moveCommand != MOVE_TO_ENEMY ) {
			MoveToEnemy( );
		} else if ( index && ( order - origin ).LengthSqr( ) > 100 &&
					( !move.fl.moving || ( order - move.moveDest ).LengthSqr( ) > 100 ) &&
					gameLocal.time >= spawnArgs.GetInt( "troopRetry" ) ) {
			if ( !MoveTo( order, 10 ) ) {
				spawnArgs.SetInt( "troopRetry", gameLocal.time + 4000 );
			}
		}
	}
	UpdateAction( );
	return true;
}
