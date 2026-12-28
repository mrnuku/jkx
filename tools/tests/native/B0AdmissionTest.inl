// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotAdmission.h"

constexpr bool CheckBotAdmission( ) {
	jkx::botSpawnQueue_t queue;
	if ( queue.Add( 0, 100, 0 ) || queue.Add( 0, 100, 2147483647 ) ) {
		return false;
	}
	for ( int i = 0; i < 16; i++ ) {
		if ( !queue.Add( i, 100, 25 + i ) ) {
			return false;
		}
	}
	if ( queue.Add( 16, 100, 10 ) || queue.Due( 124 ) || queue.Due( 125 ) != 1 ) {
		return false;
	}
	return queue.Cancel( 0 ) && !queue.Cancel( 0 ) && !queue.Due( 125 ) && queue.Add( 0, 126, 50 ) &&
		   queue.Due( 175 ) == 15 && queue.Due( 176 ) == 16;
}

static_assert( CheckBotAdmission( ) );
static_assert( jkx::MinimumPlayersJK2( 8, 8, false ) == 7 );
static_assert( jkx::MinimumPlayersJK2( 4, 9, true ) == 3 );
static_assert( jkx::MinimumPlayersJK2( 2, 8, true ) == 2 );
