// Copyright (C) 2026 JKX
// The projectile snapshot carries a unit vector and the time and origin
// of the new leg. Non-synchronized projectiles otherwise fly at the
// definition's speed, even after an owner has boosted their own shot.
static void SendMissileSpeedMP( const jkx::missileSpeedMP_t &entry, const idEntity &source,
								const idMessageSender *sender ) {
	byte	 buffer[ MAX_GAME_MESSAGE_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( gameLocal.world ), 32 );
	static_assert( idWorldspawn::EVENT_MISSILE_GRAVITY_SPEED < 256 );
	msg.WriteByte( entry.shrapnelGravity ? idWorldspawn::EVENT_MISSILE_GRAVITY_SPEED
										 : idWorldspawn::EVENT_MISSILE_SPEED );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 12, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteLong( entry.spawnId );
	msg.WriteLong( entry.time );
	msg.WriteFloat( entry.speed );
	if ( sender ) {
		sender->Send( msg );
	} else {
		gameLocal.ServerSendInstanceReliableMessageExcluding( &source, -1, msg );
	}
}

void idWorldspawn::SetMissileSpeedMP( const idEntity &missile, float speed ) {
	if ( !missileSpeeds.Num( ) ) {
		missileSpeeds.SetNum( MAX_GENTITIES );
	}
	jkx::missileSpeedMP_t &entry = missileSpeeds[ missile.entityNumber ];
	// Force can also change the speed of a linear pellet. Only a
	// G_BounceMissile shrapnel reflection transitions it to TR_GRAVITY.
	const bool gravity =
		missile.spawnArgs.GetBool( "flechette_pellet" ) && missile.GetPhysics( )->GetGravity( ).z < 0.0f;
	entry = { gameLocal.GetSpawnId( &missile ), gameLocal.time, speed, gravity };
	SendMissileSpeedMP( entry, missile, NULL );
}

void idWorldspawn::SendMissileSpeedsMP( const idMessageSender &sender, int clientNum ) const {
	if ( !missileSpeeds.Num( ) ) {
		return;
	}
	const idPlayer *viewer = clientNum >= 0 && clientNum < MAX_CLIENTS ? gameLocal.GetClientByNum( clientNum ) : NULL;
	for ( int i = MAX_CLIENTS; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		const jkx::missileSpeedMP_t &entry	= missileSpeeds[ i ];
		const idEntity				*entity = gameLocal.entities[ i ];
		if ( entry.speed > 0 && entity && entry.spawnId == gameLocal.GetSpawnId( entity ) &&
			 ( !viewer || viewer->GetInstance( ) == entity->GetInstance( ) ) && entity->IsType( idProjectile::Type ) &&
			 static_cast<const idProjectile *>( entity )->IsMovingMissile( ) ) {
			SendMissileSpeedMP( entry, *entity, &sender );
		}
	}
}

void idWorldspawn::ReceiveMissileSpeedMP( const idBitMsg &msg, bool shrapnelGravity ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( !gameLocal.isClient || this != gameLocal.world || msg.GetRemainingReadBits( ) != 96 ||
		 ( variant != jkx::gameVariant_t::JK2MP && variant != jkx::gameVariant_t::JK3MP ) ) {
		return;
	}
	const jkx::missileSpeedMP_t entry = { msg.ReadLong( ), msg.ReadLong( ), msg.ReadFloat( ), shrapnelGravity };
	const int					slot  = entry.spawnId & ( MAX_GENTITIES - 1 );
	if ( slot < MAX_CLIENTS || slot >= ENTITYNUM_MAX_NORMAL ||
		 !( entry.speed > 0 && entry.speed < idMath::INFINITY ) ) {
		return;
	}
	if ( !missileSpeeds.Num( ) ) {
		missileSpeeds.SetNum( MAX_GENTITIES );
	}
	if ( missileSpeeds[ slot ].spawnId == entry.spawnId && missileSpeeds[ slot ].time > entry.time ) {
		return;
	}
	missileSpeeds[ slot ] = entry;
	idEntity *entity	  = gameLocal.entities[ slot ];
	if ( entity && gameLocal.GetSpawnId( entity ) == entry.spawnId && entity->IsType( idProjectile::Type ) ) {
		static_cast<idProjectile *>( entity )->RestoreForceMissileMP( );
	}
}

jkx::missileSpeedMP_t idWorldspawn::MissileSpeedMP( int spawnId, int launchTime ) const {
	if ( !missileSpeeds.Num( ) ) {
		return { };
	}
	const jkx::missileSpeedMP_t &entry = missileSpeeds[ spawnId & ( MAX_GENTITIES - 1 ) ];
	return entry.ForLaunch( spawnId, launchTime );
}
