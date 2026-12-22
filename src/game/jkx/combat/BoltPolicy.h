#pragma once

namespace jkx {

constexpr const char *ContactMarkerJK3( bool hand, bool knee, bool left ) {
	return hand ? "*r_hand" : knee ? "*hips_r_knee" : left ? "*l_leg_foot" : "*r_leg_foot";
}

constexpr bool ValidBoltWeights( int count ) {
	return count >= 1 && count <= 4;
}

} // namespace jkx
