// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/MissileFlight.h"

constexpr bool FlechetteRestX121MP( jkx::gameVariant_t variant ) {
	const bool pellet = jkx::FlechetteFlightMP( variant, false, true );
	return pellet && jkx::FlechetteFlightMP( variant, true, false ) &&
		   !jkx::FlechetteFlightMP( variant, false, false ) && jkx::RestingGrenadeMP( pellet, false, true, true ) &&
		   !jkx::RestingGrenadeMP( pellet, true, true, true ) && !jkx::RestingGrenadeMP( pellet, false, false, true ) &&
		   jkx::GrenadeCorrectionMP( pellet, false, true, false, false ) == jkx::grenadeCorrectionMP_t::Hold &&
		   jkx::GrenadeCorrectionMP( pellet, false, false, true, true ) == jkx::grenadeCorrectionMP_t::Resume;
}

static_assert( FlechetteRestX121MP( jkx::gameVariant_t::JK2MP ) );
static_assert( FlechetteRestX121MP( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::FlechetteFlightMP( jkx::gameVariant_t::JK2SP, false, true ) );
static_assert( !jkx::FlechetteFlightMP( jkx::gameVariant_t::JK3SP, true, false ) );

#include "../../../src/game/jkx/jk3mp/hud/Radar.h"

struct asteroidTestX121_t {
	int hit;
	int last = 0;

	constexpr float operator( )( int time ) {
		last = time;
		return time == hit ? 1200.0f : 1201.0f;
	}
};

constexpr bool AsteroidX121MP( ) {
	asteroidTestX121_t next = { 4500 };
	asteroidTestX121_t late = { 5000 };
	return jkx::AsteroidDangerJK3MP( 1199, next ) && !next.last && jkx::AsteroidDangerJK3MP( 1200, next ) &&
		   next.last == 4500 && !jkx::AsteroidDangerJK3MP( 1200, late ) && late.last == 4500;
}

static_assert( AsteroidX121MP( ) );
static_assert( jkx::AsteroidInRangeJK3MP( 10200, 201 ) && !jkx::AsteroidInRangeJK3MP( 10200, 200 ) );
static_assert( jkx::AsteroidAlarmJK3MP( 3333 ) == 100 && jkx::AsteroidAlarmJK3MP( 3334 ) == 400 );
static_assert( jkx::AsteroidAlarmJK3MP( 6600 ) == 400 && jkx::AsteroidAlarmJK3MP( 6601 ) == 1000 );
static_assert( jkx::AsteroidIconJK3MP( 1 ) == 9 * 0.2f && jkx::AsteroidIconJK3MP( 6100 ) == 27 );
