// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Train.h"
#include "TrainPolicy.h"
#include "../mp/Corpse.h"

static const idEventDef EV_TrainBeginMoving( "<jkxTrainBeginMoving>", "vd" );
static const idEventDef EV_UseTrain( "<jkxUseTrain>", "E" );

CLASS_DECLARATION( idMover, jkxTrain )
EVENT( EV_PostSpawn, jkxTrain::Event_SetupTrainTargets )
EVENT( EV_Activate, jkxTrain::Event_Activate )
EVENT( EV_ReachedPos, jkxTrain::Event_ReachedTrain )
EVENT( EV_ReachedAng, jkxTrain::Event_EndTurn )
EVENT( EV_TrainBeginMoving, jkxTrain::Event_BeginMoving )
EVENT( EV_UseTrain, jkxTrain::Event_UseTrain )
EVENT( EV_TeamBlocked, jkxTrain::Event_BlockedTeam )
EVENT( EV_PartBlocked, jkxTrain::Event_BlockedPart )
END_CLASS

idEntity *jkx::BoundTrainModel( idEntity &owner ) {
	if ( owner.spawnArgs.GetInt( "root_frames" ) > 0 ) {
		for ( idEntity *part = owner.GetNextTeamEntity( ); part; part = part->GetNextTeamEntity( ) ) {
			if ( part->GetBindMaster( ) == &owner && part->spawnArgs.GetBool( "train_model" ) ) {
				return part;
			}
		}
	}
	return NULL;
}

void jkx::SyncTrainVisibility( idEntity &owner ) {
	// CG_Mover tests EF_NODRAW for both draws. Q4 renders the animated
	// attachment separately. Do not hide passengers or disable the hull.
	if ( idEntity *model = BoundTrainModel( owner ) ) {
		if ( owner.IsHidden( ) ) {
			model->idEntity::Hide( );
		} else {
			model->idEntity::Show( );
		}
	}
}

static bool BindTrainRoot( jkxTrain &train, const char *definition, int flags ) {
	idEntity   *model = gameLocal.SpawnEntityDef( definition, NULL );
	idAnimator *body  = model ? model->GetAnimator( ) : NULL;
	const int	anim  = body ? body->GetAnim( "train_root" ) : 0;
	const int	cycle = body && ( flags & 32 ) ? body->GetAnim( "train_loop" ) : 0;
	if ( !anim || ( ( flags & 32 ) && !cycle ) ) {
		if ( model ) {
			model->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	// The inline model remains the sole hull. Save the bound entity's
	// animator and parent link through the regular SDK save path.
	model->Bind( &train, true );
	model->SetOrigin( vec3_origin );
	model->SetAxis( mat3_identity );
	train.spawnArgs.SetInt( "root_frames", body->NumFrames( anim ) );
	jkx::SyncTrainVisibility( train );
	if ( cycle ) {
		// SP_func_train consumes this bit once. The glider's loop runs
		// independently of G_Animate, with one speed draw per train.
		train.spawnArgs.SetInt( "source_spawnflags", flags & ~32 );
		train.spawnArgs.SetInt( "anim_end", 0 );
		body->CycleAnim( ANIMCHANNEL_ALL, cycle, 0, 0 );
		body->CurrentAnim( ANIMCHANNEL_ALL )->SetPlaybackRate( 0, 1.0f + 0.1f * gameLocal.random.CRandomFloat( ) );
	} else {
		const frameBlend_t first = { 0, 0, 0, 1.0f, 0.0f };
		body->SetFrame( ANIMCHANNEL_ALL, anim, first );
	}
	return true;
}

void jkxTrain::Spawn( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || !spawnArgs.GetString( "source_target" )[ 0 ] ) {
		gameLocal.Warning( "Train '%s' without an initial path_corner", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.neverDormant = true;
	const int flags = spawnArgs.GetInt( "source_spawnflags" );
	const char *model = spawnArgs.GetString( "def_train_model" );
	if ( !gameLocal.isMultiplayer && *model ) {
		if ( !BindTrainRoot( *this, model, flags ) ) {
			gameLocal.Warning( "Train '%s' has no root animation for '%s'", GetName( ), model );
		} else if ( spawnArgs.GetInt( "anim_end" ) > 0 ) {
			Event_AdvanceModelFrame( );
		}
	}
	damage			= jkx::TrainDamage( flags, spawnArgs.GetInt( "dmg" ) );
	fl.usable		= ( flags & 64 ) && ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 );
	spawnArgs.SetBool( "player_use_brush", fl.usable );
	if ( flags & 128 ) {
		SetInactive( true );
	}
	// Only the detention bay fighter installs func_train_die.
	fl.takedamage = jkx::TrainFighter( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), flags );
	if ( fl.takedamage ) {
		const char	 *name	  = spawnArgs.GetString( "def_flight" );
		const idDict *binding = *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
		if ( binding && *binding->GetString( "model" ) ) {
			SetModel( binding->GetString( "model" ) );
			spawnArgs.Set( "fx_break", binding->GetString( "fx_break" ) );
		} else {
			gameLocal.Warning( "Train '%s' has no fighter binding", GetName( ) );
		}
		// SP_func_train replaces the brush bounds with a shot-only box even
		// while the fighter is hidden at a waiting corner.
		const idTraceModel shotBounds( idBounds( idVec3( -112, -112, -112 ), idVec3( 112, 112, 112 ) ) );
		physicsObj.SetClipModel( new idClipModel( shotBounds ), 1 );
		physicsObj.SetContents( CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL );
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
		const int flags = spawnArgs.GetInt( "source_spawnflags" );
		if ( jkx::UnlockTrain( jkx::GameVariant( GetGameTitle( ), true ), flags ) ) {
			// UnLockDoors retains the targetname only on toggle movers.
			spawnArgs.SetInt( "source_spawnflags", flags & ~16 );
			if ( !( flags & 8 ) ) {
				spawnArgs.Delete( "source_targetname" );
			}
			return;
		}
		const int delay = GetGameTitle( ) == jkx::GAME_JK3 ? spawnArgs.GetInt( "delay_ms" ) : 0;
		if ( delay ) {
			// Use_BinaryMover_Go replaces the pending think, including any
			// Think_BeginMoving previously scheduled by a waiting corner.
			CancelEvents( &EV_TrainBeginMoving );
			CancelEvents( &EV_UseTrain );
			PostEventMS( &EV_UseTrain, Max( 0, delay ), activator );
		} else {
			Event_UseTrain( activator );
		}
	} else if ( spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Event_ReachedTrain( );
	}
}

void jkxTrain::Event_UseTrain( idEntity *activator ) {
	if ( gameLocal.isClient || !gameLocal.isMultiplayer || !corners.Num( ) ) {
		return;
	}
	if ( !legDuration ) {
		// G_SetOrigin leaves the named Academy train at POS1. The first
		// zero-length leg lasts one millisecond after the 50 ms lead-in.
		if ( !EventIsPosted( &EV_ReachedPos ) ) {
			PostEventMS( &EV_ReachedPos, 51 );
			StartSound( "snd_move", SND_CHANNEL_BODY, 0, true, NULL );
			StartSound( "snd_open", SND_CHANNEL_ANY, 0, true, NULL );
			ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), activator );
		}
		return;
	}

	// Unlike TrainUse in SP, both multiplayer releases keep InitMover's
	// Use_BinaryMover. Reverse only this leg. Reached_Train still reads
	// nextTrain, even if the train just arrived at the previous endpoint.
	const idVec3 from	   = reversing ? legStart : legEnd;
	const idVec3 delta	   = ( reversing ? legEnd : legStart ) - from;
	const int	 now	   = gameLocal.time;
	const int	 end	   = physicsObj.GetLinearEndTime( );
	const bool	 nonlinear = physicsObj.GetLinearExtrapolationType( ) == EXTRAPOLATION_DECELSINE;
	float		 degrees   = 0.0f;
	if ( nonlinear ) {
		const float distance  = delta.Length( );
		const float remaining = ( physicsObj.GetOrigin( ) - from ).Length( );
		const float fraction  = distance > 0 ? idMath::ClampFloat( 0.0f, 1.0f, remaining / distance ) : 0.0f;
		degrees				  = RAD2DEG( idMath::ACos( fraction ) );
	}
	const int  start = jkx::TrainReverseTime( now, legDuration, legTime, end, nonlinear, degrees );
	const bool linear =
		jkx::TrainLinear( jkx::GameVariant( GetGameTitle( ), true ), spawnArgs.GetBool( "train_linear" ), false );
	reversing = !reversing;
	SetLeg( from, delta, legDuration, start, linear );
	SetOrigin( from );
	CancelEvents( &EV_ReachedPos );
	if ( start + legDuration <= now ) {
		// RunPhysics sends a reached event only on crossing a future deadline.
		PostEventMS( &EV_ReachedPos, 0 );
	}
	StartSound( "snd_open", SND_CHANNEL_ANY, 0, true, NULL );
	if ( jkx::LogEnabled( d_world, 2 ) ) {
		gameLocal.Printf( "JKX_TRAIN_REVERSE name=%s next=%d reverse=%d start=%d time=%d\n", GetName( ), nextCorner,
						  int( reversing ), start, now );
	}
}

bool jkxTrain::CrushBlocker( idEntity *obstacle ) {
	const int amount = jkx::TrainCrush(
		jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), spawnArgs.GetInt( "source_spawnflags" ),
		int( damage ), obstacle->IsType( idPlayer::Type ), obstacle->health < 1, obstacle->IsType( jkxCorpse::Type ) );
	if ( !amount ) {
		return false;
	}
	if ( !gameLocal.isClient ) {
		obstacle->Damage( this, this, vec3_origin, "damage_mover_crush", amount, INVALID_JOINT );
	}
	return true;
}

void jkxTrain::Event_BlockedTeam( idEntity *part, idEntity *obstacle ) {
	// Neither multiplayer SP_func_train installs a blocked callback.
	if ( !gameLocal.isMultiplayer ) {
		idMover::Event_TeamBlocked( part, obstacle );
	}
}

void jkxTrain::Event_BlockedPart( idEntity *obstacle ) {
	if ( !gameLocal.isMultiplayer ) {
		idMover::Event_PartBlocked( obstacle );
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
		if ( jkx::LogEnabled( d_world, 2 ) ) {
			gameLocal.Printf( "JKX_TRAIN_STOP name=%s at=%s time=%d\n", GetName( ), physicsObj.GetOrigin( ).ToString( ),
							  gameLocal.time );
		}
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
	if ( gameLocal.isMultiplayer ) {
		legStart	= from;
		legEnd		= next->GetPhysics( )->GetOrigin( );
		legDuration = duration;
		legTime		= gameLocal.time;
		reversing	= false;
		if ( delay ) {
			CancelEvents( &EV_UseTrain );
		}
	}
	physicsObj.SetLinearExtrapolation( EXTRAPOLATION_NONE, gameLocal.time, 0, from, vec3_origin, vec3_origin );
	SetOrigin( from );
	if ( !gameLocal.isMultiplayer ) {
		const int flags = corner->spawnArgs.GetInt( "source_spawnflags" );
		TurnTrain( delta, flags );
		// Detention bay fighters wait below the visible deck. Only suppress drawing, never collision.
		if ( jkx::TrainHiddenSP( flags, delay != 0, IsHidden( ) ) ) {
			idEntity::Hide( );
		} else {
			idEntity::Show( );
		}
		jkx::SyncTrainVisibility( *this );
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
	if ( jkx::TrainFighter( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ),
							spawnArgs.GetInt( "source_spawnflags" ) ) ) {
		idEntity::Show( );
	} else if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 ) {
		StartSound( "snd_open", SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( gameLocal.isMultiplayer && legDuration ) {
		const idVec3 from = reversing ? legEnd : legStart;
		StartLeg( ( reversing ? legStart : legEnd ) - from, legDuration, true );
		return;
	}
	StartLeg( delta, duration, true );
}

void jkxTrain::StartLeg( const idVec3 &delta, int duration, bool delayed ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 linear	 = jkx::TrainLinear( variant, spawnArgs.GetBool( "train_linear" ), delayed );
	const idVec3			 from =
		delayed && gameLocal.isMultiplayer ? ( reversing ? legEnd : legStart ) : physicsObj.GetOrigin( );
	SetLeg( from, delta, duration, gameLocal.time, linear );
	if ( delayed && gameLocal.isMultiplayer ) {
		SetOrigin( from );
	}
	if ( !delayed || variant == jkx::gameVariant_t::JK3MP ) {
		StartSound( "snd_move", SND_CHANNEL_BODY, 0, true, NULL );
	}
	if ( jkx::LogEnabled( d_world, 2 ) ) {
		gameLocal.Printf( "JKX_TRAIN name=%s next=%d from=%s duration=%d delayed=%d linear=%d time=%d\n", GetName( ),
						  nextCorner, from.ToString( ), duration, delayed, linear, gameLocal.time );
	}
}

void jkxTrain::SetLeg( const idVec3 &from, const idVec3 &delta, int duration, int startTime, bool linear ) {
	if ( spawnArgs.GetBool( "roff_named_mp" ) && spawnArgs.GetBool( "roff_active" ) ) {
		CancelRoff( spawnArgs.GetInt( "roff_scope" ) );
	}
	// DECELSINE integrates sqrt(1/2) of peak speed over a leg. Normalize once to reach the authored endpoint.
	const float scale = 1000.0f / duration / ( linear ? 1.0f : idMath::SQRT_1OVER2 );
	physicsObj.SetLinearExtrapolation( linear ? EXTRAPOLATION_LINEAR : EXTRAPOLATION_DECELSINE, startTime, duration,
									   from, delta * scale, vec3_origin );
}

void jkxTrain::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage || gameLocal.isClient ) {
		return;
	}
	fl.takedamage = false;
	idEntityPtr<idEntity> self( this );
	ActivateNamedTargets( spawnArgs.GetString( "source_target3" ), GetName( ), this );
	if ( self.GetEntity( ) ) {
		// func_train_die plays only the effect, which already carries its crash sound.
		if ( *spawnArgs.GetString( "fx_break" ) ) {
			gameLocal.PlayEffect( spawnArgs, "fx_break", physicsObj.GetOrigin( ), idVec3( 0, 0, 1 ).ToMat3( ) );
		}
		PostEventMS( &EV_Remove, 0 );
	}
}
