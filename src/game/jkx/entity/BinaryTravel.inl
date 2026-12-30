// Copyright (C) 2026 JKX
// Raven g_mover's binary decisions feed the native Q4 parametric team.
// JK2 multiplayer calls G_UseTargets when it arrives, all other variants
// distinguish all four edges of the movement.
bool idMover_Binary::SourceBinaryMover( ) const {
	const char *type = spawnArgs.GetString( "source_classname" );
	const bool door = IsType( idDoor::Type ) && spawnArgs.GetBool( "unpadded_travel" ) &&
					  spawnArgs.FindKey( "q3_source_entity" );
	return ( door || !idStr::Icmp( type, "func_door" ) || !idStr::Icmp( type, "func_button" ) ||
			 !idStr::Icmp( type, "func_plat" ) ) && GetGameTitle( ) != jkx::TITLE_UNSET;
}

static bool LinearBinaryTravel( const idMover_Binary &mover ) {
	return ( gameLocal.isMultiplayer && mover.GetGameTitle( ) == jkx::GAME_JK2 ) ||
		   mover.spawnArgs.GetBool( "linear" );
}

void idMover_Binary::SetBinaryTravel( const idVec3 &from, const idVec3 &to, int time ) {
	const bool source = SourceBinaryMover( );
	const bool linear = !source || LinearBinaryTravel( *this );
	if ( source && time + duration <= gameLocal.time ) {
		// A reversal inside the 50 ms lead can already be at its endpoint.
		// Keep the end time inside the next native ReachedPos crossing.
		time = gameLocal.time - duration + 1;
	}
	idVec3 speed = ( to - from ) * 1000.0f / duration;
	if ( !linear ) {
		// Native DECELSINE integrates the same quarter wave as TR_NONLINEAR_STOP,
		// with a different scale for terminal displacement.
		speed /= idMath::SQRT_1OVER2;
	}
	physicsObj.SetLinearExtrapolation( linear ? EXTRAPOLATION_LINEAR : EXTRAPOLATION_DECELSINE,
									 time, duration, from, speed, vec3_origin );
	if ( accelTime != 0 || decelTime != 0 ) {
		physicsObj.SetLinearInterpolation( time, accelTime, decelTime, duration, from, to );
	} else {
		physicsObj.SetLinearInterpolation( 0, 0, 0, 0, pos1, pos2 );
	}
}

void idMover_Binary::Event_MoveToTagParameter( int parameter, float seconds ) {
	if ( const char *tag = MoveTagParameter( *this, parameter ) ) {
		Event_MoveToTag( tag, seconds );
	} else {
		idThread::ReturnInt( 0 );
	}
}

void idMover_Binary::Event_MoveToTag( const char *tag, float seconds ) {
	const idEntity *destination = idThread::FindTag( tag, this );
	if ( !destination || gameLocal.isMultiplayer || !SourceBinaryMover( ) ||
		 !( seconds >= 0.0f && seconds <= ( 1 << 22 ) * 0.001f ) ||
		 gameLocal.time > idMath::INT_MAX - jkx::ScriptTravelTime( seconds ) ) {
		gameLocal.Warning( "JKX_MOVE_INVALID on '%s' (tag '%s', duration %g)", GetName( ), tag, seconds );
		idThread::ReturnInt( 0 );
		return;
	}

	// Q3_Lerp2Pos replaces the endpoints in the direction opposite to the
	// last trip. A script can take over while the ordinary door is moving.
	const bool opening = moverState == MOVER_POS1 || moverState == MOVER_2TO1;
	physicsObj.GetLocalOrigin( opening ? pos1 : pos2 );
	( opening ? pos2 : pos1 ) = GetLocalCoordinates( destination->GetPhysics( )->GetOrigin( ) );
	duration				  = jkx::ScriptTravelTime( seconds );
	CancelEvents( &EV_Mover_ReturnToPos1 );
	CancelEvents( &EV_BinaryMoverGo );
	if ( moverState == MOVER_POS1 ) {
		ProcessEvent( &EV_Mover_OpenPortal );
	}
	MatchActivateTeam( opening ? MOVER_1TO2 : MOVER_2TO1, gameLocal.time );
	jkx::AssignMoveTask( spawnArgs );
	spawnArgs.SetBool( "script_travel", true );
	idThread::ReturnInt( 1 );
}

void idMover_Binary::ReturnAfter( int msec ) {
	CancelEvents( &EV_Mover_ReturnToPos1 );
	if ( msec >= 0 ) {
		PostEventMS( &EV_Mover_ReturnToPos1, msec );
	}
}

static void UseMoverTargets( idMover_Binary &mover, const char *doorKey, const char *otherKey ) {
	const char *target = mover.spawnArgs.GetString( doorKey, mover.spawnArgs.GetString( otherKey ) );
	if ( target[ 0 ] || gameLocal.isMultiplayer ) {
		idEntity *activator = mover.GetActivator( );
		mover.ActivateNamedTargets( target, mover.GetName( ), activator ? activator : &mover );
	}
}

static void MoverAlert( idMover_Binary &mover, const char *sound, bool visible ) {
	idEntity *owner = mover.GetActivator( );
	if ( gameLocal.isMultiplayer || !owner || !owner->IsType( idActor::Type ) || !gameLocal.GetLocalPlayer( ) ||
		 static_cast<idActor *>( owner )->team != gameLocal.GetLocalPlayer( )->team ) {
		return;
	}
	// CalcTeamDoorCenter repeatedly halves the distance to the next leaf.
	idVec3 center = mover.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	for ( idMover_Binary *leaf = mover.GetActivateChain( ); leaf; leaf = leaf->GetActivateChain( ) ) {
		center = ( center + leaf->GetPhysics( )->GetAbsBounds( ).GetCenter( ) ) * 0.5f;
	}
	if ( visible ) {
		jkx::AddAlertEvent( *owner, center, 256.0f, jkx::alertLevel_t::MINOR, jkx::alertType_t::SIGHT, false, 1.0f );
	}
	if ( mover.spawnArgs.GetString( sound )[ 0 ] ) {
		jkx::AddAlertEvent( *owner, center, 128.0f, jkx::alertLevel_t::MINOR, jkx::alertType_t::SOUND );
	}
}

void idMover_Binary::ReachedSourceMover( bool opened ) {
	const bool outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	MoverAlert( *this, opened ? "snd_opened" : "snd_closed", true );
	const int delay = spawnArgs.GetInt( "delay_ms" );
	if ( opened ) {
		if ( !outcastMP && wait < 0.0f ) {
			// A negative wait retires the use function on reaching position two.
			enabled = false;
		}
		if ( moveMaster == this ) {
			ReturnAfter( jkx::BinaryReturnTime( outcastMP, spawnArgs.GetBool( "toggle" ), SEC2MS( wait ), delay, true ) );
		}
		if ( outcastMP ) {
			UseMoverTargets( *this, "door_on_opening", "source_target" );
		} else {
			UseMoverTargets( *this, "door_on_opened", "opentarget" );
		}
	} else if ( outcastMP ) {
		if ( delay ) {
			spawnArgs.SetInt( "last_move_time", gameLocal.time + delay );
		}
	} else {
		UseMoverTargets( *this, "door_on_closed", "closetarget" );
	}
}

void idMover_Binary::UseSourceMover( idEntity *activator, bool clientUse ) {
	if ( gameLocal.isClient || !enabled || IsUseInactive( ) ) {
		return;
	}
	const bool outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	if ( !gameLocal.isMultiplayer ) {
		if ( !UnlockSupplyMover( *this, activator ) ) {
			return;
		}
		const idStr callback = spawnArgs.GetString( "mover_use_function", spawnArgs.GetString( "function" ) );
		if ( !callback.IsEmpty( ) ) {
			idEntityPtr<idEntity> self( this );
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				RunTargetScript( function, this, callback, *this );
			}
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	}
	activatedBy = activator;
	if ( outcastMP && moverState == MOVER_POS2 && !clientUse ) {
		// A generated door trigger isn't a client, even though its activator is.
		return;
	}
	const int delay = outcastMP ? 0 : SEC2MS( spawnArgs.GetFloat( "openWait" ) );
	if ( delay > 0 ) {
		// One think slot: using it again postpones travel, including on return.
		CancelEvents( &EV_Mover_ReturnToPos1 );
		CancelEvents( &EV_BinaryMoverGo );
		PostEventMS( &EV_BinaryMoverGo, delay );
		return;
	}
	UseBinaryMoverGo( );
}

void idMover_Binary::UseBinaryMoverGo( ) {
	if ( !enabled || gameLocal.isClient ) {
		return;
	}
	const bool outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	if ( moverState == MOVER_POS1 ) {
		MatchActivateTeam( MOVER_1TO2, gameLocal.time + 50 );
		MoverAlert( *this, "snd_open", true );
		SetGuiStates( guiBinaryMoverStates[ MOVER_1TO2 ] );
		ProcessEvent( &EV_Mover_OpenPortal );
		if ( !outcastMP ) {
			UseMoverTargets( *this, "door_on_opening", "source_target" );
		}
		return;
	}
	if ( moverState == MOVER_POS2 ) {
		ReturnAfter( jkx::BinaryReturnTime( outcastMP, spawnArgs.GetBool( "toggle" ), SEC2MS( wait ), 0, false ) );
		if ( !outcastMP ) {
			UseMoverTargets( *this, "door_on_closing", "source_target2" );
		}
		return;
	}
	const bool opening = moverState == MOVER_2TO1;
	int total = duration;
	// RunPhysics postpones the native trajectory on every failed push.
	int partial = gameLocal.time - ( physicsObj.GetLinearEndTime( ) - duration );
	if ( !LinearBinaryTravel( *this ) ) {
		// Raven subtracts the initial 50 ms lead before inverting the wave.
		total -= 50;
		const float distance = ( pos2 - pos1 ).Length( );
		const float delta = ( GetPhysics( )->GetOrigin( ) - ( opening ? pos1 : pos2 ) ).Length( );
		const float fraction = distance > 0.0f ? idMath::ClampFloat( 0.0f, 1.0f, delta / distance ) : 0.0f;
		partial = total - int( idMath::Floor( ( 90.0f - RAD2DEG( idMath::ACos( fraction ) ) ) / 90.0f * duration ) );
	}
	MatchActivateTeam( opening ? MOVER_1TO2 : MOVER_2TO1, jkx::BinaryReverseTime( gameLocal.time, total, partial ) );
	MoverAlert( *this, opening ? "snd_open" : "snd_close", false );
}

void idMover_Binary::BlockedDoor( idEntity *obstacle ) {
	if ( !obstacle || gameLocal.isClient ) {
		return;
	}
	if ( moveMaster != this ) {
		moveMaster->BlockedDoor( obstacle );
		return;
	}
	const bool actor = obstacle->IsType( idActor::Type );
	const bool outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	if ( outcastMP && !actor ) {
		if ( obstacle->IsType( rvItemCTFFlag::Type ) ) {
			const int side = static_cast<rvItemCTFFlag *>( obstacle )->GetFlagTeam( );
			rvItemCTFFlag::ResetFlag( side == TEAM_MARINE ? POWERUP_CTF_MARINEFLAG :
									  side == TEAM_STROGG ? POWERUP_CTF_STROGGFLAG : POWERUP_CTF_ONEFLAG );
		} else if ( obstacle->fl.takedamage && obstacle->health && obstacle->GetPhysics( )->IsType( idPhysics_RigidBody::Type ) ) {
			obstacle->Damage( this, this, vec3_origin, "damage_mover_crush_mp", 99999, INVALID_JOINT );
		} else if ( !obstacle->IsType( jkxDeployedCharge::Type ) && !obstacle->IsType( jkxLooseSaber::Type ) ) {
			obstacle->PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	if ( !gameLocal.isMultiplayer && !obstacle->IsType( idPlayer::Type ) ) {
		const char *inventory = obstacle->spawnArgs.GetString( "inv_name" );
		const bool key = obstacle->IsType( idItem::Type ) &&
						 ( !idStr::Icmp( inventory, "#str_981114" ) || !idStr::Icmp( inventory, "#str_981108" ) );
		const bool corpse = obstacle->health <= 0 && ( obstacle->GetPhysics( )->GetContents( ) & CONTENTS_CORPSE ) &&
							!obstacle->spawnArgs.GetString( "message" )[ 0 ] && !obstacle->spawnArgs.GetString( "def_security_key" )[ 0 ];
		// A key must remain recoverable, and a scripted prop still owns its task.
		if ( !key && ( !actor || corpse ) && !idThread::ActorRunning( gameLocal.GetSpawnId( obstacle ) ) ) {
			obstacle->PostEventMS( &EV_Remove, 0 );
			return;
		}
	}
	if ( damage > 0.0f ) {
		idEntity *source = outcastMP && GetActivator( ) && GetActivator( )->IsType( idActor::Type ) ? GetActivator( ) : this;
		obstacle->Damage( source, source, vec3_origin, outcastMP ? "damage_mover_crush_mp" : "damage_mover_crush", damage, INVALID_JOINT );
	}
	if ( !spawnArgs.GetBool( "crusher" ) && !( spawnArgs.GetInt( "source_spawnflags" ) & 4 ) ) {
		SetBlocked( true );
		UseSourceMover( obstacle, false );
	}
}
