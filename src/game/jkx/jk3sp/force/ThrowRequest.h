// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

inline const char *ThrowRequestKey( bool pull ) {
	return pull ? "script_force_pull" : "script_force_push";
}

inline bool SetThrowRequestJK3( idDict &args, const char *field, float value ) {
	const bool pull = !idStr::Icmp( field, "SET_FORCE_PULL" );
	if ( !pull && idStr::Icmp( field, "SET_FORCE_PUSH" ) ) {
		return false;
	}
	if ( value != 0.0f ) {
		args.SetBool( ThrowRequestKey( pull ), true );
	} else {
		args.Delete( ThrowRequestKey( pull ) );
	}
	return true;
}

// WP_CheckForcedPowers visits Push before Pull. Leave the bit set
// through the attempt so defenders suppress the ordinary counter,
// then consume it even if the actor could not start a cast.
template<class Cast> inline void CheckForcedThrowsJK3( idDict &args, const Cast &cast ) {
	for ( int i = 0; i < 2; ++i ) {
		const bool	pull = i != 0;
		const char *key	 = ThrowRequestKey( pull );
		if ( args.GetBool( key ) ) {
			cast( pull );
			args.Delete( key );
		}
	}
}

} // namespace jkx
