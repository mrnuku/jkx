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

bool jkxMount::Collide( const trace_t &collision, const idVec3 &velocity ) {
	// Use actual momentum entering the native physics step. A throttle command
	// held against a wall cannot generate a new high speed impact every tick.
	if ( collision.c.entityNum == ENTITYNUM_WORLD && HasDrivers( ) && health > 0 &&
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
			const float toughness  = spawnArgs.GetFloat( "veh_toughness" ) * ( player ? 1.5f : 1.0f );
			float		damage = jkx::SpeederImpact( magnitude, hitPercent, collision.c.normal.z, toughness, turbo );
			if ( hitPercent > 0.9f && vehSpeed > 300 && gameLocal.time - spawnArgs.GetInt( "lastImpact" ) > 2000 ) {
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
				Damage( gameLocal.world, gameLocal.world, collision.c.normal, "damage_moverCrush", damage,
						INVALID_JOINT );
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
