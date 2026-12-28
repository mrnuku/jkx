// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// A rate change can leave an offset which has no integral start time.
// Preserve both pieces so a late observer agrees even at a frame boundary.
// Layout depends only on the replicated class and channel, never on a
// client's model library, visibility, or local animation selection.
constexpr bool SendCycleOffsetJK3MP( bool academyNPC, bool bodyChannel, bool cycle ) {
	return academyNPC && bodyChannel && cycle;
}

constexpr bool ResumeCycleJK3MP( int wanted, int previous, int playing, bool wasCycle, int start, int previousStart ) {
	return wasCycle && wanted == previous && playing == wanted && start == previousStart;
}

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
