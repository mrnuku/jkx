// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberEntry.h"
#include "../../../src/game/jkx/mp/SaberPressure.h"

static_assert( jkx::NPCLockReadyJK3MP( true, false, 0, false, false, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( false, false, 0, false, false, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( true, true, 0, false, false, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( true, false, 2, false, false, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( true, false, 0, true, false, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( true, false, 0, false, true, false ) );
static_assert( !jkx::NPCLockReadyJK3MP( true, false, 0, false, false, true ) );

// Interim NPC frames release attack but keep spending the existing hit bank.
static constexpr bool J9NPCPressure( ) {
	int hits = jkx::BankLockTapJK3MP( 0, jkx::LockTapJK3MP( 6, 0, false, 1, 0 ), false, 0 );
	if ( jkx::LockPressureJK3MP( hits, 2 ) != 3 || hits != 2 ) {
		return false;
	}
	hits += jkx::LockPushHitsMP( 3 );
	return jkx::LockPressureJK3MP( hits, 2 ) == 3 && hits == 7;
}

static_assert( J9NPCPressure( ) );
