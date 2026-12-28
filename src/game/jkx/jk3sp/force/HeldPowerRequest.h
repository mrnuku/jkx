// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Q3_SetForcePower changes the held command, independently of the rank,
// current target and whether the receiver can start a cast this frame.
inline bool SetHeldPowerRequestJK3( idDict &args, const char *field, float value ) {
	const char *key = !idStr::Icmp( field, "SET_FORCE_GRIP" )		 ? "script_force_grip"
					  : !idStr::Icmp( field, "SET_FORCE_LIGHTNING" ) ? "script_force_lightning"
																	 : NULL;
	if ( !key || ( value != 0 && value != 1 ) ) {
		return false;
	}
	if ( value ) {
		args.SetBool( key, true );
	} else {
		args.Delete( key );
	}
	return true;
}

} // namespace jkx
