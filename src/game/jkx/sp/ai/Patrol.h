// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/Patrol.h"

namespace jkx {

constexpr int SleepInterval( bool saber, int difficulty, bool senior ) {
	return saber && difficulty >= 2 && senior ? 50 : 100;
}

// NPC_BSSearch calls RunAndShoot on acquisition only in Outcast.
// Both campaigns still do it when a persistent search reaches an invalid node.
constexpr bool SearchFiresSP( bool temporary, bool academy, bool lostNode ) {
	return !temporary && ( lostNode || !academy );
}

} // namespace jkx
