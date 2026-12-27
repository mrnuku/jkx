#pragma once

namespace jkx {

// A slot may be recycled between acknowledged snapshots without leaving PVS.
constexpr bool EnteredReplicaJK3MP( int current, int acknowledged, int previous, bool wasVisible ) {
	return current == acknowledged && ( !wasVisible || acknowledged != previous );
}

constexpr bool RevealCorpseJK3MP( bool wasHidden, bool hidden, bool dead ) {
	return wasHidden && !hidden && dead;
}

// A confirmed entry can precede NPC_Begin. Later changes in that same
// frame have reliable ordering and must not be dropped as duplicates.
constexpr bool ReticleUpdateJK3MP( int time, int previous, int bits ) {
	return time >= previous && bits == 8 + 32 + 32;
}

constexpr int ReticleMaximumJK3MP( bool show, int maximum ) {
	return show && maximum > 0 ? maximum : 0;
}
}
