// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven's TID_MOVE_NAV belongs to the receiver. A new assignment releases
// the previous join even if its physical motion continues independently.
inline void AssignMoveTask( idDict &args ) {
	const int serial = args.GetInt( "navgoal_serial" );
	args.SetInt( "navgoal_serial", serial >= 16777215 ? 1 : serial + 1 );
	args.Delete( "script_move_task" );
	args.Delete( "script_move_with_angles" );
	args.Delete( "roff_assignment" );
}

}
