// Copyright (C) 2026 JKX
#pragma once
#include "Ground.h"

namespace jkx {
// WalkerNPC::WalkerYawAdjust uses the previous speed, even when starting
// or reversing. Scale the signed arc before applying Raven's turn limit.
constexpr float WalkerYawStepJK3MP( float arc, float speed, float maximum, float turning, float timeModifier ) {
	return GroundYawStepJK3MP( arc, speed, maximum, turning * 1.5f, timeModifier );
}
} // namespace jkx
