// Copyright (C) 2026 JKX
#pragma once
#include "ForceRanks.h"

namespace jkx {

// Preserve knowledge granted by other holocrons, including a learned
// power with zero charges. Only the addressed rank and bit are replaced.
inline void WriteForceRankSP( idDict &args, const char *field, const char *rankKey, int rank ) {
	args.SetInt( "holocron_known", ScriptHolocronMaskSP( field, args.GetInt( "holocron_known" ), rank ) );
	args.SetInt( rankKey, rank );
}

inline bool ScriptPowerFlagSP( const char *field ) {
	return !idStr::Icmp( field, "SET_NO_FORCE" ) || !idStr::Icmp( field, "SET_NO_ACROBATICS" ) ||
		   !idStr::Icmp( field, "SET_NO_MINDTRICK" );
}

} // namespace jkx
