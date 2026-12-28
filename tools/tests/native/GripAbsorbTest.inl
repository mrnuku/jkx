// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceEligibility.h"

namespace {
constexpr bool GripAbsorbMP( bool academy ) {
	using power				 = jkx::forceLoadout_t;
	jkx::forceUseMP_t caster = { academy, false, false, false, false, false };
	if ( caster.GripAbsorbed( power::Grip, false, 101, 100 ) != academy ||
		 caster.GripAbsorbed( power::Grip, false, 100, 100 ) != academy ||
		 caster.GripAbsorbed( power::Grip, false, 99, 100 ) || caster.GripAbsorbed( power::Grip, false, 0, 0 ) ||
		 caster.GripAbsorbed( power::Grip, true, 101, 100 ) ||
		 caster.GripAbsorbed( power::Lightning, false, 101, 100 ) ) {
		return false;
	}
	// A suppressed caster cannot trigger the victim's Absorb cue.
	caster.suppressed = true;
	return !caster.GripAbsorbed( power::Grip, false, 101, 100 );
}

static_assert( GripAbsorbMP( false ) && GripAbsorbMP( true ) );
}
