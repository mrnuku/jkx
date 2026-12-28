// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {

// CG_PlayerAnimSounds and CG_PlayerAnimEventDo leave missing precache
// entries silent. These particular hand-loss rows have no stock recordings.
// Check only after trying both extensions. Neither the separate armored
// bodyfalls nor another actor's death voice is an alias for these samples.
inline bool MissingGestureBank( bool outcast, const char *actor, const char *clip, int offset, const char *stem,
								int first, int last ) {
	if ( first != 1 || idStr::Icmp( clip, "BOTH_RIGHTHANDCHOPPEDOFF" ) ) {
		return false;
	}
	if ( outcast && !idStr::Icmp( actor, "shadowtrooper" ) ) {
		return last == 3 && !idStr::Icmp( stem, "chars/shadowtrooper/misc/death" ) &&
			   ( offset == 25 || offset == 64 || offset == 88 || offset == 100 );
	}
	return offset == 110 && last == 2 && !idStr::Icmp( stem, "chars/stormtrooper/bodyfall" ) &&
		   ( !idStr::Icmp( actor, "stormtrooper" ) ||
			 ( outcast && ( !idStr::Icmp( actor, "stormpilot" ) || !idStr::Icmp( actor, "swamptrooper" ) ) ) );
}

}
