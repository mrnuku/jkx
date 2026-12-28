// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "PortalSurface.h"

static const idEventDef				EV_PortalLocate( "<jkxPortalLocate>" );
static idLinkList<jkxPortalSurface> remotePortals;

CLASS_DECLARATION( idEntity, jkxPortalSurface )
EVENT( EV_PortalLocate, jkxPortalSurface::Event_LocateCamera )
EVENT( EV_Activate, jkxPortalSurface::Event_Activate )
END_CLASS

void jkxPortalSurface::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	if ( gameLocal.isClient ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// An untargeted portal is an ordinary native mirror. It never picks
	// a camera, expands the server PVS or needs a per-frame camera update.
	if ( *spawnArgs.GetString( "source_target" ) ) {
		PostEventMS( &EV_PortalLocate, jkx::PORTAL_LINK_MS );
	}
}

bool jkxPortalSurface::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	// Converted surface vertices retain their BSP world coordinates.
	// Keep the marker at its authored origin for the portal projection.
	origin = -GetPhysics( )->GetOrigin( );
	axis   = GetPhysics( )->GetAxis( ).Transpose( );
	return true;
}

void jkxPortalSurface::SetLinked( bool active ) {
	linked = active;
	if ( active ) {
		if ( !link.InList( ) ) {
			link.SetOwner( this );
			link.AddToEnd( remotePortals );
		}
		BecomeActive( TH_THINK | TH_UPDATEVISUALS );
	} else {
		link.Remove( );
		renderEntity.remoteRenderView = NULL;
		BecomeInactive( TH_THINK );
		BecomeActive( TH_UPDATEVISUALS );
	}
}

void jkxPortalSurface::Event_LocateCamera( ) {
	owner = jkx::LocateCamera( *this, owner.GetEntity( ), camera );
	if ( !owner.GetEntity( ) ) {
		gameLocal.Warning( "Couldn't find target '%s' for misc_portal_surface '%s'",
						   spawnArgs.GetString( "source_target" ), GetName( ) );
		SetLinked( false );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	SetLinked( true );
	if ( camera.cycle ) {
		// With no wait Raven schedules the next server frame. A zero-delay
		// native event would repeatedly cycle inside this frame's event pass.
		PostEventMS( &EV_PortalLocate, Max( 1, camera.wait ) );
	}
}

void jkxPortalSurface::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isMultiplayer || IsUseInactive( ) || !*spawnArgs.GetString( "source_targetname" ) ||
		 !*spawnArgs.GetString( "source_target" ) ) {
		return;
	}
	Event_LocateCamera( );
}

bool jkxPortalSurface::GetPortalOrigin( idVec3 &origin ) const {
	if ( !linked || IsHidden( ) || IsPortalMirror( ) ) {
		return false;
	}
	origin = camera.origin;
	return true;
}

jkxPortalSurface *jkxPortalSurface::NextRemote( jkxPortalSurface *previous ) {
	return previous ? previous->link.Next( ) : remotePortals.Next( );
}

void jkxPortalSurface::MergeVisiblePVS( pvsHandle_t &handle, int instance ) {
	if ( handle.i < 0 ) {
		return;
	}
	// Test every surface against the incoming PVS. A remote camera must
	// not recursively expose another room through a second surface.
	const pvsHandle_t source = handle;
	for ( jkxPortalSurface *portal = remotePortals.Next( ); portal; portal = portal->link.Next( ) ) {
		idVec3 origin;
		if ( ( instance >= 0 && portal->GetInstance( ) != instance ) || !portal->GetPortalOrigin( origin ) ||
			 !portal->PhysicsTeamInPVS( source ) ) {
			continue;
		}
		const pvsHandle_t remote = gameLocal.pvs.SetupCurrentPVS( origin );
		const pvsHandle_t merged = gameLocal.pvs.MergeCurrentPVS( handle, remote );
		gameLocal.pvs.FreeCurrentPVS( remote );
		if ( source.i != handle.i ) {
			gameLocal.pvs.FreeCurrentPVS( handle );
		}
		handle = merged;
	}
	if ( source.i != handle.i ) {
		gameLocal.pvs.FreeCurrentPVS( source );
	}
}

renderView_t *jkxPortalSurface::GetRenderView( ) {
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	if ( !linked || !view || viewer->GetInstance( ) != GetInstance( ) ) {
		return NULL;
	}
	const idVec3 normal = spawnArgs.GetVector( "portal_normal" );
	if ( normal == vec3_origin ) {
		return NULL;
	}
	// R_GetPortalOrientations projects the marker onto the plane. Preserve
	// the viewer's offset and direction in that frame as they walk past.
	const idVec3  marker  = GetPhysics( )->GetOrigin( );
	const idVec3  surface = marker - normal * ( marker * normal - spawnArgs.GetFloat( "portal_dist" ) );
	const idVec3  side	  = jkx::PortalPerpendicular( normal );
	const idMat3  basis( normal, side, normal.Cross( side ) );
	const idMat3  transform = basis.Transpose( ) * jkx::PortalAxis( camera, view->time );
	renderView_t *remote	= idEntity::GetRenderView( );
	remote->time			= view->time;
	// R_MirrorViewBySurface uses the destination frame, independent of
	// the viewing angle. PortalAxis negates this direction for axis zero.
	remote->remotePortal		  = true;
	remote->remotePortalOrigin	  = camera.origin;
	remote->remotePortalNormal	  = camera.direction;
	remote->remotePortalSource	  = surface;
	remote->remotePortalTransform = transform;
	remote->ProjectPortalEye( *view );
	return remote;
}

bool jkxPortalSurface::IsPortalMirror( ) const {
	// R_GetPortalOrientations tests the two marker origins exactly before
	// projecting the surface marker onto the plane.
	const idVec3 delta = camera.origin - GetPhysics( )->GetOrigin( );
	return jkx::PortalIsMirror( delta.x, delta.y, delta.z );
}

void jkxPortalSurface::Present( ) {
	if ( linked && !IsHidden( ) && gameLocal.isNewFrame ) {
		if ( IsPortalMirror( ) ) {
			if ( !renderEntity.customShader ) {
				renderEntity.customShader = declManager->FindMaterial( spawnArgs.GetString( "mtr_portal_mirror" ) );
			}
			renderEntity.remoteRenderView = NULL;
		} else {
			renderEntity.customShader	  = NULL;
			renderEntity.remoteRenderView = GetRenderView( );
		}
		BecomeActive( TH_UPDATEVISUALS );
	}
	idEntity::Present( );
}

void jkxPortalSurface::Save( idSaveGame *savefile ) const {
	owner.Save( savefile );
	savefile->WriteBool( linked );
	savefile->WriteVec3( camera.origin );
	savefile->WriteVec3( camera.direction );
	savefile->WriteInt( camera.roll );
	savefile->WriteInt( camera.speed );
	savefile->WriteInt( camera.wait );
	savefile->WriteBool( camera.swing );
	savefile->WriteBool( camera.cycle );
}

void jkxPortalSurface::Restore( idRestoreGame *savefile ) {
	owner.Restore( savefile );
	bool active;
	savefile->ReadBool( active );
	savefile->ReadVec3( camera.origin );
	savefile->ReadVec3( camera.direction );
	savefile->ReadInt( camera.roll );
	savefile->ReadInt( camera.speed );
	savefile->ReadInt( camera.wait );
	savefile->ReadBool( camera.swing );
	savefile->ReadBool( camera.cycle );
	// The pending link or cycle remains in the native event queue.
	SetLinked( active );
}

void jkxPortalSurface::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( linked, 1 );
	if ( linked ) {
		// G_PickTarget runs only on the server. Clients need the resolved
		// camera even when its marker lies outside the local snapshot.
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( camera.origin[ i ] );
			msg.WriteFloat( camera.direction[ i ] );
		}
		msg.WriteLong( camera.roll );
		msg.WriteByte( camera.speed );
		msg.WriteBits( camera.swing, 1 );
	}
}

void jkxPortalSurface::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool active = msg.ReadBits( 1 ) != 0;
	if ( active ) {
		for ( int i = 0; i < 3; ++i ) {
			camera.origin[ i ]	  = msg.ReadFloat( );
			camera.direction[ i ] = msg.ReadFloat( );
		}
		camera.roll	 = msg.ReadLong( );
		camera.speed = msg.ReadByte( );
		camera.swing = msg.ReadBits( 1 ) != 0;
	}
	if ( linked != active ) {
		SetLinked( active );
	}
}
