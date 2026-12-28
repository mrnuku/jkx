// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_Throw uses physicsBounce as an optional mass. The caller owns
// gravity scaling, launch direction and any existing movement deadline.
constexpr float ThrowSpeedSP( float knockback, float force, float mass ) {
	return knockback * force / ( mass > 0.0f ? mass : 200.0f );
}

constexpr int ThrowHoldSP( float strength ) {
	return strength < 25.0f ? 50 : strength > 100.0f ? 200 : int( strength * 2.0f );
}
} // namespace jkx
