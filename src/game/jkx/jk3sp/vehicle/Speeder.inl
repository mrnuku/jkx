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
