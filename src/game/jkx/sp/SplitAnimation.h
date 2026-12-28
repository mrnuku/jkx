// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idAnimator;

namespace jkx {

// Outcast checks the frame range and speed (including reversed clips).
// Academy checks animation identity and only borrows a frame for a split request.
constexpr bool MatchSplitSP( bool enabled, bool academy, bool restart, bool both, bool sameRange, bool sameAnimation,
							 bool sameRate ) {
	return enabled && !restart && sameRange && ( academy ? !both && sameAnimation : sameRate );
}

void AlignSplitSP( const idActor &actor, idAnimator &rig, int channel, bool restart = false, bool both = false );

} // namespace jkx
