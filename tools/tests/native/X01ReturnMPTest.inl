// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Recovery.h"
#include "src/game/jkx/mp/ItemTouch.h"
#include "src/game/jkx/mp/Pickup.h"

namespace {
constexpr bool TouchNPCX01( const char *kind, int flags, bool unarmed, int now, bool forced = false ) {
	const bool recovery = jkx::RecoverDropJK3MP( true, false, unarmed, true, forced, 0, 0, 0, now );
	return jkx::ItemClassJK3MP( kind ) && jkx::ItemPermissionJK3MP( flags, recovery );
}

static_assert( TouchNPCX01( "jedi", 4, false, 1 ) );
static_assert( !TouchNPCX01( "stormtrooper", 2, true, 2999 ) );
static_assert( TouchNPCX01( "stormtrooper", 0, true, 3000 ) );
static_assert( !TouchNPCX01( "stormtrooper", 0, true, 3000, true ) );
static_assert( TouchNPCX01( "stormtrooper", 5, true, 3000, true ) );
static_assert( !TouchNPCX01( "R2D2", 4, true, 3000 ) );
static_assert( !TouchNPCX01( "wampa", 4, false, 1 ) );
static_assert( !TouchNPCX01( "sentry", 4, true, 3000 ) );
static_assert( !jkx::ItemPermissionJK3MP( 0, false ) && jkx::ItemPermissionJK3MP( 4, false ) );
static_assert( !jkx::CanGrabArenaWeapon( true, 1, true, 1, 300 ) );
static_assert( jkx::CanGrabArenaWeapon( true, 1, false, 300, 300 ) );
static_assert( !jkx::CanGrabArenaWeapon( true, 11, false, 10, 10 ) );
static_assert( !jkx::PlayerTouchesItemMP( -50, 0, 0, false ) && jkx::PlayerTouchesItemMP( -50, 36, 36, true ) );
}
