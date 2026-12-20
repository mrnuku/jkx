#pragma once

namespace jkx {

// G_RagDoll's -1 is permanent. A timed inhibition includes the deadline.
constexpr bool RagDollEligibleJK3( int broadsword, int noRagTime, int now, bool disrupted ) {
	return broadsword != 0 && noRagTime != -1 && noRagTime < now && !disrupted;
}

constexpr bool RagDollImmediateJK3( int broadsword, bool airborne, float speed, bool held = false ) {
	return held || broadsword > 1 || ( airborne && speed > 400.0f );
}

} // namespace jkx
