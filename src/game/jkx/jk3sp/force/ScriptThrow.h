#pragma once
#include "../../force/Powers.h"

namespace jkx {
inline const char *ThrowRequestKey( bool pull ) {
	return pull ? "script_force_pull" : "script_force_push";
}

inline bool ForcedThrowJK3( const idActor &caster, bool pull ) {
	return AcademyForce( caster ) && caster.spawnArgs.GetBool( ThrowRequestKey( pull ) );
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
}
