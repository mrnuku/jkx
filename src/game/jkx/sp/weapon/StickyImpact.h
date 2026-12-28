// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr bool StickyReboundSP( gameVariant_t variant, bool npc, bool modelBreakable ) {
	return ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) && ( npc || modelBreakable );
}

constexpr float StickyImpulseSP( float normalSpeed ) {
	return 10.0f - 1.6f * normalSpeed;
}

// G_MissileStick avoids resting on slightly sloped walls. Test the signed vertical velocity.
constexpr bool StickyStopsSP( float normalZ, float reboundZ ) {
	return normalZ > 0.7f && reboundZ < 40.0f;
}

constexpr int STICKY_LEAD_SP = 10;
}
