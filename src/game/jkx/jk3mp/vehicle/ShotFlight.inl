// Copyright (C) 2026 JKX
namespace jkx {

static bool VehicleFlightCueJK3MP( const idProjectile &shot ) {
	return gameLocal.isMultiplayer && gameLocal.GameVariant( ) == gameVariant_t::JK3MP &&
		   *shot.spawnArgs.GetString( "fx_vehicle_flight" );
}

// CG_Missile issues one detached shotFX per visible missile each frame,
// including when a separate model is present. The effect's repeatDelay is
// for looping runners, not the projectile's presentation clock.
static void VehicleShotFlightJK3MP( idProjectile &shot, const idVec3 &position, int &lastFrame ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || lastFrame == gameLocal.framenum || shot.IsHidden( ) || shot.fl.networkStale ||
		 viewer->GetInstance( ) != shot.GetInstance( ) ) {
		return;
	}
	const int area = gameLocal.pvs.GetPVSArea( position );
	if ( area < 0 ) {
		return;
	}
	const pvsHandle_t current = gameLocal.clientsPVS[ viewer->entityNumber ];
	const pvsHandle_t pvs	  = current.i < 0 ? gameLocal.GetClientPVS( viewer, PVS_NORMAL ) : current;
	const bool		  visible = pvs.i >= 0 && gameLocal.pvs.InCurrentPVS( pvs, area );
	if ( current.i < 0 && pvs.i >= 0 ) {
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( !visible ) {
		return;
	}
	idVec3 forward = shot.GetPhysics( )->GetLinearVelocity( );
	if ( !forward.Normalize( ) ) {
		forward.Set( 0, 0, 1 );
	}
	lastFrame = gameLocal.framenum;
	gameLocal.PlayEffect( shot.spawnArgs, "fx_vehicle_flight", position, forward.ToMat3( ) );
}

} // namespace jkx
