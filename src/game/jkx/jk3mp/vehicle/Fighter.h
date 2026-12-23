#pragma once

#include "../../vehicle/Fighter.h"

namespace jkx {
// BG_FighterUpdate establishes gravity before either pilot code path can
// return early. An empty craft may specify its own gravity.
constexpr int FighterInitialGravityJK3MP( bool occupied, int profile, int world ) {
	return occupied ? 0 : profile ? profile : world;
}

// A suspended fighter drops on its first release. No strafe time accrues
// until the drop ends. Reuse the ground hover bit and rider animation
// start word without truncating absolute times or signed strafe history.
struct fighterTimingMP_t {
	int	 value;
	bool dropping;

	constexpr int DropUntil( ) const {
		return dropping ? value : 0;
	}

	constexpr int Strafe( ) const {
		return dropping ? 0 : value;
	}
};

constexpr fighterTimingMP_t FighterTimingJK3MP( int now, int drop, int strafe ) {
	return drop > 0 && now <= drop ? fighterTimingMP_t{ drop, true } : fighterTimingMP_t{ strafe, false };
}
} // namespace jkx
