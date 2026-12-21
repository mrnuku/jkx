#include "src/game/jkx/mp/HeldForce.h"
#include "src/game/jkx/jk2mp/ForcePowers.h"

static_assert( jkx::GripReserveMP( 1 ) == 30 && jkx::GripReserveMP( 2 ) == 30 && jkx::GripReserveMP( 3 ) == 60 );
static_assert( !jkx::GripGaspMP( 1, 1500, true ) && !jkx::GripGaspMP( 2, 500, true ) );
static_assert( jkx::GripGaspMP( 2, 501, true ) && !jkx::GripGaspMP( 3, 501, false ) );
static_assert( jkx::LightningDamageMP( true, true, 3, 2 ) == 4 && jkx::LightningDamageMP( true, true, 3, 1 ) == 2 );
static_assert( jkx::LightningDamageMP( false, true, 3, 2 ) == 2 && jkx::LightningDamageMP( true, false, 3, 2 ) == 2 );
static_assert( jkx::LightningDamageMP( true, true, 2, 2 ) == 2 );

constexpr bool HeldForceClocksMP( ) {
	int sound = 0;
	if ( !jkx::GripSoundDueMP( 3000, 100, sound ) || sound != 1100 || jkx::GripSoundDueMP( 3000, 1100, sound ) ||
		 !jkx::GripSoundDueMP( 3000, 1101, sound ) || jkx::GripSoundDueMP( 3000, 3000, sound ) ) {
		return false;
	}
	int energy = 100;
	int until  = 500;
	int ready  = 0;
	return jkx::RunLightning( 2, true, false, 500, energy, until, ready ) && until == 1000 &&
		   !jkx::RunLightning( 2, true, false, 1001, energy, until, ready ) && !until && ready == 2501 && energy == 99;
}

static_assert( HeldForceClocksMP( ) );
