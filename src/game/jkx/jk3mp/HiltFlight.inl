// Copyright (C) 2026 JKX

static bool PartialSaberJK3MP( const idDict &args, const idDict *primary ) {
	return ( ( primary && primary->GetInt( "numBlades", "1" ) > 1 ) || *args.GetString( "sab_secondary" ) ) &&
		   !( args.GetInt( "sab_mask1" ) & 2 ) && !args.GetInt( "sab_mask2" );
}

static void FlightHiltSoundJK3MP( idPlayer &actor, idEntity &part, bool activate ) {
	const char *key = activate ? "soundOn" : "soundOff";
	for ( int i = 0; i < 2; ++i ) {
		const idDict *def = jkx::SaberDefinition( actor.spawnArgs.GetString( i ? "sab_secondary" : "sab_primary" ) );
		if ( def && *def->GetString( key ) ) {
			( i ? actor : part )
				.StartSoundShader( declManager->FindSound( def->GetString( key ) ), SND_CHANNEL_BODY, 0, true, NULL );
		}
	}
}

bool jkxMultiplayerPlayer::SmashThrownSaberJK3MP( idActor &attacker, int damage, bool extraDefense ) {
	return jkx::SmashHiltJK3MP( damage, extraDefense ) && DeflectHiltJK3MP( attacker );
}

bool jkxMultiplayerPlayer::DeflectHiltJK3MP( idActor &defender ) {
	jkx::saberFlight_t &flight = predicted.flight;
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || !flight.rank ||
		 !spawnArgs.GetBool( "saber_active", "1" ) || !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ||
		 static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Paired( ) ) {
		return false;
	}
	const int	   now		= gameLocal.time;
	const idAngles angles	= jkx::FlyingHiltAngles( !SpinningHiltMP( ), viewAngles.ToForward( ), flight.yaw, 800.0f,
													 now - flight.launchTime );
	idVec3		   velocity = flight.velocity;
	if ( defender.IsType( jkxNPC::Type ) ) {
		idVec3 eye;
		idMat3 axis;
		defender.GetViewPos( eye, axis );
		velocity = axis[ 0 ] * 200.0f;
	} else if ( &defender != this && defender.IsType( idPlayer::Type ) ) {
		velocity = static_cast<idPlayer &>( defender ).viewAngles.ToForward( ) * 200.0f;
	}
	jkxDeadSaber *part = jkxDeadSaber::MakeDeadSaber( *this, flight.position, velocity, angles, true );
	if ( !part ) {
		return false;
	}
	downedSaber		 = part;
	retrieveAfter	 = now + jkx::SABER_RETRIEVE_DELAY;
	flight.velocity	 = velocity;
	flight.returning = false;
	flight.turnTime	 = 0;
	spawnArgs.SetBool( "saber_active", false );
	jkxSaberMoveController::UpdateFlightGuardMP( *this, flight.position, false );
	FlightHiltSoundJK3MP( *this, *part, false );
	return true;
}

// saberKnockOutOfHand uses the current stored base, avoiding a second
// skeleton reconstruction. The caller supplies the blade sampled this frame.
bool jkxMultiplayerPlayer::KnockSaberOutJK3MP( const idVec3 &base, const idVec3 &velocity, bool duelLoss ) {
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating || !weapon ||
		 !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return false;
	}
	const jkxSaberMoveController &moves	  = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
	const idDict				 *primary = jkx::SaberDefinition( spawnArgs.GetString( "sab_primary" ) );
	const int					  now	  = gameLocal.time;
	if ( !jkx::SaberDisarmMP( predicted.flight.rank != 0, moves.Paired( ),
							  primary && primary->GetBool( "disarmable", "1" ), moves.LockWeaponUntil( ), now,
							  duelLoss ) ) {
		return false;
	}
	downedSaber = jkxDeadSaber::MakeDeadSaber( *this, base, velocity, idAngles( 0, viewAngles.yaw, 0 ), true );
	if ( !downedSaber.GetEntity( ) ) {
		return false;
	}
	// A disarm requires no throw rank or payment. The existing downed
	// hilt owns physics until an attack or the automatic retrieval.
	jkx::saberFlight_t &flight = predicted.flight;
	flight					   = jkx::saberFlight_t( );
	flight.rank				   = Max( 1, ForceRank( "saber_throw" ) );
	flight.launchRank		   = flight.rank;
	flight.launchTime		   = now;
	flight.launchPosition	   = base;
	flight.position			   = base;
	flight.velocity			   = velocity;
	flight.yaw				   = viewAngles.yaw;
	retrieveAfter			   = now + jkx::SABER_RETRIEVE_DELAY;
	spawnArgs.SetBool( "saber_active", false );
	FlightHiltSoundJK3MP( *this, *downedSaber.GetEntity( ), false );
	return true;
}
