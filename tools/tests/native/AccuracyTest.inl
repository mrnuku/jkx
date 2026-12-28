// Copyright (C) 2026 JKX
#include "src/game/jkx/combat/Accuracy.h"

namespace {
constexpr bool AccuracyContacts( ) {
	using namespace jkx;
	if ( !LogAccuracyHit( true, false, true, true, 1, false ) ||
		 LogAccuracyHit( false, false, true, true, 100, false ) ||
		 LogAccuracyHit( true, true, true, true, 100, false ) ||
		 LogAccuracyHit( true, false, false, true, 100, false ) ||
		 LogAccuracyHit( true, false, true, false, 100, false ) ||
		 LogAccuracyHit( true, false, true, true, 0, false ) ||
		 LogAccuracyHit( true, false, true, true, 100, true ) ) {
		return false;
	}
	// A reflected bolt has a different owner. Only MP scores for that owner.
	if ( AccuracyImpact( false, false, true, 0 ) || !AccuracyImpact( false, true, true, 0 ) ||
		 !AccuracyImpact( true, false, true, 0 ) ) {
		return false;
	}
	// An ally and then two enemies in one blast. Only the first enemy counts.
	int hits = 0;
	hits += AccuracyImpact( true, true, false, hits );
	hits += AccuracyImpact( true, true, true, hits );
	hits += AccuracyImpact( true, true, true, hits );
	return hits == 1;
}

constexpr bool AccuracyWeapons( jkx::gameTitle_t title ) {
	using namespace jkx;
	const bool academy = title == GAME_JK3;
	return AccuracyLoggableWeapon( title, weapon_t::WP_BLASTER_PISTOL, true ) == academy &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_CONCUSSION, false ) == academy &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_BRYAR_PISTOL, true ) &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_BLASTER, true ) &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_ROCKET_LAUNCHER, true ) &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_DISRUPTOR, false ) &&
		   AccuracyLoggableWeapon( title, weapon_t::WP_REPEATER, false ) &&
		   !AccuracyLoggableWeapon( title, weapon_t::WP_REPEATER, true ) &&
		   !AccuracyLoggableWeapon( title, weapon_t::WP_THERMAL, false ) &&
		   !AccuracyLoggableWeapon( title, weapon_t::WP_DEMP2, true ) &&
		   !AccuracyLoggableWeapon( title, weapon_t::WP_FLECHETTE, true ) &&
		   MissionShots( title, weapon_t::WP_FLECHETTE, true, 2 ) == 2 &&
		   MissionShots( title, weapon_t::WP_FLECHETTE, false, 5 ) == 5 &&
		   MissionShots( title, weapon_t::WP_BOWCASTER, false, 3 ) == 3 &&
		   MissionShots( title, weapon_t::WP_BOWCASTER, true, 1 ) == 1 &&
		   MissionShots( title, weapon_t::WP_TRIP_MINE, false, 1 ) == 0;
}
static_assert( AccuracyContacts( ) );
static_assert( AccuracyWeapons( jkx::GAME_JK2 ) );
static_assert( AccuracyWeapons( jkx::GAME_JK3 ) );
static_assert( jkx::AccuracyShotsMP( jkx::weapon_t::WP_STUN_BATON ) == 0 );
static_assert( jkx::AccuracyShotsMP( jkx::weapon_t::WP_MELEE ) == 0 );
static_assert( jkx::AccuracyShotsMP( jkx::weapon_t::WP_SABER ) == 0 );
static_assert( jkx::AccuracyShotsMP( jkx::weapon_t::WP_FLECHETTE ) == 5 );
static_assert( jkx::AccuracyShotsMP( jkx::weapon_t::WP_BOWCASTER ) == 1 );
} // namespace
