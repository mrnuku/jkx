// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// PM_Footsteps counts two contacts per cycle, offset a quarter cycle
// from the extrema. Each command truncates before the wrap test.
constexpr bool AdvanceStride( int &cycle, float bobmove, int msec ) {
	const int old = cycle;
	cycle		  = static_cast<int>( old + bobmove * msec ) & 255;
	return ( ( ( old + 64 ) ^ ( cycle + 64 ) ) & 128 ) != 0;
}

constexpr float GroundStride( bool crouched, bool running, bool campaign ) {
	return crouched ? 0.5f : running ? 0.4f : campaign ? 0.3f : 0.2f;
}

enum class footfall_t {
	NONE,
	LADDER,
	RUN,
	SPLASH,
	WADE,
	SWIM
};

struct strideSP_t {
	float	   rate;
	footfall_t contact;
	int		   quietOdds;
};

constexpr strideSP_t StrideSP( gameVariant_t variant, bool grounded, bool moving, bool vertical, bool crouched,
							   bool running, bool ladder, float climbSpeed, int water, bool knees, bool torso ) {
	const bool academy = variant == gameVariant_t::JK3SP;
	if ( !academy && variant != gameVariant_t::JK2SP ) {
		return { };
	}
	if ( ladder && climbSpeed > 5.0f ) {
		const float rate = static_cast<float>( 0.005 * climbSpeed );
		return { rate > 0.3f ? 0.3f : rate, footfall_t::LADDER, 0 };
	}
	if ( ladder || ( water && torso ) ) {
		if ( !ladder && ( !grounded || !crouched ) && ( moving || vertical ) ) {
			return { 0.15f, footfall_t::SWIM, 0 };
		}
		return { };
	}
	if ( !grounded || !moving ) {
		return { };
	}
	// Academy's quiet walk/crouch checks run on the command itself, even
	// when there is no footfall this frame.
	const int  quietOdds = !academy ? 0 : crouched ? 20 : running ? 0 : 10;
	footfall_t contact	 = footfall_t::NONE;
	if ( water == 1 ) {
		contact = knees ? footfall_t::WADE : footfall_t::SPLASH;
	} else if ( water == 2 ) {
		contact = footfall_t::WADE;
	} else if ( water == 3 ) {
		contact = footfall_t::SWIM;
	} else if ( running && !crouched ) {
		contact = footfall_t::RUN;
	}
	return { GroundStride( crouched, running, true ), contact, quietOdds };
}

constexpr const char *StrideCueSP( footfall_t contact, bool firstPersonKyle, bool metal, bool noSteps ) {
	switch ( contact ) {
		case footfall_t::SWIM:
			return "water_wade_0";
		case footfall_t::SPLASH:
			return "water_run";
		case footfall_t::WADE:
			return "water_walk";
		case footfall_t::LADDER:
		case footfall_t::RUN:
			return firstPersonKyle && !noSteps ? ( metal ? "metal_step" : "stone_step" ) : nullptr;
		default:
			return nullptr;
	}
}
}
