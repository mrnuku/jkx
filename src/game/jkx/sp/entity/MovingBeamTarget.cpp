// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../ai/AI.h"
#include "MovingBeamTarget.h"
#include "../../entity/TrainPolicy.h"

static const idEventDef EV_BeamBeginMoving( "<jkxBeamBeginMoving>", NULL );

CLASS_DECLARATION( idEntity, jkxMovingBeamTarget )
EVENT( EV_PostSpawn, jkxMovingBeamTarget::Event_Start )
EVENT( EV_BeamBeginMoving, jkxMovingBeamTarget::Event_BeginMoving )
EVENT( EV_Activate, jkxMovingBeamTarget::Event_Activate )
END_CLASS

void jkxMovingBeamTarget::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET || !ValidatePath( ) ) {
		gameLocal.Warning( "JKX_BEAM_TRAIN_INVALID on '%s'", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.neverDormant = true;
	GetPhysics( )->SetContents( 0 );
	if ( spawnArgs.GetBool( "train_start_on" ) ) {
		PostEventMS( &EV_PostSpawn, 100 );
	}
}

void jkxMovingBeamTarget::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextCorner );
	savefile->WriteInt( legStart );
	savefile->WriteInt( legDuration );
	savefile->WriteVec3( legFrom );
	savefile->WriteVec3( legTo );
}

void jkxMovingBeamTarget::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextCorner );
	savefile->ReadInt( legStart );
	savefile->ReadInt( legDuration );
	savefile->ReadVec3( legFrom );
	savefile->ReadVec3( legTo );
}

int jkxMovingBeamTarget::FollowingCorner( int corner ) const {
	const int count = spawnArgs.GetInt( "train_count" );
	if ( corner + 1 < count ) {
		return corner + 1;
	}
	return spawnArgs.GetBool( "train_loop" ) ? 0 : -1;
}

idVec3 jkxMovingBeamTarget::CornerOrigin( int corner ) const {
	return spawnArgs.GetVector( va( "train_corner_%d", corner ) );
}

int jkxMovingBeamTarget::CornerDuration( int from, int to ) const {
	const float speed = spawnArgs.GetFloat( va( "train_speed_%d", from ) );
	if ( !( speed >= -4096.0f && speed <= 4096.0f ) ) {
		return 0;
	}
	return jkx::TrainDuration( ( CornerOrigin( to ) - CornerOrigin( from ) ).Length( ), spawnArgs.GetFloat( "speed" ),
							   speed );
}

bool jkxMovingBeamTarget::ValidatePath( ) const {
	const int count = spawnArgs.GetInt( "train_count" );
	if ( count < 2 || count > 32 ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		idVec3 origin;
		if ( !spawnArgs.GetVector( va( "train_corner_%d", i ), NULL, origin ) ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( !( origin[ axis ] >= -131072.0f && origin[ axis ] <= 131072.0f ) ) {
				return false;
			}
		}
		const int following = FollowingCorner( i );
		if ( following >= 0 && CornerDuration( i, following ) == 0 ) {
			return false;
		}
	}
	return true;
}

idVec3 jkxMovingBeamTarget::BeamOrigin( ) const {
	if ( legDuration <= 0 ) {
		return GetPhysics( )->GetOrigin( );
	}
	const float fraction = idMath::ClampFloat( 0.0f, 1.0f, float( gameLocal.time - legStart ) / legDuration );
	// Raven's default nonlinear train trajectory starts fast and eases to the corner.
	const float progress = spawnArgs.GetBool( "train_linear" ) ? fraction : idMath::Sin( fraction * idMath::HALF_PI );
	return legFrom + ( legTo - legFrom ) * progress;
}

void jkxMovingBeamTarget::BeginLeg( ) {
	if ( dispatching ) {
		return;
	}
	const int from = nextCorner;
	const int to   = FollowingCorner( from );
	if ( to < 0 ) {
		if ( legDuration > 0 && gameLocal.time - legStart >= legDuration ) {
			legDuration = 0;
			BecomeInactive( TH_THINK );
		}
		return;
	}
	const char *departure = spawnArgs.GetString( va( "train_fire_%d", from ) );
	if ( departure[ 0 ] != '\0' ) {
		dispatching = true;
		idEntityPtr<idEntity> self( this );
		ActivateNamedTargets( departure, GetName( ), this );
		if ( self.GetEntity( ) == NULL ) {
			return;
		}
		dispatching = false;
	}
	CancelEvents( &EV_BeamBeginMoving );
	legFrom		= CornerOrigin( from );
	legTo		= CornerOrigin( to );
	legDuration = CornerDuration( from, to );
	nextCorner	= to;
	SetOrigin( legFrom );
	const int delay = SEC2MS( spawnArgs.GetFloat( va( "train_wait_%d", from ) ) );
	if ( delay ) {
		// The saved duration is negative only while the native wake event owns the next departure.
		legDuration = -legDuration;
		BecomeInactive( TH_THINK );
		PostEventMS( &EV_BeamBeginMoving, Max( 0, delay ) );
	} else {
		Event_BeginMoving( );
	}
}

void jkxMovingBeamTarget::Event_BeginMoving( ) {
	legStart	= gameLocal.time;
	legDuration = idMath::Abs( legDuration );
	if ( jkx::LogEnabled( d_world, 3 ) ) {
		gameLocal.Printf( "JKX_BEAM_LEG name=%s next=%d duration=%d time=%d\n", GetName( ), nextCorner, legDuration,
						  legStart );
	}
	BecomeActive( TH_THINK );
}

void jkxMovingBeamTarget::Event_Start( ) {
	BeginLeg( );
}

void jkxMovingBeamTarget::Event_Activate( idEntity *activator ) {
	CancelEvents( &EV_PostSpawn );
	BeginLeg( );
}

void jkxMovingBeamTarget::Think( ) {
	if ( legDuration <= 0 ) {
		idEntity::Think( );
		return;
	}
	SetOrigin( BeamOrigin( ) );
	idEntity::Think( );
	if ( gameLocal.time - legStart >= legDuration ) {
		BeginLeg( );
	}
}
