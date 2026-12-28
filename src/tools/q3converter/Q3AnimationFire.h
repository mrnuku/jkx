// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// CG_PlayerAnimEventDo sends a client weapon cue. It does not fire an NPC
// attack. The shipped cinematic rows are all unconditional LOWEREVENTS.
inline const char *AnimationFireEvent( bool upper, int alternate, int probability ) {
	if ( upper || ( alternate != 0 && alternate != 1 ) || ( probability != 0 && probability != 100 ) ) {
		return NULL;
	}
	return alternate ? "jkxAnimFireAlternate" : "jkxAnimFirePrimary";
}

// Raven offsets start at zero. The exported MD5 clip plays in sample order
// even when its source animation runs backwards.
inline int AnimationCueFrame( int samples, int offset ) {
	if ( offset < 0 || ( samples < 0 ? -offset <= samples : offset >= samples ) ) {
		return 0;
	}
	return samples < 0 ? -( samples + offset ) : offset + 1;
}

}
