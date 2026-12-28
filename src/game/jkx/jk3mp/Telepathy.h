// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ForceTelepathy queries the caster's box first, then InFieldOfVision compares each axis.
constexpr int MindTrickRadiusJK3MP( int rank ) {
	return rank == 3 ? 1024 : 512;
}

constexpr bool MindTrickTargetJK3MP( int rank, bool aimed, bool inBox, float pitchDelta, float yawDelta ) {
	if ( rank == 1 ) {
		return aimed;
	}
	return inBox &&
		   ( rank == 3 || ( rank == 2 && pitchDelta >= -90 && pitchDelta <= 90 && yawDelta >= -90 && yawDelta <= 90 ) );
}
}
