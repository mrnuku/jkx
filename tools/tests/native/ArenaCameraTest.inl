// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaCamera.h"

constexpr bool CheckIntermissionInputMP( bool tracked ) {
	struct input_t {
		int forwardmove;
		int rightmove;
		int upmove;
		int buttons;
		int angles[ 3 ];
	};

	const input_t received = { 127, -80, 60, 7, { 15, 23, -10 } };
	input_t		  sampled  = received;
	jkx::IntermissionInputMP( sampled, 4, tracked );
	return sampled.buttons == 4 && !sampled.forwardmove && !sampled.rightmove && !sampled.upmove &&
		   sampled.angles[ 0 ] == ( tracked ? 15 : 0 ) && sampled.angles[ 1 ] == ( tracked ? 23 : 0 ) &&
		   sampled.angles[ 2 ] == ( tracked ? -10 : 0 ) && received.buttons == 7;
}

static_assert( CheckIntermissionInputMP( false ) );
static_assert( CheckIntermissionInputMP( true ) );
