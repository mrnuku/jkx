// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// NPC_Pain starts this once. G_CheckEndLevelTimers requires strictly
// greater level.time, whereas the native event queue fires at equality.
constexpr int GUILT_DELAY_MS   = 10000 + 1;
constexpr int GUILT_RESPAWN_MS = 2000;

constexpr bool ArmGuiltSP( int health, bool failed, bool pending ) {
	return health > 0 && !failed && !pending;
}

constexpr bool GuiltPoseSP( int health, bool academy ) {
	// OpenJK Outcast also plays the pose at exactly zero health.
	return health > 0 || ( !academy && health == 0 );
}

constexpr bool VulnerableAllySP( bool playerTeam, bool undying, bool scripted ) {
	return playerTeam && ( undying || scripted );
}
}
