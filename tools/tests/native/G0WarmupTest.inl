// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/Warmup.h"

static_assert( jkx::WarmupJK2MP( GAME_DM, true, 20 ) );
static_assert( jkx::WarmupJK2MP( GAME_TDM, true, 1 ) );
static_assert( jkx::WarmupJK2MP( GAME_CTF, true, 20 ) );
static_assert( !jkx::WarmupJK2MP( GAME_DM, false, 20 ) );
static_assert( !jkx::WarmupJK2MP( GAME_DM, true, 0 ) );
static_assert( !jkx::WarmupJK2MP( GAME_DUEL, true, 20 ) );
static_assert( !jkx::WarmupJK2MP( GAME_TOURNEY, true, 20 ) );
static_assert( !jkx::WarmupJK2MP( GAME_HORDE, true, 20 ) );

constexpr bool CheckOutcastWarmup( ) {
	int end = 0;
	if ( !jkx::WaitForWarmupJK2MP( 100, 20, false, false, 1, 1, 0, end ) || end ||
		 !jkx::WaitForWarmupJK2MP( 200, 20, false, false, 2, 2, 0, end ) || end != 19200 ||
		 jkx::WarmupSecondsJK2MP( 200, end ) != 20 || jkx::WarmupSecondsJK2MP( 201, end ) != 19 ) {
		return false;
	}
	// A duration edit, even back to the same value, restarts the clock.
	if ( !jkx::WaitForWarmupJK2MP( 1000, 20, true, false, 2, 2, 0, end ) || end != 20000 ||
		 !jkx::WaitForWarmupJK2MP( 20000, 20, false, false, 2, 2, 0, end ) ||
		 jkx::WarmupSecondsJK2MP( 20000, end ) != 1 ||
		 jkx::WaitForWarmupJK2MP( 20001, 20, false, false, 2, 2, 0, end ) ) {
		return false;
	}
	// CTF must regain both teams before starting over.
	return jkx::WaitForWarmupJK2MP( 20002, 20, false, true, 2, 0, 2, end ) && !end &&
		   jkx::WaitForWarmupJK2MP( 20100, 1, true, true, 2, 1, 1, end ) && end == 20100 &&
		   !jkx::WaitForWarmupJK2MP( 20101, 0, true, true, 2, 1, 1, end ) && !end &&
		   jkx::WaitForWarmupJK2MP( 20200, 0x7fffffff, true, true, 2, 1, 1, end ) && end == 0x7fffffff;
}

static_assert( CheckOutcastWarmup( ) );
