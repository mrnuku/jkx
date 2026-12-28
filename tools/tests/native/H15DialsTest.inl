// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/Meter.h"

constexpr bool CheckDialTimers( ) {
	int	 next = 0;
	bool lit  = false;
	if ( !jkx::ArmorTic( 1, 24, 100, false, next, lit ) || next != 101 ||
		 !jkx::ArmorTic( 101, 24, 100, false, next, lit ) || jkx::ArmorTic( 102, 24, 100, false, next, lit ) ||
		 !jkx::ArmorTic( 103, 25, 100, false, next, lit ) || jkx::ArmorTic( 104, 0, 100, false, next, lit ) ) {
		return false;
	}
	next = 0;
	if ( jkx::ArmorTic( 1, 24, 100, true, next, lit ) || next != 401 ||
		 !jkx::ArmorTic( 401, 24, 100, true, next, lit ) || !jkx::ArmorTic( 402, 24, 100, true, next, lit ) ||
		 jkx::ArmorTic( 403, 24, 100, true, next, lit ) || !jkx::ArmorTic( 404, 25, 100, true, next, lit ) ) {
		return false;
	}
	next = 0;
	return jkx::ForceWarningCue( 100, 1100, next ) && !jkx::ForceWarningCue( 500, 1100, next ) &&
		   jkx::ForceWarningCue( 501, 1100, next ) && jkx::ForceWarningCue( 902, 1100, next ) &&
		   !jkx::ForceWarningCue( 1100, 1100, next ) && next == 0;
}

static_assert( CheckDialTimers( ) );
static_assert( jkx::MeterStyle( 5, false, false ) == 0 && jkx::MeterStyle( 5, false, true ) == -1 );
static_assert( jkx::MeterStyle( 4, true, false ) == 2 && jkx::MeterStyle( 6, true, true ) == 1 &&
			   jkx::MeterStyle( 7, true, false ) == 1 && jkx::MeterStyle( 0, false, true ) == -1 );
static_assert( jkx::ForceGlow( -1, 1.5f ) == .625f && jkx::ForceGlow( 1, 2 ) == 1 );
