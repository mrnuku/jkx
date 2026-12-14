#pragma once

namespace jkx {
inline bool RollPathClear( bool blocked, bool unlockedDoor, bool glass, bool floor ) {
	return blocked ? unlockedDoor || glass : floor;
}
}
