#include "Game_local.h"
#include "ai/AI.h"
#include "MovingBeamTarget.h"

CLASS_DECLARATION( idEntity, idJKXMovingBeamTarget )
EVENT( EV_PostSpawn, idJKXMovingBeamTarget::Event_Start )
EVENT( EV_Activate, idJKXMovingBeamTarget::Event_Activate )
END_CLASS

void idJKXMovingBeamTarget::Spawn( ) {
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 || !ValidatePath( ) ) {
		gameLocal.Warning( "JKX_BEAM_TRAIN_INVALID on '%s'", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.neverDormant = true;
	GetPhysics( )->SetContents( 0 );
	if ( spawnArgs.GetBool( "jkx_train_start_on" ) ) {
		PostEventMS( &EV_PostSpawn, 100 );
	}
}

void idJKXMovingBeamTarget::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextCorner );
	savefile->WriteInt( legStart );
	savefile->WriteInt( legDuration );
	savefile->WriteVec3( legFrom );
	savefile->WriteVec3( legTo );
}

void idJKXMovingBeamTarget::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextCorner );
	savefile->ReadInt( legStart );
	savefile->ReadInt( legDuration );
	savefile->ReadVec3( legFrom );
	savefile->ReadVec3( legTo );
}

int idJKXMovingBeamTarget::FollowingCorner( int corner ) const {
	const int count = spawnArgs.GetInt( "jkx_train_count" );
	if ( corner + 1 < count ) {
		return corner + 1;
	}
	return spawnArgs.GetBool( "jkx_train_loop" ) ? 0 : -1;
}

idVec3 idJKXMovingBeamTarget::CornerOrigin( int corner ) const {
	return spawnArgs.GetVector( va( "jkx_train_corner_%d", corner ) );
}

int idJKXMovingBeamTarget::CornerDuration( int from, int to ) const {
	const float speed = spawnArgs.GetFloat( va( "jkx_train_speed_%d", from ) );
	if ( !( speed >= 1.0f && speed <= 4096.0f ) ) {
		return 0;
	}
	const float milliseconds = ( CornerOrigin( to ) - CornerOrigin( from ) ).Length( ) * 1000.0f / speed;
	return milliseconds >= 1.0f && milliseconds <= 600000.0f ? int( milliseconds ) : 0;
}

bool idJKXMovingBeamTarget::ValidatePath( ) const {
	const int count = spawnArgs.GetInt( "jkx_train_count" );
	if ( count < 2 || count > 32 ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		idVec3 origin;
		if ( !spawnArgs.GetVector( va( "jkx_train_corner_%d", i ), NULL, origin ) ) {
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

idVec3 idJKXMovingBeamTarget::BeamOrigin( ) const {
	if ( legDuration <= 0 ) {
		return GetPhysics( )->GetOrigin( );
	}
	const float fraction = idMath::ClampFloat( 0.0f, 1.0f, float( gameLocal.time - legStart ) / legDuration );
	// Raven's default nonlinear train trajectory starts fast and eases to the corner.
	const float progress =
		spawnArgs.GetBool( "jkx_train_linear" ) ? fraction : idMath::Sin( fraction * idMath::HALF_PI );
	return legFrom + ( legTo - legFrom ) * progress;
}

void idJKXMovingBeamTarget::BeginLeg( ) {
	if ( dispatching ) {
		return;
	}
	const int from = nextCorner;
	const int to   = FollowingCorner( from );
	if ( to < 0 ) {
		if ( gameLocal.time - legStart >= legDuration ) {
			legDuration = 0;
			BecomeInactive( TH_THINK );
		}
		return;
	}
	const char *departure = spawnArgs.GetString( va( "jkx_train_fire_%d", from ) );
	if ( departure[ 0 ] != '\0' ) {
		dispatching = true;
		idEntityPtr<idEntity> self( this );
		ActivateJKXNamedTargets( departure, GetName( ), this );
		if ( self.GetEntity( ) == NULL ) {
			return;
		}
		dispatching = false;
	}
	legFrom		= CornerOrigin( from );
	legTo		= CornerOrigin( to );
	legStart	= gameLocal.time;
	legDuration = CornerDuration( from, to );
	nextCorner	= to;
	SetOrigin( legFrom );
	BecomeActive( TH_THINK );
}

void idJKXMovingBeamTarget::Event_Start( ) {
	BeginLeg( );
}

void idJKXMovingBeamTarget::Event_Activate( idEntity *activator ) {
	CancelEvents( &EV_PostSpawn );
	BeginLeg( );
}

void idJKXMovingBeamTarget::Think( ) {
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
