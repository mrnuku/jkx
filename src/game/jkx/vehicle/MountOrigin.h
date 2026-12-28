// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// NPC_ParseParms measures ordinary hulls from DEFAULT_MINS_2. Only fighters
// have a centered origin. The arena can change both limits as the ship banks.
constexpr float MountOriginOffset( bool fighter, float bottom, float top ) {
	return fighter ? ( bottom + top ) * 0.5f : 24.0f;
}
} // namespace jkx
