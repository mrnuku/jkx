#pragma once

namespace jkx {
inline float RollLandingSeverity( float severity, bool landingRoll ) {
	return landingRoll ? severity * 0.5f : severity;
}

inline bool RollPathClear( bool blocked, bool unlockedDoor, bool glass, bool floor ) {
	return blocked ? unlockedDoor || glass : floor;
}
}
