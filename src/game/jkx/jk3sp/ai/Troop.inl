bool jkxStormtrooper::ForceThrowReceiver( ) const {
	return BobaReceiver( ) ||
		   ( AcademyBehavior( ) && health > 0 && !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "hazard_trooper" ) &&
			 !aifl.scripted && !CinematicOwnsBehavior( ) && !ForcedMarch( ) && !leader &&
			 !spawnArgs.GetInt( "navgoal_riding_goal" ) );
}

// WP_ForceThrowHazardTrooper does not pass through ordinary G_Throw.
void jkxStormtrooper::ReceiveForceThrow( idActor &caster, bool pull, int rank ) {
	if ( BobaReceiver( ) ) {
		ReceiveBobaThrow( caster, pull, rank );
		return;
	}
	const int now = gameLocal.time;
	spawnArgs.SetInt( "forcePushTime", now + 600 );
	if ( !enemy.ent && team != caster.team && !caster.fl.notarget && !combat.fl.ignoreEnemies &&
		 !spawnArgs.GetBool( "locked_enemy" ) ) {
		SetEnemy( &caster );
	}
	if ( rank <= 1 ) {
		return;
	}
	int until = now + DecisionDelay( 1500, 2500 );
	Pain( &caster, &caster, 0, physicsObj.GetOrigin( ) - caster.GetPhysics( )->GetOrigin( ), INVALID_JOINT );
	const idVec3 forward = idAngles( 0, viewAxis[ 0 ].ToYaw( ), 0 ).ToForward( );
	const bool	 front	 = ( caster.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ) * forward > 0;
	const int	 speed	 = jkx::HazardStumble( rank, pull, front );
	if ( speed && StartReaction( speed > 0 ? "BOTH_PAIN4" : "BOTH_PAIN1" ) ) {
		until += animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ) - now;
		physicsObj.ApplyImpulse( 0, physicsObj.GetOrigin( ), forward * ( speed * physicsObj.GetMass( ) ) );
	}
	spawnArgs.SetInt( "hazardStunUntil", until );
	if ( DebugActions( ) ) {
		gameLocal.Printf( "JK3_HAZARD_PUSH actor=%s t=%d pull=%d speed=%d until=%d\n", GetName( ), now, pull, speed,
						  until );
	}
}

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
	const int		   clip	 = animator.GetAnim( spawnArgs.GetString( "specialistClip" ) );
	const bool		   ownsPose =
		torso && legs && pose.AnimNum( ) == clip && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) == clip;
	if ( health > 0 && ownsPose && !aifl.scripted && !ForcedMarch( ) && !CinematicOwnsBehavior( ) && !leader &&
		 !IsHidden( ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) && !spawnArgs.GetBool( "playerControlled" ) &&
		 !spawnArgs.FindKey( "staffFall" ) && pose.GetEndTime( ) > gameLocal.time ) {
		if ( !spawnArgs.FindKey( "smackTarget" ) ) {
			return;
		}
		idEntity *target = GetEnemy( );
		if ( target && target->health > 0 && gameLocal.GetSpawnId( target ) == spawnArgs.GetInt( "smackTarget" ) ) {
			if ( jkx::TimerDone( spawnArgs, "Trooper_SmackAway", gameLocal.time ) ) {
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
	if ( spawnArgs.FindKey( "bobaEvadeUntil" ) && ( !ownsPose || !BobaReceiver( ) ) ) {
		spawnArgs.Delete( "bobaEvadeUntil" );
		spawnArgs.Delete( "bobaEvadeDirection" );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_BOBA_INTERRUPT actor=%s t=%d clip=%s\n", GetName( ), gameLocal.time,
							  spawnArgs.GetString( "specialistClip" ) );
		}
	}
	spawnArgs.Delete( "specialistClip" );
	if ( spawnArgs.GetBool( "bobaRolling" ) ) {
		spawnArgs.Delete( "bobaRolling" );
		spawnArgs.Delete( "duck" );
		SetCombatPointCrouch( false );
	}
	if ( torso && health > 0 ) {
		SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 3 );
	}
	if ( legs && health > 0 ) {
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 3 );
	}
}

// CTroop::LeaderIssueAndUpdateOrders assigns the fifth and later members
// to routed points. If the search fails the regular line order remains valid.
void jkxStormtrooper::TroopFlank( idVec3 &order, bool eligible ) {
	const int			  now = gameLocal.time;
	idEntityPtr<idEntity> current;
	if ( current.SetSpawnId( spawnArgs.GetInt( "troopFlank" ) ) && current.GetEntity( ) && eligible &&
		 spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( GetEnemy( ) ) &&
		 current.GetEntity( )->spawnArgs.GetInt( "cp_occupant" ) == gameLocal.GetSpawnId( this ) ) {
		const idVec3 destination = spawnArgs.GetVector( "troopDestination" );
		const float	 remaining	 = ( destination - physicsObj.GetOrigin( ) ).Length( );
		// Moving allies can block a single physics frame. Retain the order
		// while advancing, with Trooper_Think's four-second stall limit.
		if ( remaining + 1 < spawnArgs.GetFloat( "flankRange" ) ) {
			spawnArgs.SetFloat( "flankRange", remaining );
			spawnArgs.SetInt( "flankProgress", now );
		}
		if ( remaining <= 10 || now - spawnArgs.GetInt( "flankProgress" ) <= 4000 ) {
			order = destination;
			if ( remaining <= 10 && move.moveCommand == MOVE_TO_POSITION ) {
				StopMove( MOVE_STATUS_DONE );
			}
			return;
		}
	}
	if ( spawnArgs.FindKey( "troopFlank" ) ) {
		if ( spawnArgs.GetInt( "cp_point" ) == spawnArgs.GetInt( "troopFlank" ) ) {
			ReleaseCombatPoint( );
		}
		spawnArgs.Delete( "troopFlank" );
		spawnArgs.Delete( "troopDestination" );
		spawnArgs.Delete( "flankRange" );
		spawnArgs.Delete( "flankProgress" );
	}
	if ( !eligible || spawnArgs.GetInt( "cp_point" ) || now < spawnArgs.GetInt( "flankRetry" ) ) {
		return;
	}
	spawnArgs.SetInt( "flankRetry", now + 4000 );
	const idVec3 origin	  = physicsObj.GetOrigin( );
	const idVec3 threat	  = enemy.lastKnownPosition;
	idVec3		 away	  = origin - threat;
	const float	 range	  = away.Normalize( );
	int			 best	  = 4;
	float		 nearest  = 0;
	idEntity	*selected = NULL;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
			continue;
		}
		const idVec3 position = point->GetPhysics( )->GetOrigin( );
		const float	 distance = ( position - origin ).LengthSqr( );
		if ( distance >= 512 * 512 ) {
			continue;
		}
		idVec3		offset	   = position - threat;
		const float separation = offset.Normalize( );
		if ( separation < 128 || separation > spawnArgs.GetFloat( "visrange", "2048" ) ) {
			continue;
		}
		idVec3 dest;
		int	   area;
		int	   cost;
		if ( !RouteToFreePoint( *point, dest, area, cost ) ||
			 ( range > 128 && !SafePathExistsJK3( area, dest, threat, 128 * 128 ) ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=route\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		trace_t trace;
		// The point trace used for AAS locates the floor under the center.
		// Settle the actual hull from the marker before testing occupancy on slopes.
		trace_t support;
		gameLocal.TraceBounds( this, support, position, dest + physicsObj.GetGravityNormal( ), physicsObj.GetBounds( ),
							   MASK_MONSTERCLIP, this );
		if ( support.fraction <= 0 || support.fraction >= 1 ||
			 support.c.normal * -physicsObj.GetGravityNormal( ) < 0.7f ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=support fraction=%.3f\n", GetName( ),
								  point->GetName( ), support.fraction );
			}
			continue;
		}
		dest = support.endpos - physicsObj.GetGravityNormal( ) * 0.25f;
		if ( gameLocal.Translation( this, trace, dest, dest, physicsObj.GetClipModel( ), physicsObj.GetAxis( ),
									physicsObj.GetClipMask( ), this ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=hull\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		const idVec3 head = threat + GetEnemy( )->GetPhysics( )->GetBounds( ).GetCenter( );
		gameLocal.TracePoint( this, trace, dest + GetEyePosition( ) - origin, head, MASK_SHOT_BOUNDINGBOX, this );
		if ( trace.fraction < 1 && gameLocal.GetTraceEntity( trace ) != GetEnemy( ) ) {
			if ( DebugActions( ) ) {
				gameLocal.Printf( "JK3_POINT actor=%s goal=%s rejected=sight\n", GetName( ), point->GetName( ) );
			}
			continue;
		}
		gameLocal.TracePoint( this, trace, position, threat, MASK_OPAQUE, this );
		const bool cover = trace.fraction < 1 && gameLocal.GetTraceEntity( trace ) != GetEnemy( );
		const int  pass	 = jkx::TroopPointPass( offset * away < 0.4f, separation <= range, cover );
		if ( pass < best || ( pass == best && distance < nearest ) ) {
			selected = point;
			order	 = dest;
			best	 = pass;
			nearest	 = distance;
		}
	}
	if ( selected ) {
		const int id = gameLocal.GetSpawnId( selected );
		selected->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( this ) );
		spawnArgs.SetInt( "cp_point", id );
		spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( GetEnemy( ) ) );
		spawnArgs.SetInt( "troopFlank", id );
		spawnArgs.SetVector( "troopDestination", order );
		spawnArgs.SetFloat( "flankRange", ( order - origin ).Length( ) );
		spawnArgs.SetInt( "flankProgress", now );
		if ( DebugActions( ) ) {
			gameLocal.Printf( "JK3_FLANK actor=%s goal=%s pass=%d\n", GetName( ), selected->GetName( ), best );
		}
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
	float			 farthest = 0;
	int				 count	  = 0;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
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
		if ( count == 0 ) {
			trace_t trace;
			if ( member != this && gameLocal.GetSpawnId( member ) != spawnArgs.GetInt( "troopHead" ) ) {
				gameLocal.TraceBounds( this, trace, origin, position, physicsObj.GetBounds( ), MASK_SOLID, this );
				if ( trace.fraction < 1.0f && trace.c.entityNum != member->entityNumber ) {
					continue;
				}
			}
			head = member;
			farthest = 0;
		}
		farthest = Max( farthest, ( position - head->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) );
		if ( member == this ) {
			index = count;
		}
		if ( ++count == 7 ) {
			if ( index || head == this ) {
				break;
			}
			count = 0;
		}
	}
	const bool	 hazard = !idStr::Icmp( head->spawnArgs.GetString( "npc_class" ), "hazard_trooper" );
	const idVec3 anchor = head->GetPhysics( )->GetOrigin( );
	idVec3		 back	= anchor - head->enemy.lastKnownPosition;
	back.z				= 0;
	back.Normalize( );
	idVec3		order		   = anchor + back * ( 75.0f * jkx::TroopRow( index ) ) +
								 back.Cross( idVec3( 0, 0, 1 ) ) * jkx::TroopSide( index, hazard );
	const float formationRange = ( count / 2 + 2 ) * 75.0f;
	const bool	attack		   = gameLocal.time - head->enemy.lastVisibleTime < 2000;
	const bool	flank =
		attack && index >= 4 && ( spawnArgs.FindKey( "troopFlank" ) || farthest <= formationRange * formationRange );
	if ( flank || spawnArgs.FindKey( "troopFlank" ) ) {
		TroopFlank( order, flank && RangedChaseEnabled( ) && !IsHoldingPosition( ) &&
							   !spawnArgs.GetInt( "navgoal_riding_goal" ) );
	}
	TurnToward( enemy.lastKnownPosition );
	if ( DebugActions( ) && spawnArgs.GetInt( "troopSlot", "-1" ) != index ) {
		gameLocal.Printf( "JK3_TROOP actor=%s head=%s slot=%d goal=%s\n", GetName( ), head->GetName( ), index,
						  order.ToString( ) );
	}
	spawnArgs.SetInt( "troopSlot", index );
	spawnArgs.SetInt( "troopHead", gameLocal.GetSpawnId( head ) );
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
