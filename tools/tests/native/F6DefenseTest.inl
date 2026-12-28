// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceDefense.h"
#include "src/game/jkx/mp/MovementSpeed.h"

constexpr bool DefenseChecksMP( ) {
	int energy = 0;
	if ( jkx::AbsorbConversionMP( 3, 0, 20, energy ) != -1 || energy ||
		 jkx::AbsorbConversionMP( 3, 2, 20, energy ) != 1 || energy != 12 ||
		 jkx::AbsorbConversionMP( 1, 3, 0, energy ) || energy != 12 || jkx::AbsorbConversionMP( 1, 1, 1, energy ) ||
		 energy != 13 || jkx::AbsorbConversionMP( 3, 3, 60, energy ) || energy != 73 ||
		 jkx::AbsorbConversionMP( 3, 3, 60, energy ) || energy != 100 ) {
		return false;
	}
	if ( jkx::ProtectDamageMP( 501, 3, true, energy ) != 80 || energy != 50 ||
		 jkx::ProtectDamageMP( 3, 2, false, energy ) != 2 || energy != 48 ||
		 jkx::ProtectDamageMP( 100, 1, false, energy ) != 112 || energy != 0 ) {
		return false;
	}
	jkx::speedMP_t outcast( false );
	jkx::speedMP_t academy( true );
	outcast.Force( false, false, 1.5f, false, false, true, false );
	academy.Force( false, false, 1.7f, false, false, true, false );
	return outcast.speed == 487 && academy.speed == 425;
}

static_assert( DefenseChecksMP( ) );
static_assert( jkx::LightningImmunityMP( 0 ) == 400 && jkx::LightningImmunityMP( 1 ) == 300 &&
			   jkx::LightningImmunityMP( 2 ) == 100 && !jkx::LightningImmunityMP( -1 ) );
static_assert( jkx::RageHealthDamageMP( 80, 3, 20, true ) == 19 && jkx::RageHealthDamageMP( 80, 3, 20, false ) == 80 );
