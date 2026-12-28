// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_Draw2D waits for positive lock age, even for an instant-lock
// vehicle weapon. A frozen ray uses the last sample instead.
constexpr bool DrawLockMP( int elapsed, bool frozen ) {
	return frozen || elapsed > 0;
}

// Outcast votes and both team votes precede the lagometer. Academy
// moves the general vote into the pausable upper-right stack.
constexpr bool ArenaVoteMP( bool academy, bool teamVote, bool upperRight ) {
	return ( academy && !teamVote ) == upperRight;
}

// Free spectators draw a fixed sight even without a weapon. A chase view
// uses the followed actor's normal live-player branch instead.
constexpr bool ArenaSightMP( bool spectator, int health, bool scores ) {
	return spectator || ( health > 0 && !scores );
}

// Both CG_Draw2D paths still scan names under the mask. Only the reticle
// sprite and its attached indicators are suppressed.
constexpr bool ArenaScopeMP( bool binoculars, bool scope ) {
	return binoculars || scope;
}

}
