// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/StationPolicy.h"

// A held use at the exact SP packet deadline replaces the pending stop
// without moving the next packet. Both campaigns use the same event tail.
static_assert( !jkx::StationReady( 600, jkx::StationDeadline( 500, true ) ) );
static_assert( jkx::StationReady( 601, jkx::StationDeadline( 500, true ) ) );
static_assert( 600 + jkx::StationLoopDelay( false, false ) == 1100 );
static_assert( 600 + jkx::StationLoopDelay( false, true ) == 1100 );

// Outcast checks only on a recharge tick. Academy polls every frame,
// including a release at the exact deadline or an invalidated activator.
static_assert( jkx::StationLoopDelay( true, false ) == 50 );
static_assert( !jkx::StationStopsMP( false, 550, 550, false, false ) );
static_assert( jkx::StationStopsMP( false, 551, 550, true, true ) );
static_assert( jkx::StationLoopDelay( true, true ) == 500 );
static_assert( !jkx::StationStopsMP( true, 1000, 1000, true, true ) );
static_assert( jkx::StationStopsMP( true, 1001, 1000, true, true ) );
static_assert( jkx::StationStopsMP( true, 1000, 1000, true, false ) );
static_assert( jkx::StationStopsMP( true, 600, 1000, false, false ) );

static_assert( jkx::StationCapacity( jkx::station_t::SHIELD, false, false, 1, 0, true ) == 75 );
static_assert( jkx::StationCapacity( jkx::station_t::AMMO, false, true, 2, 0, false ) == 50 );
static_assert( jkx::StationCapacity( jkx::station_t::SHIELD, true, false, 2, 0, true ) == 50 );
static_assert( jkx::StationCapacity( jkx::station_t::HEALTH, true, false, 0, 0, false ) == 100 );
static_assert( jkx::StationCapacity( jkx::station_t::AMMO, true, true, 0, 0, false ) == 200 );
static_assert( jkx::StationCapacity( jkx::station_t::AMMO, true, true, 0, 0, true ) == 0 );
static_assert( jkx::StationReserveJK3MP( 0, 200 ) == 0 );
static_assert( jkx::StationReserveJK3MP( 97, 200 ) == 97 );
static_assert( jkx::StationReserveJK3MP( 1000000, 1000000 ) == 1000000 );
static_assert( jkx::StationReserveJK3MP( 201, 200 ) == 0 );
static_assert( jkx::StationReserveJK3MP( -1, 200 ) == 0 );
static_assert( jkx::StationRateMP( jkx::station_t::SHIELD, false, false, 0 ) == 3000 );
static_assert( jkx::StationRateMP( jkx::station_t::AMMO, true, true, 0 ) == 100 );
static_assert( jkx::StationRateMP( jkx::station_t::AMMO, false, true, 400 ) == 0 );
static_assert( jkx::StationRateMP( jkx::station_t::SHIELD, true, true, 400 ) == 400 );
static_assert( !jkx::StationRecharges( true, true, 2000, 1000 ) );
static_assert( !jkx::StationRecharges( true, false, 1000, 1000 ) );
static_assert( jkx::StationRecharges( false, true, 2000, 1000 ) );
static_assert( jkx::StationRecharges( true, false, 1001, 1000 ) );
static_assert( jkx::StationPacket( 8, 10, 2 ) == 2 );
static_assert( jkx::StationPacket( 8, 10, 5 ) == 5 );
static_assert( jkx::StationPacket( 1, 10, 5 ) == 1 );
static_assert( jkx::StationAmmoJK2MP( 300, 2, 510 ) == 302 );
static_assert( jkx::StationAmmoJK2MP( 509, 2, 510 ) == 510 );
static_assert( jkx::StationAmmoJK2MP( 510, 2, 511 ) == 511 );
static_assert( jkx::StationAmmoJK2MP( -1, 2, 510 ) == -1 );

static_assert( jkx::StationLimitMP( false, 3, 125, 25 ).maximum == 125 );
static_assert( !jkx::StationLimitMP( false, 3, 125, 0 ).denied );
static_assert( jkx::StationLimitMP( true, -1, 100, 25 ).maximum == 100 );
static_assert( !jkx::StationLimitMP( true, -1, 100, 0 ).denied );
static_assert( jkx::StationLimitMP( true, 0, 100, 0 ).maximum == 0 );
static_assert( !jkx::StationLimitMP( true, 0, 100, 0 ).denied );
static_assert( jkx::StationLimitMP( true, 1, 100, 0 ).denied );
static_assert( jkx::StationLimitMP( true, 1, 100, 25 ).maximum == 25 );
static_assert( jkx::StationLimitMP( true, 1, 75, 150 ).maximum == 150 );

constexpr bool CheckVitalsMP( ) {
	int charge = 6;
	return jkx::StationVitalMP( charge, 20, true, false, false ) == 5 && charge == 6 &&
		   jkx::StationVitalMP( charge, 20, false, false, false ) == 2 && charge == 4 &&
		   jkx::StationVitalMP( charge, 20, true, true, true ) == 2 && charge == 4 &&
		   jkx::StationVitalMP( charge, 1, true, true, false ) == 1 && charge == 3 &&
		   jkx::StationVitalMP( charge, 20, true, false, false ) == 3 && charge == 3;
}

static_assert( CheckVitalsMP( ) );

constexpr bool CheckAmmoFloorJK3MP( ) {
	jkx::stationAmmo_t state{ 12 };
	if ( jkx::StationAmmoJK3MP( state, 300, 300, true, false, false ) != 300 || state.charge != 12 ||
		 jkx::StationAmmoJK3MP( state, 0, 300, true, false, false ) != 15 || state.charge != 9 || state.stop ||
		 jkx::StationAmmoJK3MP( state, 300, 300, true, false, false ) != 300 || state.charge != 6 ||
		 jkx::StationAmmoJK3MP( state, 10, 25, true, false, true ) != 10 || state.charge != 6 ||
		 jkx::StationAmmoJK3MP( state, 0, 800, true, false, false ) != 40 || state.charge != 0 || !state.stop ) {
		return false;
	}
	jkx::stationAmmo_t noDrain{ 1 };
	return jkx::StationAmmoJK3MP( noDrain, 10, 25, false, true, true ) == 12 && noDrain.charge == 1 &&
		   jkx::StationAmmoJK3MP( noDrain, 298, 300, true, true, false ) == 300 && noDrain.charge == 1 &&
		   jkx::StationAmmoJK3MP( noDrain, 0, 300, false, true, false ) == 30 && noDrain.charge == 1;
}

static_assert( CheckAmmoFloorJK3MP( ) );

constexpr bool CheckDoubleStationJK3MP( ) {
	jkx::stationAmmo_t state{ 12 };
	state.doubleAmmo = true;
	if ( jkx::StationAmmoJK3MP( state, 500, 300, true, false, false ) != 515 || state.charge != 9 || state.stop ||
		 jkx::StationAmmoJK3MP( state, 598, 300, true, false, false ) != 600 || state.charge != 6 ||
		 jkx::StationAmmoJK3MP( state, 10, 25, true, false, true ) != 10 || state.charge != 6 ||
		 jkx::StationAmmoJK3MP( state, 19, 10, true, false, false ) != 20 || state.charge != 5 ) {
		return false;
	}
	jkx::stationAmmo_t wall{ 1 };
	wall.doubleAmmo = true;
	return jkx::StationAmmoJK3MP( wall, 300, 300, false, false, false ) == 300 && wall.stop &&
		   jkx::StationAmmoJK3MP( wall, 550, 300, false, false, false ) == 550 &&
		   jkx::StationAmmoJK3MP( state, 800, 800, true, false, false ) == 840 && state.stop && !state.charge;
}

static_assert( CheckDoubleStationJK3MP( ) );
