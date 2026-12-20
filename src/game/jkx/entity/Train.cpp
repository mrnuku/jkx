#include "../../Game_local.h"
#include "Train.h"
#include "TrainPolicy.h"

static const idEventDef EV_TrainBeginMoving( "<jkxTrainBeginMoving>", "vd" );

CLASS_DECLARATION( idMover, jkxTrain )
EVENT( EV_PostSpawn, jkxTrain::Event_SetupTrainTargets )
EVENT( EV_Activate, jkxTrain::Event_Activate )
EVENT( EV_ReachedPos, jkxTrain::Event_ReachedTrain )
EVENT( EV_ReachedAng, jkxTrain::Event_EndTurn )
EVENT( EV_TrainBeginMoving, jkxTrain::Event_BeginMoving )
END_CLASS

void jkxTrain::Spawn( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || !spawnArgs.GetString( "source_target" )[ 0 ] ) {
		gameLocal.Warning( "Train '%s' without an initial path_corner", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.neverDormant = true;
	const int flags = spawnArgs.GetInt( "source_spawnflags" );
	damage			= jkx::TrainDamage( flags, spawnArgs.GetInt( "dmg" ) );
	fl.usable		= ( flags & 64 ) && ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 );
	spawnArgs.SetBool( "player_use_brush", fl.usable );
	if ( flags & 128 ) {
		SetInactive( true );
	}
	// Only the detention bay fighter installs func_train_die.
	fl.takedamage = !gameLocal.isMultiplayer && ( flags & 2048 );
	if ( fl.takedamage ) {
		const idTraceModel shotBounds( idBounds( idVec3( -112, -112, -112 ), idVec3( 112, 112, 112 ) ) );
		physicsObj.SetClipModel( new idClipModel( shotBounds ), 1 );
		physicsObj.SetContents( CONTENTS_RENDERMODEL );
	}
	if ( !gameLocal.isClient ) {
		// All path_corner entities must exist before resolving the route.
		PostEventMS( &EV_PostSpawn, 100 );
	}
}

void jkxTrain::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( corners.Num( ) );
	for ( int i = 0; i < corners.Num( ); ++i ) {
		corners[ i ].Save( savefile );
	}
	savefile->WriteInt( nextCorner );
	savefile->WriteBool( closed );
}

void jkxTrain::Restore( idRestoreGame *savefile ) {
	int count;
	savefile->ReadInt( count );
	if ( count < 0 || count > ENTITYNUM_MAX_NORMAL ) {
		savefile->Error( "Invalid train corner count %d", count );
		return;
	}
	corners.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		corners[ i ].Restore( savefile );
	}
	savefile->ReadInt( nextCorner );
	savefile->ReadBool( closed );
}

idEntity *jkxTrain::FindCorner( const char *target ) const {
	if ( target[ 0 ] ) {
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *candidate = gameLocal.entities[ i ];
			if ( candidate && candidate->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( candidate->spawnArgs.GetString( "source_targetname" ), target ) &&
				 !idStr::Icmp( candidate->spawnArgs.GetString( "source_classname" ), "path_corner" ) ) {
				return candidate;
			}
		}
	}
	return NULL;
}

void jkxTrain::Event_SetupTrainTargets( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	idEntity				*first	 = FindCorner( spawnArgs.GetString( "source_target" ) );
	idEntity				*path	 = first;
	while ( path ) {
		// Raven warns about a chain like A -> B -> C -> B. Reject it before the first departure.
		for ( int i = 0; i < corners.Num( ); ++i ) {
			if ( corners[ i ].GetEntity( ) == path ) {
				gameLocal.Warning( "Train '%s' loops to intermediate corner '%s'", GetName( ), path->GetName( ) );
				corners.Clear( );
				return;
			}
		}
		corners.Alloc( ) = path;
		path			 = FindCorner( path->spawnArgs.GetString( "source_target" ) );
		if ( path == first ) {
			closed = true;
			break;
		}
	}
	if ( !jkx::TrainPathValid( variant, corners.Num( ), closed ) ) {
		gameLocal.Warning( "Train '%s' has an incomplete path", GetName( ) );
		corners.Clear( );
		return;
	}
	const bool named = spawnArgs.GetString( "source_targetname" )[ 0 ] != '\0';
	if ( jkx::TrainStarts( variant, named, spawnArgs.GetInt( "source_spawnflags" ) ) ) {
		Event_ReachedTrain( );
	}
}

void jkxTrain::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || IsUseInactive( ) || dispatching ) {
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		// MP retains InitMover's binary use. A named Academy mover first starts after the use delay.
		if ( nextCorner == 0 && corners.Num( ) && !physicsObj.GetLinearEndTime( ) &&
			 !EventIsPosted( &EV_TrainBeginMoving ) && !EventIsPosted( &EV_ReachedPos ) ) {
			// Binary use delays the start 50 ms, then the initial zero-length leg lasts 1 ms.
			PostEventMS( &EV_ReachedPos, 51 );
			ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), activator );
		}
	} else if ( spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Event_ReachedTrain( );
	}
}

void jkxTrain::Event_EndTurn( ) {
	// A corner turn owns no SDK rotation stages or completion callbacks.
	physicsObj.SetAngularExtrapolation( EXTRAPOLATION_NONE, gameLocal.time, 0, physicsObj.GetAxis( ).ToAngles( ),
										ang_zero, ang_zero );
}

void jkxTrain::TurnTrain( const idVec3 &delta, int flags ) {
	if ( !( flags & 5 ) ) {
		return;
	}
	const idAngles from	  = physicsObj.GetAxis( ).ToAngles( );
	idAngles	   change = delta.ToAngles( ) - from;
	change.Normalize180( );
	if ( !( flags & 1 ) ) {
		change.pitch = 0;
		change.roll	 = flags & 8 ? -0.2f * change.yaw : 0;
	}
	const bool	linear = spawnArgs.GetBool( "train_linear" );
	const float scale  = linear ? 0.5f : 0.5f / idMath::SQRT_1OVER2;
	physicsObj.SetAngularExtrapolation( linear ? EXTRAPOLATION_LINEAR : EXTRAPOLATION_DECELSINE, gameLocal.time, 2000,
										from, change * scale, ang_zero );
}

void jkxTrain::Event_ReachedTrain( ) {
	if ( gameLocal.isClient || dispatching || nextCorner < 0 || nextCorner >= corners.Num( ) ) {
		return;
	}
	const int following = nextCorner + 1 == corners.Num( ) && closed ? 0 : nextCorner + 1;
	if ( following == corners.Num( ) ) {
		// The terminal corner of an open path has no departure action.
		gameLocal.DPrintf( "JKX_TRAIN_STOP name=%s at=%s time=%d\n", GetName( ), physicsObj.GetOrigin( ).ToString( ),
						   gameLocal.time );
		StopSound( SND_CHANNEL_BODY, true );
		return;
	}
	idEntity *corner = corners[ nextCorner ].GetEntity( );
	if ( !corner || !corners[ following ].GetEntity( ) ) {
		return;
	}
	dispatching = true;
	idEntityPtr<idEntity> self( this );
	corner->ActivateNamedTargets( corner->spawnArgs.GetString( "source_target" ), corner->GetName( ),
								  gameLocal.isMultiplayer ? NULL : this );
	if ( !self.GetEntity( ) ) {
		return;
	}
	dispatching	   = false;
	corner		   = corners[ nextCorner ].GetEntity( );
	idEntity *next = corners[ following ].GetEntity( );
	if ( !corner || !next ) {
		return;
	}
	CancelEvents( &EV_TrainBeginMoving );
	nextCorner		   = following;
	const idVec3 from  = corner->GetPhysics( )->GetOrigin( );
	const idVec3 delta = next->GetPhysics( )->GetOrigin( ) - from;
	const int	 duration =
		jkx::TrainDuration( delta.Length( ), spawnArgs.GetFloat( "speed" ), corner->spawnArgs.GetFloat( "speed" ) );
	const int delay = SEC2MS( corner->spawnArgs.GetFloat( "wait" ) );
	physicsObj.SetLinearExtrapolation( EXTRAPOLATION_NONE, gameLocal.time, 0, from, vec3_origin, vec3_origin );
	SetOrigin( from );
	if ( !gameLocal.isMultiplayer ) {
		const int flags = corner->spawnArgs.GetInt( "source_spawnflags" );
		TurnTrain( delta, flags );
		// Detention bay fighters wait below the visible deck. Only suppress drawing, never collision.
		if ( flags & 2 ) {
			idEntity::Hide( );
		} else if ( !delay ) {
			idEntity::Show( );
		}
	} else if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		StartSound( "snd_opened", SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( delay ) {
		if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
			StopSound( SND_CHANNEL_BODY, true );
		} else {
			StartSound( "snd_move", SND_CHANNEL_BODY, 0, true, NULL );
		}
		PostEventMS( &EV_TrainBeginMoving, Max( 0, delay ), delta, duration );
	} else {
		StartLeg( delta, duration, false );
	}
}

void jkxTrain::Event_BeginMoving( const idVec3 &delta, int duration ) {
	if ( !gameLocal.isMultiplayer && ( spawnArgs.GetInt( "source_spawnflags" ) & 2048 ) ) {
		idEntity::Show( );
	} else if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		StartSound( "snd_open", SND_CHANNEL_ANY, 0, true, NULL );
	}
	StartLeg( delta, duration, true );
}

void jkxTrain::StartLeg( const idVec3 &delta, int duration, bool delayed ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 linear	 = jkx::TrainLinear( variant, spawnArgs.GetBool( "train_linear" ), delayed );
	// DECELSINE integrates sqrt(1/2) of peak speed over a leg. Normalize once to reach the authored endpoint.
	const float	 scale = 1000.0f / duration / ( linear ? 1.0f : idMath::SQRT_1OVER2 );
	const idVec3 from  = physicsObj.GetOrigin( );
	physicsObj.SetLinearExtrapolation( linear ? EXTRAPOLATION_LINEAR : EXTRAPOLATION_DECELSINE, gameLocal.time,
									   duration, from, delta * scale, vec3_origin );
	if ( !delayed || variant == jkx::gameVariant_t::JK3MP ) {
		StartSound( "snd_move", SND_CHANNEL_BODY, 0, true, NULL );
	}
	gameLocal.DPrintf( "JKX_TRAIN name=%s next=%d from=%s duration=%d delayed=%d linear=%d time=%d\n", GetName( ),
					   nextCorner, from.ToString( ), duration, delayed, linear, gameLocal.time );
}

void jkxTrain::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage || gameLocal.isClient ) {
		return;
	}
	fl.takedamage = false;
	idEntityPtr<idEntity> self( this );
	ActivateNamedTargets( spawnArgs.GetString( "source_target3" ), GetName( ), this );
	if ( self.GetEntity( ) ) {
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "explosions/fighter_explosion2", false );
		if ( effect ) {
			gameLocal.PlayEffect( effect, physicsObj.GetOrigin( ), mat3_identity );
		}
		PostEventMS( &EV_Remove, 0 );
	}
}
