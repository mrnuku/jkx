// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ForceThrow compares both endpoints from the cast origin. The exact
// midpoint follows the second branch, just as a strictly nearer pos2 does.
constexpr bool DoorForceDirection( bool atFirst, bool pull, float firstDistance, float secondDistance ) {
	return pull == ( atFirst != ( firstDistance < secondDistance ) );
}

constexpr bool DoorForceCandidate( bool atRest, float distance, float range, float dot, float cone ) {
	return atRest && distance < range && ( cone >= 1.0f || dot >= cone );
}

}
