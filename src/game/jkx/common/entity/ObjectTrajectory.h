// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float ObjectLift( float gravity, bool stationary ) {
	return stationary && !gravity ? 100.0f : 0.0f;
}

constexpr float ObjectFriction( float gravity ) {
	return !gravity ? 0.975f : 1.0f;
}

constexpr bool ObjectDrift( float gravity, bool stationary ) {
	return gravity <= 0.0f && stationary;
}
}
