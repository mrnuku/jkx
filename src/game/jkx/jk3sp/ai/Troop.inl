stateResult_t jkxStormtrooper::State_Reaction( const stateParms_t &parms ) {
	return SRESULT_WAIT;
}

bool jkxStormtrooper::StartReaction( const char *clip ) {
	const int anim = animator.GetAnim( clip );
	if ( !anim || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) || leader ||
		 spawnArgs.GetInt( "navgoal_riding_goal" ) || spawnArgs.FindKey( "specialistClip" ) ) {
		return false;
	}
	StopMove( MOVE_STATUS_DONE );
	SetAnimState( ANIMCHANNEL_TORSO, "SpecialistReaction", 0 );
	SetAnimState( ANIMCHANNEL_LEGS, "SpecialistReaction", 0 );
	animator.PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 0 );
	animator.PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, 0 );
	spawnArgs.Set( "specialistClip", clip );
	return true;
}

// Trooper_UpdateSmackAway rechecks reach after a quarter of the animation.
void jkxStormtrooper::UpdateReaction( ) {
	const bool		   torso = torsoAnim.GetStateThread( ).CurrentStateIs( "SpecialistReaction" );
	const bool		   legs	 = legsAnim.GetStateThread( ).CurrentStateIs( "SpecialistReaction" );
	const idAnimBlend &pose	 = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( health > 0 && torso && legs && !aifl.scripted && !ForcedMarch( ) && !CinematicOwnsBehavior( ) && !leader &&
		 !IsHidden( ) && pose.GetEndTime( ) > gameLocal.time &&
		 pose.AnimNum( ) == animator.GetAnim( spawnArgs.GetString( "specialistClip" ) ) ) {
		if ( !spawnArgs.FindKey( "smackTarget" ) ) {
			return;
		}
		idEntity *target = GetEnemy( );
		if ( target && target->health > 0 && gameLocal.GetSpawnId( target ) == spawnArgs.GetInt( "smackTarget" ) ) {
			if ( gameLocal.time >= spawnArgs.GetInt( "Trooper_SmackAway" ) ) {
				// NPC_Think evaluates non-saber behavior once per Raven FRAMETIME.
				spawnArgs.SetInt( "Trooper_SmackAway", gameLocal.time + 100 );
				idPhysics  *body	 = target->GetPhysics( );
				idVec3		dir		 = body->GetOrigin( ) - physicsObj.GetOrigin( );
				const float distance = dir.Normalize( );
				const char *kind	 = target->spawnArgs.GetString( "npc_class" );
				if ( distance < 100 && distance > 0 && idStr::Icmp( kind, "atst" ) && idStr::Icmp( kind, "rancor" ) &&
					 idStr::Icmp( kind, "sand_creature" ) ) {
					const float mass	= target->spawnArgs.GetFloat( "physicsBounce" );
					const float speed	= g_knockback.GetFloat( ) * 200 / ( mass > 0 ? mass : 200 );
					idVec3		impulse = dir * speed;
					if ( g_gravity.GetFloat( ) > 0 ) {
						impulse *= 0.8f;
						if ( body->HasGroundContacts( ) ) {
							impulse.z = dir.z * speed * 1.5f;
						}
					}
					body->ApplyImpulse( 0, body->GetOrigin( ), impulse * body->GetMass( ) );
					if ( target->IsType( idPlayer::Type ) ) {
						static_cast<idPhysics_Player *>( static_cast<idPlayer *>( target )->GetPlayerPhysics( ) )
							->SetKnockBack( 200 );
					}
					if ( DebugActions( ) ) {
						gameLocal.Printf( "JK3_SMACK actor=%s target=%s distance=%.1f t=%d\n", GetName( ),
										  target->GetName( ), distance, gameLocal.time );
					}
				}
			}
			return;
		}
	}
	spawnArgs.Delete( "smackTarget" );
	spawnArgs.Delete( "Trooper_SmackAway" );
	spawnArgs.Delete( "specialistClip" );
	if ( torso && health > 0 ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
	}
	if ( legs && health > 0 ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 3 );
	}
}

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
	const bool	 clear	  = HasRifleShot( *static_cast<idActor *>( GetEnemy( ) ), muzzle, &hit );
	idVec3		 toward	  = jk2::ActorHeadSpot( *static_cast<idActor *>( GetEnemy( ) ) ) - idVec3( 0, 0, 10 ) - muzzle;
	const float	 distance = toward.Normalize( );
	if ( jkx::TrooperSmackAway( kneeling, distance, toward * viewAxis[ 0 ], clear ) && !aifl.action &&
		 StartReaction( "BOTH_MELEE1" ) ) {
		const int deadline = now + ( animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) - now ) / 4;
		spawnArgs.SetInt( "Trooper_SmackAway", deadline );
		spawnArgs.SetInt( "smackTarget", gameLocal.GetSpawnId( GetEnemy( ) ) );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_SMACK_START actor=%s t=%d deadline=%d\n", GetName( ), now, deadline );
		}
	} else if ( clear ) {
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
