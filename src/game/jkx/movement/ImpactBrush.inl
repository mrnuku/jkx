// Copyright (C) 2026 JKX
#pragma once

#include "Impact.h"

namespace jkx {
// DoImpact treats glass-metal as fragile for force scaling. Only actual
// glass is excluded from architecture when calculating self injury.
static bool EasyBrushImpact( gameVariant_t variant, const idEntity &other, bool &glass ) {
	const idDict &args = other.spawnArgs;
	glass = false;
	if ( !args.GetBool( "breakable" ) ) {
		return false;
	}
	const int material = args.GetInt( "q3_material" );
	glass = args.GetBool( "breakable_glass" ) || material == 1;
	const bool grate = args.GetBool( "breakable_grate" ) || material == 12;
	const int flags = args.GetInt( "q3_spawnflags", args.GetBool( "breakable_thin" ) ? "8" : "0" );
	return EasyBreakBrush( variant, glass || material == 6, grate, flags, other.health );
}
} // namespace jkx
