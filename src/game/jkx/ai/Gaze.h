// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// NPC_CheckLookTarget compares strictly after the deadline. Scripted
// non-actor targets survive combat, but a different actor yields to the enemy.
constexpr bool ReleaseLook( int now, int deadline, bool valid, bool actor, bool otherEnemy ) {
	return !valid || ( deadline && deadline < now ) || ( actor && otherEnemy );
}

} // namespace jkx
