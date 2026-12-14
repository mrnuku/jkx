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
	const int  now		  = gameLocal.time;
	const bool atPosition = ( order - origin ).LengthSqr( ) <= 100 || IsHoldingPosition( );
	const bool kneeling	  = spawnArgs.GetBool( "troopKneel" );
	if ( !atPosition && kneeling ) {
		spawnArgs.Delete( "troopKneel" );
		spawnArgs.Delete( "troopPostureTime" );
		spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
		SetCombatPointCrouch( false );
	}
	if ( !jkx::TroopCanFire( atPosition, now - head->enemy.lastVisibleTime ) ||
		 !GetEnemy( )->IsType( idActor::Type ) ) {
		return true;
	}
	const int posture = spawnArgs.GetInt( "troopPostureTime" );
	if ( posture ) {
		const int clip = animator.GetAnim( kneeling ? "BOTH_STAND_TO_KNEEL" : "BOTH_KNEEL_TO_STAND" );
		if ( clip && now - posture < animator.GetAnim( clip )->Length( ) ) {
			return true;
		}
		if ( !kneeling ) {
			spawnArgs.Delete( "troopPostureTime" );
		}
	}
	const idVec3 muzzle = InfantryMuzzle( spawnArgs.GetString( "weapon_attack" ) );
	idEntity	*hit	= NULL;
	if ( HasRifleShot( *static_cast<idActor *>( GetEnemy( ) ), muzzle, &hit ) ) {
		UpdateAction( );
	} else if ( kneeling ) {
		if ( now > spawnArgs.GetInt( "kneelTime" ) ) {
			spawnArgs.Delete( "troopKneel" );
			spawnArgs.SetInt( "troopPostureTime", now );
			spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
			SetCombatPointCrouch( false );
		}
	} else if ( hit && hit->IsType( jkxStormtrooper::Type ) ) {
		jkxStormtrooper *buddy = static_cast<jkxStormtrooper *>( hit );
		if ( buddy->team == team && buddy->health > 0 && buddy->AcademyBehavior( ) && !buddy->aifl.scripted &&
			 !buddy->ForcedMarch( ) && !buddy->leader && !buddy->spawnArgs.GetBool( "weapon_none" ) &&
			 jkx::TroopEligible( jkxWeaponFire::Equipped( *buddy ), buddy->spawnArgs.GetBool( "no_groups" ) ) &&
			 jkx::TroopCanKneel( buddy->GetPhysics( )->GetLinearVelocity( ).Length( ),
								 buddy->spawnArgs.GetBool( "troopKneel" ), now,
								 buddy->spawnArgs.GetInt( "kneelTime" ) ) ) {
			buddy->spawnArgs.SetBool( "troopKneel", true );
			buddy->spawnArgs.SetInt( "kneelTime", now + DecisionDelay( 3000, 6000 ) );
			buddy->SetCombatPointCrouch( true );
			if ( buddy->animator.GetAnim( "BOTH_STAND_TO_KNEEL" ) ) {
				buddy->spawnArgs.SetInt( "troopPostureTime", now );
				if ( !buddy->aifl.action ) {
					buddy->SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 0 );
				}
			}
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_KNEEL actor=%s blocker=%s height=%.1f\n", GetName( ), buddy->GetName( ),
								  buddy->GetPhysics( )->GetBounds( )[ 1 ].z );
			}
		}
	}
	return true;
}
