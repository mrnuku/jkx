// Copyright (C) 2026 JKX
#include "../../gamesys/Projection.h"
#include "../../jk3/vehicle/Volley.h"

void jkxClassicMatchHud::DrawRocketLock( idPlayer &view ) {
	const renderView_t *camera = view.GetRenderView( );
	if ( !camera || camera->fov_x <= 0 || camera->fov_y <= 0 || view.spectating || view.health <= 0 ) {
		return;
	}
	const bool		arena	= gameLocal.isMultiplayer;
	const bool		academy = view.GetGameTitle( ) == jkx::GAME_JK3;
	rvVehicle	   *ride	= view.GetVehicleController( ).GetVehicle( );
	const idEntity *target	= NULL;
	int				count	= 0;
	if ( ride ) {
		target = VehicleLockJK3MP( view, *ride, count );
	} else if ( view.weapon && view.weapon->IsType( jkxWeaponRocket::Type ) ) {
		const jkxWeaponRocket &weapon  = *static_cast<jkxWeaponRocket *>( view.weapon );
		const int			   elapsed = weapon.LockTime( );
		if ( arena && !jkx::DrawLockMP( elapsed, false ) ) {
			return;
		}
		target = weapon.LockTarget( );
		count  = jkx::rocketLock_t::Wedges( elapsed, !arena || jkx::SiegeJK3MP( ) );
	}
	if ( !target || ( arena && jkxWeaponRocket::FriendlyLockMP( view, *target, true ) ) ) {
		return;
	}
	// Both arena clients sample progress before projection. A lock behind
	// the camera can advance without ticking until it comes back into view.
	if ( arena && view.spawnArgs.GetInt( "rocketLastValid" ) != count ) {
		view.spawnArgs.SetInt( "rocketLastValid", count );
	}
	const idPhysics &physics = *target->GetPhysics( );
	idVec3			 origin	 = physics.GetOrigin( );
	if ( target->IsType( idActor::Type ) ) {
		// Native actors stand on the hull base. Raven's origin is 24 units up.
		origin.z += physics.GetBounds( )[ 0 ].z + 24;
	} else if ( arena && academy && target->IsType( jkxMount::Type ) ) {
		origin.z = jkx::VehicleOriginHeightJK3( origin.z );
	}
	const idVec3 point = arena ? origin : physics.GetOrigin( ) + physics.GetBounds( ).GetCenter( );
	int			 x, y;
	if ( arena && academy ) {
		idVec2 screen;
		if ( !jkx::WorldCoordToScreenCoordFloat( *camera, point, screen, true ) ) {
			return;
		}
		x = int( screen.x );
		y = int( screen.y );
	} else {
		const idVec3 delta = point - camera->vieworg;
		const float	 depth = delta * camera->viewaxis[ 0 ];
		if ( depth < .01f ) {
			return;
		}
		// Both Outcast variants and the Academy campaign use title-specific FOV ratios.
		const float ratio = academy ? 100 : 90;
		x				  = int( 320 - 320 * ( delta * camera->viewaxis[ 1 ] ) * ratio / ( depth * camera->fov_x ) );
		y				  = int( 240 - 240 * ( delta * camera->viewaxis[ 2 ] ) * ratio / ( depth * camera->fov_y ) );
	}
	const float zoom   = !arena && view.IsZoomed( ) ? view.DefaultFov( ) - camera->fov_x : 0;
	const float size   = jkx::rocketLock_t::Size( ( origin - camera->vieworg ).Length( ), zoom );
	const int	bottom = int( y + size * .5f );
	const char *title  = academy ? "jk3" : "jk2";
	if ( view.spawnArgs.GetInt( "rocketLockWedges" ) != count ) {
		view.spawnArgs.SetInt( "rocketLockWedges", count );
		const char *sound = va( "sound/%s/%s/%s", title, ride ? "vehicle" : "rocket", count == 8 ? "lock" : "tick" );
		jkx::SoundAtSpot( point, declManager->FindSound( sound, false ) );
	}
	if ( !count ) {
		return;
	}
	idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_LOCK );
	if ( !gui )
		return;
	gui->SetStateFloat( "pulse", idMath::Sin( gameLocal.time * .05f ) * .5f + .5f );
	gui->SetStateInt( "count", count );
	gui->SetStateFloat( "x", x );
	gui->SetStateFloat( "bottom", bottom );
	gui->SetStateFloat( "size", size );
	gui->StateChanged( gameLocal.time );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	gui->Redraw( gameLocal.time );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
