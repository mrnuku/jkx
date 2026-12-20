// Raven g_vehicles.cpp and SpeederNPC.cpp share one shift deadline for acceleration and rams.
static void VehicleShiftSound( jkxMount &ride ) {
	const idStr key = va( "snd_soundShift%d", 1 + gameLocal.random.RandomInt( 4 ) );
	if ( ride.spawnArgs.FindKey( key ) ) {
		ride.spawnArgs.SetInt( "vehSoundDebounce", gameLocal.time + 1000 + gameLocal.random.RandomInt( 3001 ) );
		PlayMountSound( ride, key, SND_CHANNEL_ANY );
	}
}

static const char *FlyBySound( const idDict &args ) {
	if ( args.FindKey( "snd_soundFlyBy2" ) &&
		 ( !args.FindKey( "snd_soundFlyBy" ) || !gameLocal.random.RandomInt( 2 ) ) ) {
		return "snd_soundFlyBy2";
	}
	return "snd_soundFlyBy";
}

// AI_GalakMech.cpp Pilot_Steer_Vehicle plays the cue on the passing pilot's vehicle.
void jkxMount::PilotFlyBy( idActor &pilot, float distance, float enemySpeed, float alignment ) {
	if ( distance >= 800.0f || physicsObj.GetLinearVelocity( ).LengthSqr( ) <= Square( 500.0f ) ||
		 gameLocal.time < pilot.spawnArgs.GetInt( "flybySoundDebouncer" ) ||
		 ( enemySpeed >= 100.0f && alignment * ( distance / 800.0f ) >= -0.5f ) ||
		 ( !spawnArgs.FindKey( "snd_soundFlyBy" ) && !spawnArgs.FindKey( "snd_soundFlyBy2" ) ) ) {
		return;
	}
	pilot.spawnArgs.SetInt( "flybySoundDebouncer", gameLocal.time + 2000 );
	PlayMountSound( *this, FlyBySound( spawnArgs ), SND_CHANNEL_ANY );
}

// Pilot_Update places the player's cue at the projected obstruction, independent of the moving vehicle.
static void PilotUpdateFlyBy( jkxMount &ride, idActor &driver ) {
	if ( gameLocal.time < driver.spawnArgs.GetInt( "flybySoundArchitectureDebounce" ) ) {
		return;
	}
	driver.spawnArgs.SetInt( "flybySoundArchitectureDebounce", gameLocal.time + 300 );
	const idVec3 velocity = ride.GetPhysics( )->GetLinearVelocity( );
	if ( velocity.LengthSqr( ) <= Square( 500.0f ) ||
		 ( !ride.spawnArgs.FindKey( "snd_soundFlyBy" ) && !ride.spawnArgs.FindKey( "snd_soundFlyBy2" ) ) ) {
		return;
	}
	const idVec3 start	= driver.GetPhysics( )->GetOrigin( );
	idAngles	 angles = ride.GetAxis( ).ToAngles( );
	angles.roll			= 0;
	const idMat3 axis	= angles.ToMat3( );
	const idVec3 end	= start + velocity * 1.2f - axis[ 1 ] * ( 200.0f * gameLocal.random.CRandomFloat( ) );
	trace_t		 wall;
	gameLocal.TracePoint( &ride, wall, start, end, MASK_SHOT_RENDERMODEL, &ride );
	if ( wall.fraction <= 0 || wall.fraction >= 0.99f || wall.c.normal.z >= 0.5f ||
		 axis[ 0 ] * wall.c.normal >= -0.5f ) {
		return;
	}
	driver.spawnArgs.SetInt( "flybySoundArchitectureDebounce",
							 gameLocal.time + 1000 + gameLocal.random.RandomInt( 1001 ) );
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( !world ) {
		return;
	}
	const char				*key	   = FlyBySound( ride.spawnArgs );
	idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
	const soundShaderParms_t overrides = { };
	emitter->UpdateEmitter( wall.endpos, 0, &overrides );
	const int length =
		emitter->StartSound( declManager->FindSound( ride.spawnArgs.GetString( key ) ), SND_CHANNEL_ANY );
	emitter->Free( false );
	if ( ride.spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "flyby %d %s %s length=%d at=%s\n", gameLocal.time, ride.GetName( ), key, length,
						  wall.endpos.ToString( 1 ) );
	}
}

// Academy SP PM_SetVehicleAngles and ProcessOrientCommands. Strafe rams
// already consumed their tick before this ordinary steering phase.
void jkxMount::SetVehicleAngles( const idVec3 &normal, bool flying, float yaw, bool sliding ) {
	if ( flying ) {
		viewAngles.yaw = idMath::AngleNormalize180( viewAngles.yaw + spawnArgs.GetFloat( "speederYawDelta" ) );
	} else {
		const float delta = idMath::AngleNormalize180( yaw - viewAngles.yaw );
		const float spin  = idMath::ClampFloat( -15.0f, 15.0f, delta );
		if ( spawnArgs.GetFloat( "speederYawDelta" ) != spin ) {
			spawnArgs.SetFloat( "speederYawDelta", spin );
		}
		viewAngles.yaw = yaw;
	}
	const float rollLimit  = spawnArgs.GetFloat( "veh_rollLimit" );
	const float pitchLimit = spawnArgs.GetFloat( "veh_pitchLimit" );
	if ( spawnArgs.GetFloat( "veh_bankingSpeed" ) > 0 && ( rollLimit > 0 || pitchLimit > 0 ) ) {
		const idMat3 level = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
		float		 roll  = 0;
		float		 pitch = 0;
		if ( flying ) {
			pitch = Max( -15.0f, viewAngles.pitch - 1.0f );
		} else {
			// Express the support plane in the vehicle yaw frame.
			const idVec3 local = normal * level.Transpose( );
			const float	 slope = RAD2DEG( idMath::ACos( idMath::ClampFloat( -1, 1, local.z ) ) );
			idVec2		 downhill( local.x, local.y );
			if ( downhill.LengthSqr( ) > 0 ) {
				downhill.Normalize( );
				pitch = downhill.x * slope;
				roll  = ( 1 - idMath::Fabs( downhill.x ) ) * slope * ( downhill.y > 0 ? -1 : 1 );
			}
			pitch = idMath::ClampFloat( viewAngles.pitch - 10, viewAngles.pitch + 10, pitch );
		}
		const float maximum	   = spawnArgs.GetFloat( gameLocal.time < turboTime ? "veh_turboSpeed" : "veh_speedMax" );
		const float rightSpeed = -( physicsObj.GetLinearVelocity( ) * level[ 1 ] );
		viewAngles.roll		   = jkx::VehicleBankRoll( roll, rightSpeed, maximum, rollLimit, sliding );
		viewAngles.pitch	   = idMath::ClampFloat( -pitchLimit, pitchLimit, pitch );
		if ( spawnArgs.GetBool( "trace_vehicle" ) &&
			 ( flying || idMath::Fabs( viewAngles.pitch ) > 0.1f || idMath::Fabs( viewAngles.roll ) > 0.1f ) ) {
			gameLocal.Printf( "bank %d %s flying=%d yaw=%.1f pitch=%.1f roll=%.1f side=%.1f\n", gameLocal.time,
							  GetName( ), flying, viewAngles.yaw, viewAngles.pitch, viewAngles.roll, rightSpeed );
		}
	}
	viewAxis = viewAngles.ToMat3( );
}

// SP SpeederNPC.cpp and g_active.cpp. Signed frames preserve the direction through collision.
bool jkxMount::StartStrafeRam( bool right ) {
	const idVec3 velocity  = physicsObj.GetLinearVelocity( );
	const float	 magnitude = velocity.Length( );
	if ( !HasDrivers( ) || spawnArgs.GetInt( "ramFrames" ) || !jkx::CanStrafeRam( 0, magnitude ) ||
		 idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	spawnArgs.SetVector( "ramVelocity", velocity + viewAxis[ 1 ] * ( right ? -magnitude : magnitude ) );
	spawnArgs.SetInt( "ramFrames", right ? 8 : -8 );
	spawnArgs.Delete( "ramVictim" );
	if ( gameLocal.time > spawnArgs.GetInt( "vehSoundDebounce" ) && !gameLocal.random.RandomInt( 2 ) ) {
		VehicleShiftSound( *this );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "ram %d %s right=%d speed=%.1f\n", gameLocal.time, GetName( ), right, magnitude );
	}
	return true;
}

bool jkxMount::StrafeRam( int rightMove, bool flying ) {
	if ( !spawnArgs.GetInt( "ramFrames" ) && !flying ) {
		const int start = spawnArgs.GetInt( "strafeTime" );
		if ( rightMove && !start ) {
			spawnArgs.SetInt( "strafeTime", rightMove > 0 ? gameLocal.time : -gameLocal.time );
		} else if ( !rightMove && start ) {
			spawnArgs.Delete( "strafeTime" );
			if ( jkx::CanStrafeRam( gameLocal.time - idMath::Abs( start ),
									physicsObj.GetLinearVelocity( ).Length( ) ) ) {
				StartStrafeRam( start > 0 );
			}
		}
	}
	const int frames = spawnArgs.GetInt( "ramFrames" );
	if ( !frames ) {
		return false;
	}
	const int sign = frames > 0 ? 1 : -1;
	const int left = idMath::Abs( frames ) - 1;
	viewAngles.roll += sign * ( left < 4 ? -8.0f : 8.0f );
	viewAxis = viewAngles.ToMat3( );
	physicsObj.SetLinearVelocity( spawnArgs.GetVector( "ramVelocity" ) );

	return true;
}

void jkxMount::SaberDamageJK3( idActor &attacker, const idVec3 &dir, const char *damageDefName, float scale,
							   int location, bool thrown ) {
	const bool eligible = fl.takedamage && health > 0 && !vfl.dead && !vfl.godmode &&
						  !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) &&
						  !EventIsPosted( &EV_MountDeathUpdate );
	const int  before	= health;
	const int  shields	= shieldHealth.GetCurrentValue( gameLocal.time );
	Damage( &attacker, &attacker, dir, damageDefName, scale, location );
	const bool uncontrolled = spawnArgs.FindKey( "outOfControlVelocity" ) != NULL;
	if ( !eligible || ( before <= health && shields <= shieldHealth.GetCurrentValue( gameLocal.time ) ) ||
		 !jkx::CanCutSpeeder( speed, uncontrolled, thrown, 0 ) ||
		 ( thrown && !jkx::CanCutSpeeder( speed, uncontrolled, true, gameLocal.random.RandomInt( 31 ) ) ) ) {
		return;
	}

	// G_Damage launches the cut piece with the original velocity, while
	// the remaining hull accelerates and loses steering for ten seconds.
	const idVec3 incoming  = physicsObj.GetLinearVelocity( );
	const float	 maximum   = spawnArgs.GetFloat( "veh_speedMax" );
	idVec3		 direction = incoming;
	const float	 magnitude = direction.Normalize( );
	const idVec3 crash =
		jkx::BoostBrokenSpeeder( magnitude, maximum, direction.z ) ? direction * ( maximum * 1.25f ) : incoming * 1.25f;
	spawnArgs.SetVector( "outOfControlVelocity", crash );
	spawnArgs.SetBool( "vehSpinning", true );
	spawnArgs.SetBool( "inactive", true );
	health		  = 0;
	fl.takedamage = false;
	CancelEvents( &EV_MountDeathUpdate );
	PostEventMS( &EV_MountDeathUpdate, 10000, &attacker, &attacker, before, dir, location );
	if ( !thrown && !attacker.IsInVehicle( ) && attacker.IsType( idPlayer::Type ) ) {
		jkx::StartSpeederRollJK3( static_cast<idPlayer &>( attacker ) );
	}
	idActor *pilot = GetPosition( 0 )->GetDriver( );
	if ( pilot && !pilot->IsType( idPlayer::Type ) && pilot->spawnArgs.FindKey( "snd_falling" ) ) {
		pilot->StartSound( "snd_falling", SND_CHANNEL_VOICE, 0, false, NULL );
	}
	jkxSeveredLimb::DetachSpeederFront( *this, incoming );
}

bool jkxMount::Collide( const trace_t &collision, const idVec3 &velocity ) {
	if ( spawnArgs.GetBool( "trace_vehicle" ) && collision.c.entityNum < ENTITYNUM_WORLD ) {
		const idEntity *other = gameLocal.entities[ collision.c.entityNum ];
		if ( other && other->IsType( jkxMount::Type ) ) {
			gameLocal.Printf( "trafficContact %d %s %s\n", gameLocal.time, GetName( ), other->GetName( ) );
		}
	}
	// Use actual momentum entering the native physics step. A throttle command
	// held against a wall cannot generate a new high speed impact every tick.
	const bool uncontrolled = spawnArgs.FindKey( "outOfControlVelocity" ) != NULL;
	const bool spinning		= uncontrolled && spawnArgs.GetBool( "vehSpinning" );
	if ( collision.c.entityNum == ENTITYNUM_WORLD && ( HasDrivers( ) || uncontrolled ) && ( health > 0 || spinning ) &&
		 !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		const float closing	  = -( approachVelocity * collision.c.normal );
		const float vehSpeed  = approachVelocity.Length( );
		const float magnitude = vehSpeed * spawnArgs.GetFloat( "veh_mass" ) / 50.0f;
		if ( closing > 0 && magnitude >= 80.0f && gameLocal.time > spawnArgs.GetInt( "impactDebounce" ) ) {
			spawnArgs.SetInt( "impactDebounce", gameLocal.time + 200 );
			idActor	   *pilot	   = GetPosition( 0 )->GetDriver( );
			const bool	player	   = pilot && pilot->IsType( idPlayer::Type );
			const bool	turbo	   = gameLocal.time < turboTime;
			const float hitPercent = closing / vehSpeed;
			const float toughness  = spawnArgs.GetFloat( "veh_toughness" ) * ( uncontrolled ? 0.01f
																			   : player		? 1.5f
																							: 1.0f );
			float		damage = jkx::SpeederImpact( magnitude, hitPercent, collision.c.normal.z, toughness, turbo );
			if ( !uncontrolled && hitPercent > 0.9f && vehSpeed > 300 &&
				 gameLocal.time - spawnArgs.GetInt( "lastImpact" ) > 2000 ) {
				spawnArgs.SetInt( "lastImpact", gameLocal.time );
				idPlayer *local = gameLocal.GetLocalPlayer( );
				if ( player ? ( hitPercent > 0.99f && vehSpeed > 1000 && !gameLocal.random.RandomInt( 31 ) ) ||
								  ( hitPercent > 0.999f && turbo )
							: local && local->IsInVehicle( ) &&
								  ( local->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) < 800 &&
								  ( turbo || !gameLocal.random.RandomInt( 2 ) || hitPercent > 0.999f ) ) {
					damage = 100000;
				}
			}
			if ( damage > 10 ) {
				spawnArgs.SetBool( "vehCrashing", true );
			}
			if ( damage >= 1 ) {
				const bool impactDie =
					uncontrolled && ( hitPercent > 0.5f || collision.c.normal.z < 0.5f || approachVelocity.z < -50.0f );
				Damage( gameLocal.world, gameLocal.world, collision.c.normal, "damage_moverCrush", damage,
						INVALID_JOINT );
				if ( impactDie && health <= 0 ) {
					CancelEvents( &EV_MountDeathUpdate );
					PostEventMS( &EV_MountDeathUpdate, 0, gameLocal.world, gameLocal.world, int( damage ),
								 collision.c.normal, INVALID_JOINT );
				}
				if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
					gameLocal.Printf( "impact %d %s speed=%.1f hit=%.3f damage=%d health=%d\n", gameLocal.time,
									  GetName( ), vehSpeed, hitPercent, int( damage ), health );
				}
			}
		}
		return false;
	}
	const int frames = spawnArgs.GetInt( "ramFrames" );
	idEntity *hit	 = gameLocal.entities[ collision.c.entityNum ];
	if ( frames && hit && hit->IsType( jkxMount::Type ) && hit->health > 0 &&
		 !idStr::Icmp( spawnArgs.GetString( "sourceBlock" ), hit->spawnArgs.GetString( "sourceBlock" ) ) &&
		 spawnArgs.GetInt( "ramVictim" ) != gameLocal.GetSpawnId( hit ) ) {
		jkxMount *victim = static_cast<jkxMount *>( hit );
		idVec3	  toward = victim->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( );
		toward.Normalize( );
		const idVec3 side = victim->viewAngles.ToForward( ).Cross( idVec3( 0, 0, 1 ) );
		if ( idMath::Fabs( toward * side ) > 0.25f ) {
			spawnArgs.SetInt( "ramVictim", gameLocal.GetSpawnId( hit ) );
			victim->GetPhysics( )->SetLinearVelocity( victim->GetPhysics( )->GetLinearVelocity( ) +
													  side * ( frames > 0 ? 250.0f : -250.0f ) );
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "ramHit %d %s victim=%s\n", gameLocal.time, GetName( ), hit->GetName( ) );
			}
		}
	}
	return rvVehicleAnimated::Collide( collision, velocity );
}
