// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

// NPC_SetPainEvent yields to ICARUS dialogue and a fatal fall. EV_PAIN
// has a separate half-second throttle, independent of flinch timing.
constexpr int NPCPainVoice( gameVariant_t variant, int health, int maximum, bool impactDeath, int voiceUntil,
							int painUntil, int now ) {
	if ( impactDeath || now < voiceUntil || now < painUntil || maximum <= 0 ||
		 ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP && variant != gameVariant_t::JK3MP ) ) {
		return 0;
	}
	// CG_EntityEvent in both campaigns uses the opposite sample order
	// from Academy MP's CG_PainEvent. Exact quarter boundaries step up.
	const float percent = float( health ) / maximum * 100.0f;
	const int	tier	= percent < 25 ? 0 : percent < 50 ? 1 : percent < 75 ? 2 : 3;
	return variant == gameVariant_t::JK3MP ? 25 + tier * 25 : 100 - tier * 25;
}

// BindVoiceProfile puts pain100 in the first slot. Directly converted
// sound bindings start at pain25 instead.
constexpr int NPCPainAlias( int sample, bool profile ) {
	return profile ? ( 100 - sample ) / 25 : ( sample - 25 ) / 25;
}

} // namespace jkx
