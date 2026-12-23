static idCVar bg_fighterAltControl( "bg_fighterAltControl", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO,
									"Enable Academy arena alternate fighter controls" );

bool jkxMount::Fighter( ) const {
	return GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_FIGHTER" );
}

void jkxMount::TurnFighter( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace ) {
	const float modifier = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	const bool	occupied = seat.IsOccupied( );
	const bool	valid	 = jkx::FighterGroundJK3( ground.fraction, ground.c.normal.z );
	const bool	landing =
		jkx::FighterLandedJK3( valid, speed ) ||
		jkx::FighterLandingJK3( occupied, valid, speed, seat.mInputCmd.forwardmove, seat.mInputCmd.upmove );
	const bool alternate =
		occupied && gameLocal.isMultiplayer && gameLocal.serverInfo.GetBool( "bg_fighterAltControl" );
	const float rollLimit  = spawnArgs.GetFloat( "veh_rollLimit", "-1" );
	const float pitchLimit = spawnArgs.GetFloat( "veh_pitchLimit", "-1" );
	const float maximum	   = spawnArgs.GetFloat( "veh_speedMax" );
	const float turn	   = spawnArgs.GetFloat( "veh_turningSpeed" ) * 0.8f;
	if ( gameLocal.isMultiplayer && ForceHeadingJK3MP( seat ) ) {
		return;
	}
	if ( occupied && spawnArgs.GetInt( "vehDropUntil" ) >= gameLocal.time ) {
		viewAngles.yaw = seat.mInputAngles.yaw;
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		if ( FighterFailureJK3MP( seat, ground, alternate ) ) {
			return;
		}
	} else if ( health <= 0 && spawnArgs.GetInt( "vehFighterHealth" ) <= 0 ) {
		jkx::FighterDeathJK3( entityNumber, modifier, false, viewAngles.pitch, viewAngles.yaw, viewAngles.roll );
		return;
	}
	const bool broken	= gameLocal.isMultiplayer && spawnArgs.GetInt( "vehRemovedSurfaces" );
	const bool steering = !jkx::FighterNoYawJK3MP( entityNumber, broken );
	viewAngles.Normalize180( );
	if ( !alternate ) {
		viewAngles.roll = jkx::FighterDecrementJK3( 0.95f, modifier * 2, viewAngles.roll );
	}
	if ( gameLocal.isMultiplayer ) {
		FighterMalfunctionJK3MP( landing, valid );
	}
	const float oldYaw = viewAngles.yaw;
	if ( steering && occupied && speed > 0 && ( !landing || ground.fraction > 0.1f ) ) {
		viewAngles.yaw = gameLocal.isMultiplayer && !alternate
							 ? oldYaw + jkx::GroundYawStepJK3MP( idMath::AngleDelta( seat.mInputAngles.yaw, oldYaw ),
																 speed, maximum, turn, modifier )
							 : seat.mInputAngles.yaw;
	}
	if ( landing && !broken ) {
		if ( speed > 0 ) {
			viewAngles.pitch =
				ground.fraction < 0.3f ? 0 : jkx::FighterDecrementJK3( 0.83f, modifier * 10, viewAngles.pitch );
		}
		viewAngles.pitch =
			jkx::FighterDecrementJK3( viewAngles.pitch > 0 ? 0.2f : 0.75f, modifier * 10, viewAngles.pitch );
	} else if ( steering && occupied && speed > 0 && ( !valid || speed > 200 ) ) {
		viewAngles.pitch = gameLocal.isMultiplayer && !alternate
							   ? viewAngles.pitch + jkx::GroundYawStepJK3MP(
														idMath::AngleDelta( seat.mInputAngles.pitch, viewAngles.pitch ),
														speed, maximum, turn, modifier )
							   : seat.mInputAngles.pitch;
		if ( gameLocal.isMultiplayer ) {
			FighterNoseJK3MP( valid );
		}
		viewAngles.roll -= idMath::ClampFloat( -8, 8, idMath::AngleDelta( viewAngles.yaw, oldYaw ) );
		viewAngles.roll = jkx::FighterDecrementJK3( 0.93f, modifier * 2, viewAngles.roll );
	} else if ( !occupied && !inSpace && ground.fraction >= 0.1f &&
				!jkx::FighterSuspendedJK3( spawnArgs.GetInt( "q3_spawnflags" ), false, speed, 0 ) ) {
		viewAngles.pitch = Min( 60.0f, viewAngles.pitch + modifier );
	}
	const int strafe = spawnArgs.GetInt( "fighterStrafe" );
	if ( !strafe && steering ) {
		viewAngles.yaw -= viewAngles.roll * 0.05f * modifier;
	} else if ( strafe ) {
		viewAngles.roll += idMath::AngleDelta( strafe / 2000.0f * rollLimit, viewAngles.roll ) * 0.1f * modifier;
	}
	viewAngles.Normalize180( );
	if ( !broken && !alternate && pitchLimit >= 0 ) {
		viewAngles.pitch = idMath::ClampFloat( -pitchLimit, pitchLimit, viewAngles.pitch );
	}
	if ( !broken && !alternate && rollLimit >= 0 ) {
		viewAngles.roll = idMath::ClampFloat( -rollLimit, rollLimit, viewAngles.roll );
	}
	if ( broken ) {
		FighterFailureJK3MP( seat, ground, alternate, true );
	}
}

void jkxMount::FlyFighter( const rvVehiclePosition &seat ) {
	if ( gameLocal.isMultiplayer ) {
		jkx::ApplyFighterHullJK3MP( *this, physicsObj, viewAngles );
		if ( gameLocal.isServer && health > 0 ) {
			idClipModel *contacts[ MAX_GENTITIES ];
			const int	 count = gameLocal.ClipModelsTouchingBounds( this, physicsObj.GetAbsBounds( ), CONTENTS_TRIGGER,
																	 contacts, MAX_GENTITIES );
			for ( int i = 0; i < count; ++i ) {
				idEntity *volume = contacts[ i ]->GetEntity( );
				if ( !volume ) {
					continue;
				}
				const char *type = volume->spawnArgs.GetString( "source_class" );
				const bool	jump = !idStr::Icmp( type, "trigger_hyperspace" );
				if ( ( jump || !idStr::Icmp( type, "trigger_shipboundary" ) ) &&
					 physicsObj.ClipContents( contacts[ i ] ) ) {
					FlightTriggerJK3MP( *volume, jump );
					if ( health <= 0 ) {
						return;
					}
				}
			}
		}
	}
	const idVec3 origin = physicsObj.GetOrigin( );
	trace_t ground;
	gameLocal.TraceBounds( this, ground, origin, origin - idVec3( 0, 0, spawnArgs.GetFloat( "veh_landingHeight" ) ),
						   physicsObj.GetBounds( ), MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
	bool inSpace = false;
	if ( gameLocal.isMultiplayer ) {
		spawnArgs.SetFloat( "vehLandFraction", ground.fraction );
		spawnArgs.SetFloat( "vehLandNormalZ", ground.c.normal.z );
		const idVec3 point = origin + idVec3( 0, 0, jkx::fighterCenterJK3MP );
		idEntity	*nearby[ 64 ];
		const int	 count =
			gameLocal.EntitiesTouchingBounds( this, idBounds( point ).Expand( 1 ), CONTENTS_TRIGGER, nearby, 64 );
		for ( int i = 0; i < count; ++i ) {
			if ( !idStr::Icmp( nearby[ i ]->spawnArgs.GetString( "source_class" ), "trigger_space" ) &&
				 nearby[ i ]->GetPhysics( )->GetAbsBounds( ).ContainsPoint( point ) ) {
				inSpace = true;
				break;
			}
		}
	}
	TurnFighter( seat, ground, inSpace );
	idVec3 velocity = physicsObj.GetLinearVelocity( );
	int	   gravity	= g_gravity.GetInteger( );
	const bool hyperspace = gameLocal.isMultiplayer && jkx::InHyperspaceJK3MP( gameLocal.time, hyperSpaceTime );
	if ( hyperspace ) {
		const int elapsed = gameLocal.time - hyperSpaceTime;
		if ( elapsed < jkx::hyperTransfer && hyperReady && speed < jkx::hyperSpeed && gameLocal.isClient &&
			 hyperSoundTime != hyperSpaceTime ) {
			// Only the predicting pilot plays the launch cue. Corrections can replay this command.
			hyperSoundTime = hyperSpaceTime;
			StartSound( "snd_soundHyper", SND_CHANNEL_ANY, 0, false, NULL );
		}
		speed	= jkx::HyperSpeedJK3MP( elapsed, hyperReady );
		gravity = 0;
		if ( elapsed >= jkx::hyperTransfer && velocity.Length( ) < speed ) {
			velocity = viewAngles.ToForward( ) * speed;
		}
	} else if ( gameLocal.isMultiplayer ) {
		ProcessFighterJK3MP( seat, ground, inSpace, velocity, gravity );

	} else {
		ProcessFighterJK3SP( seat, ground, inSpace, velocity, gravity );
	}
	viewAxis		 = viewAngles.ToMat3( );
	const bool valid = jkx::FighterGroundJK3( ground.fraction, ground.c.normal.z );
	const bool landing =
		jkx::FighterLandedJK3( valid, speed ) ||
		jkx::FighterLandingJK3( seat.IsOccupied( ), valid, speed, seat.mInputCmd.forwardmove, seat.mInputCmd.upmove );
	SetFlightPose( jkx::FighterPoseJK3( spawnArgs.GetInt( "fighterPose" ), landing, ground.fraction, hyperspace ) );
	// PM_FlyVehicleMove keeps the falling component through friction.
	const float seconds	 = MS2SEC( gameLocal.GetMSec( ) );
	const float vertical = velocity.z;
	const float length	 = velocity.Length( );
	if ( length > 0 ) {
		velocity *= Max( 0.0f, 1.0f - Max( length, 100.0f ) * spawnArgs.GetFloat( "veh_friction" ) * seconds / length );
	}
	if ( vertical < 0 && ( gravity || physicsObj.OnGround( ) ) ) {
		velocity.z = physicsObj.OnGround( ) ? 0 : vertical;
	}
	const float wish	= idMath::Fabs( speed );
	const float current = velocity * viewAxis[ 0 ];
	const float step	= gameLocal.isMultiplayer ? jkx::HoverAccelerationJK3( true, current, wish, 100, seconds )
												  : idMath::ClampFloat( 0, 100 * seconds * wish, wish - current );
	velocity += viewAxis[ 0 ] * step;
	velocity.z -= gravity * seconds;
	if ( gameLocal.isMultiplayer ) {
		approachVelocity = velocity;
	}
	physicsObj.UseFlyMove( true );
	physicsObj.SetDelta( vec3_origin );
	physicsObj.SetLinearVelocity( velocity );
}
