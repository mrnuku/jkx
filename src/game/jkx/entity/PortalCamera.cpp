// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "PortalCamera.h"
#include "../common/entity/PortalAim.h"
#include "TargetPolicy.inl"

CLASS_DECLARATION( idEntity, jkxPortalCamera )
END_CLASS

void jkxPortalCamera::Spawn( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	GetPhysics( )->SetContents( 0 );
	angles = spawnArgs.GetAngles( "source_angles" );
}

void jkxPortalCamera::Save( idSaveGame *savefile ) const {
	savefile->WriteAngles( angles );
}

void jkxPortalCamera::Restore( idRestoreGame *savefile ) {
	savefile->ReadAngles( angles );
}

idVec3 jkxPortalCamera::MoveDir( ) {
	// G_SetMovedir consumes s.angles. Returning to the same untargeted
	// camera in a later cycle uses the cleared angles.
	const idAngles source = angles;
	angles.Zero( );
	if ( source.pitch == 0.0f && source.roll == 0.0f && ( source.yaw == -1.0f || source.yaw == -2.0f ) ) {
		return idVec3( 0, 0, source.yaw == -1.0f ? 1 : -1 );
	}
	return source.ToForward( );
}

namespace jkx {
static idEntity *FindCamera( const idEntity &surface, const idEntity *previous, const char *target ) {
	const int start = previous ? previous->entityNumber + 1 : 0;
	for ( int i = start; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( other && other->GetInstance( ) == surface.GetInstance( ) &&
			 !idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			return other;
		}
	}
	return NULL;
}

idEntity *LocateCamera( idEntity &surface, idEntity *previous, portalCamera_t &selection ) {
	const char *name = surface.spawnArgs.GetString( "source_target" );
	if ( !*name || gameLocal.isClient || surface.GetGameTitle( ) == TITLE_UNSET ) {
		return NULL;
	}
	const bool mp	 = gameLocal.isMultiplayer;
	idEntity  *owner = mp ? PickTarget( surface, name ) : FindCamera( surface, previous, name );
	if ( !mp && previous && !owner ) {
		owner = FindCamera( surface, NULL, name );
	}
	if ( !owner ) {
		return NULL;
	}
	const int flags	 = owner->spawnArgs.GetInt( "spawnflags" );
	selection.speed	 = PortalSpeed( mp, flags, selection.speed );
	selection.swing	 = mp && !( flags & 4 );
	selection.roll	 = PortalRoll( owner->spawnArgs.GetFloat( "roll" ) );
	selection.origin = owner->GetPhysics( )->GetOrigin( );
	// Both games capture aim at link time. A moving target does not
	// continuously turn the camera between activations.
	idEntity *target = PickTarget( *owner, owner->spawnArgs.GetString( "source_target" ) );
	if ( target ) {
		selection.direction = target->GetPhysics( )->GetOrigin( ) - selection.origin;
		selection.direction.Normalize( );
	} else if ( owner->IsType( jkxPortalCamera::Type ) ) {
		selection.direction = static_cast<jkxPortalCamera *>( owner )->MoveDir( );
	} else {
		selection.direction = owner->GetPhysics( )->GetAxis( )[ 0 ];
	}
	// setCamera writes DirToByte even in single-player. Decode once as
	// CG_Portal does, before constructing the perpendicular and roll axes.
	const int aim = PortalDirToByte( selection.direction.x, selection.direction.y, selection.direction.z );
	const portalDirection_t decoded = PortalByteToDir( aim );
	selection.direction.Set( decoded.x, decoded.y, decoded.z );
	selection.wait = mp ? 0 : PortalWait( owner->spawnArgs.GetFloat( "wait" ), surface.spawnArgs.GetFloat( "wait" ) );
	if ( !previous ) {
		const bool named = *surface.spawnArgs.GetString( "source_targetname" ) != '\0';
		selection.cycle	 = PortalAutoCycle( mp, named, !mp && !named && FindCamera( surface, owner, name ) );
	}
	return owner;
}

idVec3 PortalPerpendicular( const idVec3 &normal ) {
	// PerpendicularVector projects the least aligned coordinate axis.
	// Resolve equal components in X,Y,Z order to keep the roll basis.
	int axis = 0;
	for ( int i = 1; i < 3; ++i ) {
		if ( idMath::Fabs( normal[ i ] ) < idMath::Fabs( normal[ axis ] ) ) {
			axis = i;
		}
	}
	idVec3 side = -normal[ axis ] * normal;
	side[ axis ] += 1.0f;
	side.Normalize( );
	return side;
}

idMat3 PortalAxis( const portalCamera_t &selection, int now ) {
	// CG_Portal negates the perpendicular. The renderer then negates
	// both forward and side to transform the viewer through the plane.
	idMat3 axis;
	axis[ 0 ]			= -selection.direction;
	axis[ 1 ]			= PortalPerpendicular( selection.direction );
	const float wave	= selection.swing && !selection.speed ? idMath::Sin( now * 0.003f ) : 0.0f;
	const float degrees = PortalRotation( selection.roll, selection.speed, selection.swing, now, wave );
	if ( degrees ) {
		float s;
		float c;
		idMath::SinCos( DEG2RAD( degrees ), s, c );
		axis[ 1 ] = c * axis[ 1 ] + s * axis[ 0 ].Cross( axis[ 1 ] );
	}
	axis[ 2 ] = axis[ 0 ].Cross( axis[ 1 ] );
	return axis;
}
} // namespace jkx
