#include "../../gamesys/Projection.h"
#include "../../vehicle/Volley.h"

// CG_DrawRotatePic rotates around the upper right corner, not the quad centre.
static void RocketWedge( float x, float y, float size, int index, const idMaterial *material ) {
	const float angle = index * idMath::PI / 4;
	const float c	  = idMath::Cos( angle );
	const float s	  = idMath::Sin( angle );
	idDrawVert	vertices[ 4 ];
	for ( int i = 0; i < 4; i++ ) {
		const float u = i == 1 || i == 2 ? 1 : 0;
		const float v = i >= 2 ? 1 : 0;
		vertices[ i ].Clear( );
		vertices[ i ].xyz.Set( x + size * ( c * ( u - 1 ) - s * v ), y + size * ( s * ( u - 1 ) + c * v ), 0 );
		vertices[ i ].st.Set( u, v );
		vertices[ i ].SetColor( 0xffffffff );
	}
	static const glIndex_t indices[] = { 3, 0, 2, 2, 0, 1 };
	renderSystem->SetColor4( 1, 0, 0, .2f + .1f * index );
	renderSystem->DrawStretchPic( vertices, indices, 4, 6, material, false );
}

static const idEntity *VehicleLockJK3MP( idPlayer &view, rvVehicle &ride, int &count ) {
	// TrackMissileJK3MP currently belongs to the authoritative seat only.
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 !ride.IsType( jkxMount::Type ) || !static_cast<jkxMount &>( ride ).OwnsSeatMP( view ) ) {
		return NULL;
	}
	const idDict		 &args = ride.spawnArgs;
	const int			  bank = args.GetInt( "chargingBank" );
	idEntityPtr<idEntity> lock;
	if ( !bank || !lock.SetSpawnId( args.GetInt( "rocketTarget" ) ) ) {
		return NULL;
	}
	const idEntity *target = lock.GetEntity( );
	if ( !target || target->GetInstance( ) != view.GetInstance( ) ) {
		return NULL;
	}
	const idStr	  weapon = args.GetString( va( "veh_weap%d", bank ) );
	const idDict *info	 = gameLocal.FindEntityDefDict( va( "jk3_vehicle_weapon_%s", weapon.c_str( ) ), false );
	if ( !info ) {
		return NULL;
	}
	const int  start  = args.GetInt( "rocketLockTime" );
	const bool frozen = args.GetBool( "rocketLockFrozen" );
	if ( !jkx::DrawLockMP( gameLocal.time - start, frozen ) ) {
		return NULL;
	}
	const int acquired = jkx::rocketLock_t::VehicleWedges( gameLocal.time - start, info->GetInt( "veh_lockOnTime" ) );
	count			   = jkx::LockSampleJK3MP( start, frozen, acquired, view.spawnArgs.GetInt( "rocketLastValid" ) );
	return count < 0 ? NULL : target;
}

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
	const idMaterial *wedge = declManager->FindMaterial( va( "%s/classic/wedge", title ), false );
	if ( !count || !wedge ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	for ( int i = 0; i < count; i++ ) {
		RocketWedge( x, bottom - size, size, i, wedge );
	}
	if ( count == 8 ) {
		const idMaterial *lock = declManager->FindMaterial( va( "%s/classic/lock", title ), false );
		if ( lock ) {
			const float pulse = idMath::Sin( gameLocal.time * .05f ) * .5f + .5f;
			renderSystem->SetColor4( pulse, pulse, pulse, 1 );
			renderSystem->DrawStretchPic( x - size, bottom - size * 2, size * 2, size * 2, 0, 0, 1, 1, lock );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
