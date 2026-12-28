// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float DEFAULT_DISTANCE_CULL = 6000.0f;

constexpr bool CullSnapshotJK3MP( float distance, float diagonal, float distanceCull = DEFAULT_DISTANCE_CULL ) {
	// SV_AddEntitiesVisibleFromPoint calls the size a radius but uses the
	// entire diagonal of the linked box. Equality already excludes the entity.
	return distanceCull != -1.0f && distance - diagonal >= distanceCull;
}

} // namespace jkx
