// Copyright (C) 2026 JKX
#pragma once

#include "Roll.h"

namespace jkx {
enum class landingCue_t {
	NONE,
	FOOT,
	SHORT_FALL,
	MEDIUM_FALL,
	FAR_FALL
};

struct landingSP_t {
	float		 severity;
	landingCue_t cue;
	int			 change;
	int			 alertRadius;
	int			 damage;
	bool		 resetStride;
};

constexpr landingSP_t CrashLandSP( gameVariant_t variant, bool tracked, float drop, float allowance, float speed,
								   int water, bool jumped, bool rolled, bool noDamage, int sinceSpawn,
								   bool pushed = false ) {
	const bool academy = variant == gameVariant_t::JK3SP;
	if ( !academy && variant != gameVariant_t::JK2SP ) {
		return { };
	}
	// PM_CrashLandDelta scales only the fallback speed calculation by
	// water depth. Academy additionally damps both paths *after* a roll.
	float delta = 0.0f;
	if ( pushed ) {
		// PM_CrashLand fixes pad impact before the normal roll and water modifiers.
		delta = 21.0f;
	} else if ( tracked ) {
		delta = ( drop - allowance ) / 2.0f;
		if ( delta < 1.0f ) {
			delta = 1.0f;
		}
	} else if ( water != 3 ) {
		delta = speed / 10.0f;
		if ( water == 2 ) {
			delta *= 0.25f;
		} else if ( water == 1 ) {
			delta *= 0.5f;
		}
	}
	delta = RollLandingSeverity( delta, rolled );
	if ( academy && water >= 2 ) {
		delta *= 0.4f;
	}
	if ( delta < 1.0f ) {
		return { delta, landingCue_t::NONE, 0, academy ? 32 : 0, 0, false };
	}
	if ( sinceSpawn <= 500 ) {
		return { delta, landingCue_t::NONE, 0, 0, 0, false };
	}
	// The sound still plays on SURF_NODAMAGE. PM_CrashLandDamage
	// truncates to integer before the two player half-damage factors.
	const int damage = !noDamage && delta >= 50.0f ? static_cast<int>( delta ) / 4 : 0;
	if ( delta >= 75.0f ) {
		return { delta, landingCue_t::FAR_FALL, -24, 256, damage, true };
	}
	if ( delta >= 50.0f ) {
		return { delta, landingCue_t::MEDIUM_FALL, -16, 256, damage, true };
	}
	if ( delta >= 30.0f ) {
		return { delta, landingCue_t::SHORT_FALL, -8, 128, 0, true };
	}
	const bool forceLanding = pushed || ( tracked && ( drop <= 0.0f ? jumped : drop > 96.0f ) );
	const int  radius		= academy ? 32 : 0;
	if ( forceLanding ) {
		return { delta, landingCue_t::SHORT_FALL, -8, radius, 0, true };
	}
	// Academy moved the ordinary landing footstep onto the animation.
	return { delta, academy ? landingCue_t::NONE : landingCue_t::FOOT, 0, radius, 0, true };
}

constexpr bool CheckQuietLanding( const landingSP_t &landing, bool crouched ) {
	return crouched && landing.alertRadius == 32 && landing.severity >= 1.0f;
}

constexpr bool LandingVoice( gameVariant_t variant, bool saber, int levitation ) {
	return saber || ( variant == gameVariant_t::JK3SP && levitation > 0 );
}

struct landingAudioSP_t {
	bool voice;
	bool floor;
	bool suppressPain;
};

constexpr landingAudioSP_t LandingAudioSP( landingCue_t cue, bool alive ) {
	const bool medium  = cue == landingCue_t::MEDIUM_FALL;
	const bool farFall = cue == landingCue_t::FAR_FALL;
	return { farFall || ( medium && alive ), farFall || ( medium && !alive ) || cue == landingCue_t::SHORT_FALL,
			 farFall };
}
}
