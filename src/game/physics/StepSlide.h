// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_StepSlideMove permits a steep lip at the end of a shallow step.
// Compare the entire rise from the original slide endpoint, not just
// the angle of the last plane the hull touched.
constexpr bool AcceptStepJK3( bool fix, float normalUp, float rise, float walkNormal ) {
	return !fix || normalUp >= walkNormal || rise <= 1.0f - walkNormal;
}
} // namespace jkx
