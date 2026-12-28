// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/Volley.h"

constexpr bool CheckVehicleFireClock( ) {
	int time = 0;
	if ( jkx::CheapWeaponFireJK3MP( time, 1, true, false ) || time != 100 ) {
		return false;
	}
	time = jkx::VehicleWeaponTimeJK3MP( time, 96 );
	if ( jkx::CheapWeaponFireJK3MP( time, 2, true, false ) ) {
		return false;
	}
	time = jkx::VehicleWeaponTimeJK3MP( time, 16 );
	if ( !jkx::CheapWeaponFireJK3MP( time, 2, true, false ) || time != 88 ) {
		return false;
	}
	time = jkx::VehicleWeaponTimeJK3MP( time, 96 );
	return !jkx::CheapWeaponFireJK3MP( time, 0, false, false ) && time == 0 &&
		   jkx::CheapWeaponFireJK3MP( time, 1, false, false ) && time == 100;
}

static_assert( CheckVehicleFireClock( ) );
static_assert( jkx::PendingMuzzleJK3MP( 500, 500 ) && !jkx::PendingMuzzleJK3MP( 501, 500 ) );
static_assert( !jkx::PendingMuzzleJK3MP( 0, 0 ) && !jkx::PendingAmmoJK3MP( 0, 0, 0 ) );
static_assert( jkx::PendingAmmoJK3MP( 499, 0, 500 ) && !jkx::PendingAmmoJK3MP( 500, 0, 500 ) );
static_assert( jkx::PendingAmmoJK3MP( 1500, 1001, 500 ) && !jkx::RechargeRoundJK3( 1600, 1101, 500, 1, 2 ) );
static_assert( !jkx::RechargeRoundJK3( 499, 0, 500, 1, 2 ) );
static_assert( jkx::RechargeRoundJK3( 500, 0, 500, 1, 2 ) );
static_assert( !jkx::RechargeRoundJK3( 1500, 0, 500, 2, 2 ) );
static_assert( !jkx::RechargeRoundJK3( 1500, 0, 0, 1, 2 ) );
static_assert( !jkx::VehicleLockReadyJK3( 1249, 2000 ) );
static_assert( jkx::VehicleLockReadyJK3( 1250, 2000 ) );
static_assert( !jkx::FighterCameraRayJK3MP( false, 40000 ) );
static_assert( !jkx::FighterCameraRayJK3MP( true, 20000 ) );
static_assert( jkx::FighterCameraRayJK3MP( true, 20001 ) );
static_assert( jkx::SightHeightJK3MP( true, 192 ) == 168 );
static_assert( jkx::SightHeightJK3MP( false, 192 ) == 0 );
static_assert( !jkx::CameraHitJK3MP( 0.02f, 100, 200, 3000 ) );
static_assert( jkx::CameraHitJK3MP( 0.03f, 100, 200, 501 ) );
static_assert( !jkx::CameraHitJK3MP( 0.03f, 100, 200, 500 ) );
static_assert( !jkx::PilotAimJK3SP( 0.95f, false ) );
static_assert( !jkx::PilotAimJK3SP( 1, true ) );
static_assert( jkx::PilotAimJK3SP( 0.96f, false ) );
static_assert( jkx::VehicleVolleyJK3SP( 6, 250, 1 ).fire == 2 );
static_assert( jkx::VehicleVolleyJK3SP( 6, 250, 2 ).fire == 6 );
static_assert( jkx::VehicleVolleyJK3MP( 768, 768, 0, 100, 0, false, 1, 1 ).wait == 512 );
static_assert( jkx::VehicleVolleyJK3MP( 768, 768, 512, 100, 0, false, 1, 1 ).wait == 256 );
static_assert( !jkx::VehicleVolleyJK3MP( 3, 2, 1, 100, 0, false, 1, 1 ).fire );
static_assert( !jkx::VehicleVolleyJK3MP( 3, 2, 1, 100, 1, true, 2, 1 ).fire );
static_assert( !jkx::VehicleVolleyJK3MP( 3, 3, 1, 100, 1, true, 1, 1 ).fire );
static_assert( jkx::VehicleVolleyJK3MP( 3, 3, 1, 100, 1, true, 2, 1 ).delay == 200 );
static_assert( jkx::VehicleVolleyJK3MP( 3, 3, 1, 100, 2, false, 2, 1 ).delay == 100 );
