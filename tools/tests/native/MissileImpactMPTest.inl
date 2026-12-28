// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/MissileImpact.h"

static_assert( jkx::MissileGuardMP( false, false, 3 ) == jkx::missileGuardMP_t::Miss );
static_assert( jkx::MissileGuardMP( false, true, 1 ) == jkx::missileGuardMP_t::Absorb );
static_assert( jkx::MissileGuardMP( true, false, 1 ) == jkx::missileGuardMP_t::Absorb );
static_assert( jkx::MissileGuardMP( true, false, 3 ) == jkx::missileGuardMP_t::Reflect );
static_assert( jkx::MissileGuardMP( false, true, jkx::DeadSaberDefenseMP( 3, 5, -127 ) ) ==
			   jkx::missileGuardMP_t::Deflect );
static_assert( jkx::MissileGuardMP( false, true, jkx::DeadSaberDefenseMP( 1, 0, -1 ) ) ==
			   jkx::missileGuardMP_t::Reflect );
static_assert( jkx::MissileBladePoseMP( false, true, false ) == jkx::missilePoseMP_t::Check );
static_assert( jkx::MissileBladePoseMP( true, false, false ) == jkx::missilePoseMP_t::Check );
static_assert( jkx::MissileBladePoseMP( true, true, false ) == jkx::missilePoseMP_t::Quadrant );
static_assert( jkx::MissileBladePoseMP( true, true, true ) == jkx::missilePoseMP_t::None );

static_assert( jkx::FlechetteGrenadeMP( jkx::gameVariant_t::JK2MP, true ) );
static_assert( jkx::FlechetteGrenadeMP( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::FlechetteGrenadeMP( jkx::gameVariant_t::JK2SP, true ) );
static_assert( !jkx::FlechetteGrenadeMP( jkx::gameVariant_t::JK3SP, true ) );
static_assert( !jkx::FlechetteGrenadeMP( jkx::gameVariant_t::JK3MP, false ) );
static_assert( jkx::FlechettePowerMP( 1.0f, 20 ) == 3.0f );
static_assert( jkx::FlechettePowerMP( 1.0f, 60 ) == 1.0f );
static_assert( jkx::MissileSnapMP( 2.5f, 1 ) == 2 );
static_assert( jkx::MissileSnapMP( -2.5f, 1 ) == -1 );
static_assert( jkx::MissileSnapMP( -2.5f, -3 ) == -2 );

constexpr bool CheckFlechetteContactMP( ) {
	using event							  = jkx::flechetteEventMP_t;
	const jkx::flechetteBurstMP_t contact = jkx::FlechetteBurstMP( event::Contact, false );
	const jkx::flechetteBurstMP_t impact  = jkx::FlechetteBurstMP( event::Impact, true );
	const jkx::flechetteBurstMP_t fuse	  = jkx::FlechetteBurstMP( event::Fuse, false );
	return contact.apply && !contact.ignoreContact && !contact.countAccuracy && impact.apply && impact.ignoreContact &&
		   impact.countAccuracy && fuse.apply && !fuse.ignoreContact && !fuse.countAccuracy &&
		   !jkx::FlechetteBurstMP( event::Contact, true ).apply && !jkx::FlechetteBurstMP( event::Fuse, true ).apply;
}

static_assert( CheckFlechetteContactMP( ) );
