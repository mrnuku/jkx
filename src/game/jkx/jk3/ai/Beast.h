// Copyright (C) 2026 JKX
#pragma once

#include "../../OutcastRandom.h"

namespace jkx {

// Rancor_Swing and Wampa_Slash draw yaw before pitch. Each mode decides
// when the swing consumes these draws relative to damage and immunity.
inline idVec3 BeastThrowDirectionJK3( float yaw ) {
	const float turn  = jk2::RandomFloat( gameLocal.random, 25, 50 );
	const float pitch = jk2::RandomFloat( gameLocal.random, -25, -15 );
	return idAngles( pitch, yaw + turn, 0 ).ToForward( );
}

} // namespace jkx
