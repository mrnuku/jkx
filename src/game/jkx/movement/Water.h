// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
enum class waterCue_t {
	NONE,
	TOUCH,
	LEAVE,
	UNDER,
	CLEAR
};

struct waterEvents_t {
	waterCue_t surface;
	bool	   impactSplash;
	waterCue_t head;
};

constexpr waterEvents_t WaterEvents( gameVariant_t variant, int before, int after, bool ladder, float speedSquared,
									 bool lowAir ) {
	const bool campaign = variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
	if ( variant == gameVariant_t::NONE || ( campaign && ladder ) ) {
		return { waterCue_t::NONE, false, waterCue_t::NONE };
	}
	// Raven checks the surface and head independently. Leaving a deep volume in one
	// command can produce both the exit cue and an actor-specific gasp.
	const waterCue_t surface = !before && after	  ? waterCue_t::TOUCH
							   : before && !after ? waterCue_t::LEAVE
												  : waterCue_t::NONE;
	const bool		 splash = variant != gameVariant_t::JK2MP && surface != waterCue_t::NONE && speedSquared > 40000.0f;
	if ( before != 3 && after == 3 ) {
		return { surface, splash, waterCue_t::UNDER };
	}
	if ( before == 3 && after != 3 ) {
		return { surface, splash, campaign && !lowAir ? waterCue_t::LEAVE : waterCue_t::CLEAR };
	}
	return { surface, splash, waterCue_t::NONE };
}

constexpr const char *WaterCue( waterCue_t cue, bool lava ) {
	switch ( cue ) {
		case waterCue_t::TOUCH:
			return lava ? "inlava" : "watr_in";
		case waterCue_t::LEAVE:
			return "watr_out";
		case waterCue_t::UNDER:
			return lava ? "muckexit" : "watr_un";
		case waterCue_t::CLEAR:
			return "gasp";
		default:
			return "";
	}
}
}
