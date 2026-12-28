// Copyright (C) 2026 JKX
#pragma once

#include <string>

bool RetainedUI_UsesPickupPreference( const std::string &name );

// The retained choice is Off / Always / Smart. Jedi Knight orders its
// corresponding pickup policies as Off / Safe / Best. The swap is symmetric.
constexpr int RetainedUI_PickupChoice( int value ) {
	return value == 1 ? 2 : value == 2 ? 1 : 0;
}

static_assert( RetainedUI_PickupChoice( 0 ) == 0 && RetainedUI_PickupChoice( 1 ) == 2 &&
			   RetainedUI_PickupChoice( 2 ) == 1 );
