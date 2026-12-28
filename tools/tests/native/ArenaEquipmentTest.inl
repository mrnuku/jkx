// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Holdable.h"
#include "../../../src/game/jkx/mp/DeathDrops.h"
#include "../../../src/game/jkx/jk3mp/Cloak.h"
#include "../../../src/game/jkx/jk3mp/SiegeLoadout.h"

static constexpr bool AcademyCloakClocks( ) {
	jkx::cloak_t cloak;
	if ( cloak.Admit( 100, false ) ) {
		return false;
	}
	cloak.carried = true;
	cloak.fuel	  = 4;
	if ( cloak.Admit( 100, true ) || !cloak.Admit( 100, false ) || cloak.toggle ) {
		return false;
	}
	cloak.Update( 100 );
	if ( cloak.fuel != 5 || !cloak.Admit( 100, true ) || cloak.Admit( 1100, true ) ) {
		return false;
	}
	cloak.active = true;
	if ( !cloak.Update( 101 ) || !cloak.Update( 301 ) || cloak.fuel != 4 || !cloak.Admit( 1101, true ) ) {
		return false;
	}
	cloak.fuel	 = 1;
	cloak.active = cloak.Update( 1101 );
	if ( cloak.active || cloak.fuel != 0 ) {
		return false;
	}
	cloak.Update( 1102 );
	cloak.Update( 1252 );
	return cloak.fuel == 1;
}

static_assert( AcademyCloakClocks( ) );
static_assert( jkx::CanGrabPowerupMP( 15, true, 0, true ) && !jkx::CanGrabPowerupMP( 14, true, 0, true ) );
static_assert( jkx::CanGrabPowerupMP( 12, false, 1, true ) && !jkx::CanGrabPowerupMP( 13, false, 1, true ) );
static_assert( jkx::CanGrabPowerupMP( 13, false, 2, true ) && !jkx::CanGrabPowerupMP( 12, false, 2, true ) );
static_assert( jkx::CanGrabPowerupMP( 13, false, 1, false ) && !jkx::CanGrabPowerupMP( 13, true, 2, false ) );
static_assert( jkx::PowerupDeadlineMP( 1099, 0, 25 ) == 26000 );
static_assert( jkx::PowerupDeadlineMP( 1099, 26000, -2 ) == 24000 );
static_assert( jkx::TimedPowerupActiveMP( 1099, 1099 ) && !jkx::TimedPowerupActiveMP( 1100, 1099 ) );
static_assert( !jkx::TimedPowerupActiveMP( 0, 0 ) && jkx::PowerupDeadlineMP( 1099, 1099, 1 ) == 2099 );
static_assert( jkx::MedPackHeal( true, 12, 100, true, true ) == 50 );
static_assert( jkx::MedPackHeal( true, 82, 100, true, true ) == 18 );
static_assert( jkx::MedPackHeal( true, 100, 100, true, true ) == 0 );
static_assert( jkx::MedPackHeal( true, 12, 100, true ) == 25 && jkx::MedPackHeal( true, 12, 100, false ) == 88 );
static_assert( jkx::SiegeHoldables( 16 ).medpacBig && !jkx::SiegeHoldables( 16 ).medpac );
static_assert( jkx::SiegeHoldables( 128 ).jetpack && jkx::SiegeHoldables( 2048 ).cloak );
static_assert( jkx::SiegeHoldables( 256 ).healthDispenser && !jkx::SiegeHoldables( 256 ).ammoDispenser );
static_assert( jkx::SiegeHoldables( 512 ).ammoDispenser && jkx::SiegeHoldables( 1024 ).eweb );
