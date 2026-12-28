// Copyright (C) 2026 JKX
void jkxMultiplayerPlayer::ResetSiegeStatsJK3MP( ) {
	nextSiegeStats		= 0;
	siegeSnapshotWeapon = -1;
	for ( jkx::siegeStatsJK3MP_t &sample : siegeStats ) {
		sample = { };
	}
}

bool jkxMultiplayerPlayer::SiegeStatViewerJK3MP( ) const {
	const int side = team == TEAM_MARINE ? 1 : team == TEAM_STROGG ? 2 : 0;
	return jkx::SiegeJK3MP( ) && jkx::ActiveSiegeOwnerJK3MP( *this ) &&
		   jkx::SiegeStatsViewerJK3MP( side, spawnArgs.GetInt( "siege_class_side" ),
									   spawnArgs.GetBool( "siege_stat_viewer" ) );
}

bool jkxMultiplayerPlayer::SiegeStatPeerJK3MP( const jkxMultiplayerPlayer &target ) const {
	return jkx::SiegeStatsPeerJK3MP( this == &target, target.spectating, team == target.team,
									 GetInstance( ) == target.GetInstance( ) );
}

int jkxMultiplayerPlayer::SiegeWeaponJK3MP( ) const {
	// Match currentState.weapon even while the local weapon thread is still switching.
	return gameLocal.isClient ? siegeSnapshotWeapon : GetCurrentWeapon( );
}

int jkxMultiplayerPlayer::SiegeAmmoMaximumJK3MP( ) const {
	return jkx::ArenaAmmoLimit( SiegeWeaponJK3MP( ), 0 ) * ( spawnArgs.GetBool( "siege_double_ammo" ) ? 2 : 1 );
}

// Each sxd entry carries health, maximum and reserve. Bind both ends to
// their current spawn and life so a delayed reliable cannot follow slot reuse.
static constexpr int siegeEntryBytes = 5 * 4;

void jkxMultiplayerPlayer::UpdateSiegeStatsJK3MP( ) {
	if ( !gameLocal.isServer || !SiegeStatViewerJK3MP( ) ||
		 !jkx::SiegeStatsDueJK3MP( gameLocal.time, nextSiegeStats ) ) {
		return;
	}
	byte	 data[ 9 + MAX_CLIENTS * siegeEntryBytes ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_SIEGE_STATS );
	msg.WriteLong( gameLocal.GetSpawnId( this ) );
	msg.WriteLong( predicted.life );
	// G_SiegeClientExData tests the two origins. The snapshot's team
	// exemption would disclose everyone on the side through closed portals.
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( GetPhysics( )->GetOrigin( ) );
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		const idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) ) {
			continue;
		}
		const jkxMultiplayerPlayer &target = static_cast<const jkxMultiplayerPlayer &>( *entity );
		if ( !SiegeStatPeerJK3MP( target ) || !gameLocal.pvs.InCurrentPVS( pvs, target.GetPhysics( )->GetOrigin( ) ) ) {
			continue;
		}
		msg.WriteLong( gameLocal.GetSpawnId( &target ) );
		msg.WriteLong( target.predicted.life );
		msg.WriteLong( target.health );
		msg.WriteLong( target.inventory.maxHealth );
		msg.WriteLong( target.SiegeAmmoMaximumJK3MP( ) ? target.WeaponReserve( target.GetCurrentWeapon( ) ) : 0 );
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( msg.GetSize( ) == 9 ) {
		return;
	}
	networkSystem->ServerSendReliableMessage( entityNumber, msg );
	// The engine records the route but skips the listen client's socket.
	if ( entityNumber == gameLocal.localClientNum ) {
		msg.BeginReading( );
		msg.ReadByte( );
		ReadSiegeStatsJK3MP( msg );
	}
}

jkxMultiplayerPlayer *jkxMultiplayerPlayer::SiegeStatsPlayerJK3MP( int spawn, int life ) {
	const int slot	 = spawn & ( MAX_GENTITIES - 1 );
	idEntity *entity = slot < MAX_CLIENTS ? gameLocal.entities[ slot ] : NULL;
	if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) || gameLocal.GetSpawnId( entity ) != spawn ) {
		return NULL;
	}
	jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( entity );
	return player->predicted.life == life ? player : NULL;
}

void jkxMultiplayerPlayer::ReadSiegeStatsJK3MP( const idBitMsg &msg ) {
	const int bytes = msg.GetRemainingData( ) - 8;
	if ( bytes <= 0 || bytes % siegeEntryBytes || bytes > MAX_CLIENTS * siegeEntryBytes ) {
		msg.MarkReadOverflowed( );
		return;
	}
	const int			  spawn	 = msg.ReadLong( );
	const int			  life	 = msg.ReadLong( );
	jkxMultiplayerPlayer *viewer = SiegeStatsPlayerJK3MP( spawn, life );
	if ( !viewer || viewer != gameLocal.GetLocalPlayer( ) || !viewer->SiegeStatViewerJK3MP( ) ) {
		return;
	}
	for ( int i = 0; i < bytes / siegeEntryBytes; i++ ) {
		jkx::siegeStatsJK3MP_t sample;
		sample.spawn					   = msg.ReadLong( );
		sample.life						   = msg.ReadLong( );
		sample.health					   = msg.ReadLong( );
		sample.maximum					   = msg.ReadLong( );
		sample.ammo						   = msg.ReadLong( );
		const jkxMultiplayerPlayer *target = SiegeStatsPlayerJK3MP( sample.spawn, sample.life );
		if ( target && viewer->SiegeStatPeerJK3MP( *target ) ) {
			sample.Receive( gameLocal.time, target->SiegeWeaponJK3MP( ), target->SiegeAmmoMaximumJK3MP( ) );
			viewer->siegeStats[ target->entityNumber ] = sample;
		}
	}
}

bool jkxMultiplayerPlayer::SiegeBarsJK3MP( const jkxMultiplayerPlayer &target, float &healthWidth,
										   float &ammoWidth ) const {
	if ( !SiegeStatViewerJK3MP( ) || !SiegeStatPeerJK3MP( target ) || target.health <= 0 || target.entityNumber < 0 ||
		 target.entityNumber >= MAX_CLIENTS ) {
		return false;
	}
	const jkx::siegeStatsJK3MP_t &sample = siegeStats[ target.entityNumber ];
	const int					  slot	 = target.SiegeWeaponJK3MP( );
	if ( !sample.Current( gameLocal.time, gameLocal.GetSpawnId( &target ), target.predicted.life, slot ) ) {
		return false;
	}
	healthWidth = jkx::SiegeBarWidthJK3MP( sample.health, sample.maximum );
	// The Academy sidearm shares blaster reserves but costs nothing in either mode.
	ammoWidth = jkx::SiegeBarWidthJK3MP( sample.ammo, slot == 0 ? 0 : target.SiegeAmmoMaximumJK3MP( ) );
	return true;
}
