#include "../../../Game_local.h"
#include "RailTrack.h"
#include "RailMover.h"
#include "RailPolicy.h"

CLASS_DECLARATION( idEntity, jkxRailTrack )
EVENT( EV_PostSpawn, jkxRailTrack::Event_Initialize )
END_CLASS

void idEntity::Event_RailCenter( const char *track, float locked ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::GAME_JK3 ) {
		return;
	}
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity && entity->IsType( jkxRailTrack::Type ) && entity->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( entity->spawnArgs.GetString( "source_targetname" ), track ) ) {
			static_cast<jkxRailTrack *>( entity )->LockCenter( locked != 0 );
			return;
		}
	}
	gameLocal.Warning( "Unresolved rail track '%s' on '%s'", track, GetName( ) );
}

void jkxRailTrack::LockCenter( bool locked ) {
	centerLocked = locked;
	gameLocal.DPrintf( "JKX_RAIL_LOCK track=%s locked=%d time=%d\n", GetName( ), locked, gameLocal.time );
}

bool jkxRailTrack::Setup( ) {
	const int angle = spawnArgs.GetInt( "rail_angle" );
	heightAxis		= angle == 90 || angle == 270 ? 1 : 0;
	widthAxis		= 1 - heightAxis;
	grid			= spawnArgs.GetInt( "radius" );
	if ( !grid ) {
		grid = 1;
	}
	speed	 = spawnArgs.GetInt( "speed" );
	attempts = spawnArgs.GetInt( "count" );
	if ( !attempts ) {
		attempts = 3;
	}
	if ( speed <= 0 || grid < 1 || attempts < 0 || !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		return false;
	}
	idVec3 mins = spawnArgs.GetVector( "rail_mins" );
	idVec3 maxs = spawnArgs.GetVector( "rail_maxs" );
	// Raven computes travel time from the unsnapped length but allocates cells on a snapped grid.
	const float unitsPerMsec = float( speed ) * grid / 1000;
	travelTime				 = int( ( maxs[ heightAxis ] - mins[ heightAxis ] ) / unitsPerMsec );
	updateDelay				 = 1000 / speed;
	direction				 = idAngles( 0, angle, 0 ).ToForward( );
	direction.Normalize( );
	for ( int i = 0; i < 2; ++i ) {
		mins[ i ] = jkx::RailSnap( int( mins[ i ] ), grid );
		maxs[ i ] = jkx::RailSnap( int( maxs[ i ] ), grid );
	}
	rows   = int( maxs[ heightAxis ] - mins[ heightAxis ] ) / grid;
	cols   = int( maxs[ widthAxis ] - mins[ widthAxis ] ) / grid;
	center = ( mins[ widthAxis ] + maxs[ widthAxis ] ) * 0.5f;
	bottom = mins;
	if ( angle == 180 || angle == 270 ) {
		bottom[ heightAxis ] = maxs[ heightAxis ];
	}
	bottom.z = 0;
	return rows > 0 && rows < 96 && cols > 0 && cols < 32 && travelTime > 0;
}

void jkxRailTrack::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::GAME_JK3 || !Setup( ) ) {
		gameLocal.Warning( "Invalid rail track '%s'", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	spawnTime		= gameLocal.time;
	fl.neverDormant = true;
	PostEventMS( &EV_PostSpawn, 0 );
}

idEntity *jkxRailTrack::FindLane( const char *target ) const {
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *lane = gameLocal.entities[ i ];
		if ( lane && lane->GetInstance( ) == GetInstance( ) && lane->GetGameTitle( ) == jkx::GAME_JK3 &&
			 !idStr::Icmp( lane->spawnArgs.GetString( "source_classname" ), "rail_lane" ) &&
			 !idStr::Icmp( lane->spawnArgs.GetString( "source_targetname" ), target ) &&
			 !idStr::Icmp( lane->spawnArgs.GetString( "source_target" ),
						   spawnArgs.GetString( "source_targetname" ) ) ) {
			return lane;
		}
	}
	return NULL;
}

void jkxRailTrack::Event_Initialize( ) {
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( jkxRailMover::Type ) || entity->GetInstance( ) != GetInstance( ) ||
			 entity->GetGameTitle( ) != jkx::GAME_JK3 ) {
			continue;
		}
		const char *target = entity->spawnArgs.GetString( "source_target" );
		if ( !idStr::Icmp( target, spawnArgs.GetString( "source_targetname" ) ) ) {
			Register( *entity, NULL );
		} else if ( target[ 0 ] ) {
			const idEntity *lane = FindLane( target );
			if ( lane ) {
				Register( *entity, lane );
			}
		}
	}
	if ( movers.Num( ) ) {
		BecomeActive( TH_THINK );
	}
}

void jkxRailTrack::Register( idEntity &entity, const idEntity *lane ) {
	int first = 0;
	int stop  = cols;
	if ( lane ) {
		const idVec3 mins = lane->spawnArgs.GetVector( "rail_mins" );
		const idVec3 maxs = lane->spawnArgs.GetVector( "rail_maxs" );
		first			  = int( ( jkx::RailSnap( int( mins[ widthAxis ] ), grid ) - bottom[ widthAxis ] ) / grid );
		stop =
			int( ( jkx::RailSnap( int( maxs[ widthAxis ] ), grid ) - bottom[ widthAxis ] - 0.5f * grid ) / grid ) + 1;
	}
	if ( first < 0 || stop > cols || first >= stop ) {
		gameLocal.Warning( "Invalid rail lane for '%s'", entity.GetName( ) );
		return;
	}
	const idVec3 mins  = entity.spawnArgs.GetVector( "rail_mins" );
	const idVec3 maxs  = entity.spawnArgs.GetVector( "rail_maxs" );
	railMover_t &mover = movers.Alloc( );
	mover.entity	   = &entity;
	mover.offset	   = ( mins + maxs ) * 0.5f;
	mover.offset.z	   = 0;
	mover.firstColumn  = first;
	mover.stopColumn   = stop;
	mover.width	 = idMath::ClampInt( 1, stop - first, int( ( maxs[ widthAxis ] - mins[ widthAxis ] ) / grid ) + 1 );
	mover.length = idMath::ClampInt( 1, rows, int( ( maxs[ heightAxis ] - mins[ heightAxis ] ) / grid ) + 1 );
	mover.start	 = spawnTime + ( lane ? lane->spawnArgs : spawnArgs ).GetInt( "delay" );
	mover.lane	 = lane != NULL;
	mover.center = ( entity.spawnArgs.GetInt( "source_spawnflags" ) & 1 ) != 0;
	mover.soundPlayed = false;
}

void jkxRailTrack::Update( ) {
	nextUpdate = gameLocal.time + updateDelay;
	for ( int attempt = 0; attempt < attempts; ++attempt ) {
		railMover_t &mover	= movers[ gameLocal.random.RandomInt( movers.Num( ) ) ];
		idEntity	*entity = mover.entity.GetEntity( );
		if ( !entity || !jkx::RailAvailable( gameLocal.time, entity->GetPhysics( )->GetLinearEndTime( ), mover.start,
											 mover.center, centerLocked ) ) {
			continue;
		}
		int first = mover.firstColumn;
		int stop  = mover.stopColumn - mover.width + 1;
		if ( mover.center && stop != first + 1 ) {
			first = cols / 2 - mover.width / 2;
			stop  = first + 1;
		}
		idStaticList<int, 32> candidates;
		for ( int col = first; col < stop; ++col ) {
			candidates.Append( col );
		}
		while ( candidates.Num( ) > 0 ) {
			const int index		= gameLocal.random.RandomInt( candidates.Num( ) );
			const int col		= candidates[ index ];
			candidates[ index ] = candidates[ candidates.Num( ) - 1 ];
			candidates.SetNum( candidates.Num( ) - 1 );
			// Only the leading row is tested. Reserve the entire footprint until it scrolls past.
			const unsigned int mask = jkx::RailMask( col, mover.width );
			if ( !( cells[ row ] & mask ) ) {
				for ( int offset = 0; offset < mover.length; ++offset ) {
					cells[ ( row + offset ) % rows ] |= mask;
				}
				Pass( mover, col );
				break;
			}
		}
	}
	row										= ( row + 1 ) % rows;
	cells[ jkx::RailEraseRow( row, rows ) ] = 0;
}

void jkxRailTrack::Pass( railMover_t &mover, int col ) {
	idVec3 start = bottom;
	start[ widthAxis ] += ( col + mover.width * 0.5f ) * grid;
	start[ heightAxis ] += ( direction[ heightAxis ] < 0 ? 0.5f : -0.5f ) * mover.length * grid;
	if ( mover.center ) {
		start[ widthAxis ] = center;
		// The authored center adjustment tests the signed delta, not its absolute value.
		const float delta = center - mover.offset[ widthAxis ];
		if ( delta < 0.5f * grid ) {
			start[ widthAxis ] -= delta;
		}
	}
	start -= mover.offset;
	const int	  duration = travelTime + updateDelay * mover.length;
	jkxRailMover *entity   = static_cast<jkxRailMover *>( mover.entity.GetEntity( ) );
	entity->Launch( start, direction * ( float( speed ) * grid ), duration );
	mover.soundPlayed = false;
	gameLocal.DPrintf( "JKX_RAIL_PASS track=%s mover=%s row=%d col=%d width=%d length=%d duration=%d time=%d\n",
					   GetName( ), entity->GetName( ), row, col, mover.width, mover.length, duration, gameLocal.time );
}

void jkxRailTrack::Think( ) {
	if ( movers.Num( ) && gameLocal.time > nextUpdate ) {
		Update( );
	}
	PassingSounds( );
	idEntity::Think( );
}

static const char *PassingSoundKey( bool support, int length ) {
	static const int smallSamples[]	   = { 2, 4, 6, 13, 17 };
	static const int mediumSamples[]   = { 1, 3, 14, 15, 16, 18, 19, 20, 21, 26, 27, 28 };
	static const int largeSamples[]	   = { 5, 10, 11, 12, 22, 23, 29 };
	static const int supportsSamples[] = { 7, 8, 9, 24, 25 };
	if ( support && length > 10 ) {
		return "snd_whoosh_tunnel";
	}
	const int *choices = smallSamples;
	int		   count   = sizeof( smallSamples ) / sizeof( smallSamples[ 0 ] );
	if ( support ) {
		choices = supportsSamples;
		count	= sizeof( supportsSamples ) / sizeof( supportsSamples[ 0 ] );
	} else if ( length > 4 ) {
		choices = largeSamples;
		count	= sizeof( largeSamples ) / sizeof( largeSamples[ 0 ] );
	} else if ( length > 2 ) {
		choices = mediumSamples;
		count	= sizeof( mediumSamples ) / sizeof( mediumSamples[ 0 ] );
	}
	return va( "snd_woosh%d", choices[ gameLocal.random.RandomInt( count ) ] );
}

void jkxRailTrack::PassingSounds( ) {
	// COutside::PointOutside requires an OUTSIDE brush before weather cache initialization.
	// Only initialized maps with no weather markers can use the global outside result.
	const bool		outside = spawnArgs.GetBool( "rail_outside_default" );
	const idPlayer *player	= gameLocal.GetLocalPlayer( );
	if ( !outside || !player ) {
		return;
	}
	const idVec3 origin = player->GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < movers.Num( ); ++i ) {
		railMover_t	   &mover  = movers[ i ];
		const idEntity *entity = mover.entity.GetEntity( );
		if ( !entity ) {
			continue;
		}
		const bool active	 = gameLocal.time < entity->GetPhysics( )->GetLinearEndTime( );
		const bool support	 = mover.center && !mover.lane;
		idVec3	   toMover	 = entity->GetPhysics( )->GetOrigin( ) + mover.offset - origin;
		toMover.z			 = 0;
		const float distance = toMover.Normalize( );
		if ( !jkx::RailPassingSound( outside, active, mover.soundPlayed, support, mover.length, distance,
									 toMover * direction ) ) {
			continue;
		}
		mover.soundPlayed = true;
		const char *key	  = PassingSoundKey( support, mover.length );
		const char *name  = spawnArgs.GetString( key );
		if ( !name[ 0 ] ) {
			gameLocal.Warning( "Rail track '%s' lacks %s", GetName( ), key );
			continue;
		}
		// Supports and tunnels pass directly overhead. Side traffic compresses the audible range quadratically.
		idVec3 position = origin;
		if ( support ) {
			position.z += 50;
		} else {
			const float fraction = distance / 1500;
			position += toMover * ( distance * ( fraction * fraction * 0.6f ) );
		}
		idSoundWorld		*world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
		const idSoundShader *sound = declManager->FindSound( name, false );
		if ( world && sound ) {
			idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
			const soundShaderParms_t overrides = { };
			emitter->UpdateEmitter( position, 0, &overrides );
			emitter->StartSound( sound, SND_CHANNEL_ANY );
			emitter->Free( false );
			gameLocal.DPrintf( "JKX_RAIL_SOUND track=%s mover=%s key=%s\n", GetName( ), entity->GetName( ), key );
		}
	}
}

void jkxRailTrack::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( spawnTime );
	savefile->WriteInt( nextUpdate );
	savefile->WriteInt( row );
	savefile->WriteBool( centerLocked );
	for ( int i = 0; i < rows; ++i ) {
		savefile->WriteInt( cells[ i ] );
	}
	savefile->WriteInt( movers.Num( ) );
	for ( int i = 0; i < movers.Num( ); ++i ) {
		const railMover_t &mover = movers[ i ];
		mover.entity.Save( savefile );
		savefile->WriteVec3( mover.offset );
		savefile->WriteInt( mover.firstColumn );
		savefile->WriteInt( mover.stopColumn );
		savefile->WriteInt( mover.width );
		savefile->WriteInt( mover.length );
		savefile->WriteInt( mover.start );
		savefile->WriteBool( mover.lane );
		savefile->WriteBool( mover.center );
		savefile->WriteBool( mover.soundPlayed );
	}
}

void jkxRailTrack::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( spawnTime );
	savefile->ReadInt( nextUpdate );
	savefile->ReadInt( row );
	savefile->ReadBool( centerLocked );
	if ( !Setup( ) || row < 0 || row >= rows ) {
		savefile->Error( "Invalid rail grid on '%s'", GetName( ) );
		return;
	}
	for ( int i = 0; i < rows; ++i ) {
		int occupied;
		savefile->ReadInt( occupied );
		cells[ i ] = occupied;
	}
	int count;
	savefile->ReadInt( count );
	if ( count < 0 || count > ENTITYNUM_MAX_NORMAL ) {
		savefile->Error( "Invalid rail mover count %d", count );
		return;
	}
	movers.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		railMover_t &mover = movers[ i ];
		mover.entity.Restore( savefile );
		savefile->ReadVec3( mover.offset );
		savefile->ReadInt( mover.firstColumn );
		savefile->ReadInt( mover.stopColumn );
		savefile->ReadInt( mover.width );
		savefile->ReadInt( mover.length );
		savefile->ReadInt( mover.start );
		savefile->ReadBool( mover.lane );
		savefile->ReadBool( mover.center );
		savefile->ReadBool( mover.soundPlayed );
		if ( mover.firstColumn < 0 || mover.stopColumn > cols || mover.width <= 0 ||
			 mover.width > mover.stopColumn - mover.firstColumn || mover.length <= 0 || mover.length > rows ) {
			savefile->Error( "Invalid rail footprint on '%s'", GetName( ) );
			return;
		}
	}
}
