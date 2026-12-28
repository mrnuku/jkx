// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
// A local G_ScreenShake is scoped by visibility, not by distance.
constexpr bool SendShake( gameVariant_t variant, bool client, bool global, int area ) {
	return variant == gameVariant_t::JK3MP && !client && ( global || area >= 0 );
}

// CGCam_Shake resets both FOV values to CAMERA_DEFAULT_FOV before decay.
constexpr float ShakeFov( gameVariant_t variant, float fov ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ? 90.0f : fov;
}
}
