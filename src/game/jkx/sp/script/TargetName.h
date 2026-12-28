// Copyright (C) 2026 JKX
#pragma once

#include "../../common/script/TargetName.h"

namespace jkx {
inline idEntity *FindScriptTargetSP( const idEntity &owner, const char *name ) {
	for ( int i = 0; *name && i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( candidate && candidate->GetInstance( ) == owner.GetInstance( ) &&
			 !idStr::Icmp( name, ScriptTargetName( *candidate ) ) ) {
			return candidate;
		}
	}
	return NULL;
}
}
