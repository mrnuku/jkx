// Copyright (C) 2026 JKX
#pragma once

#include "../../mp/match/MatchDeadline.h"
#include "../gamesys/ClientFrame.h"

namespace jkx {
// CG_CheckLocalSounds compares successive views of the same player.
// Team selection arrives through userinfo independently of health.
struct localSoundsMP_t {
	int	 team	= 0;
	bool active = false;

	constexpr bool Transition( int side, bool playing, bool newLife ) {
		const bool compare = active && playing && !newLife && team == side;
		team			   = side;
		active			   = playing;
		return compare;
	}
};

struct painEventMP_t {
	int	 time	   = 0;
	bool direction = false;
	int	 lastEvent = -1;

	constexpr bool Changed( int sent ) {
		// Keep server event identity independent of the local voice debounce.
		if ( sent <= lastEvent ) {
			return false;
		}
		lastEvent = sent;
		return true;
	}

	constexpr bool Accept( int now ) {
		if ( now - time < 500 ) {
			return false;
		}
		time	  = now;
		direction = !direction;
		return true;
	}
};

struct damageFeedbackMP_t {
	int			  count	   = 0;
	int			  debounce = 0;
	painEventMP_t twitch;
	bool		  bloodHit = false;
	bool		  armorHit = false;

	constexpr int DamageType( ) const {
		return !armorHit ? 0 : bloodHit ? 2 : 1;
	}

	constexpr void Add( int blood, int armor, int now, bool quiet ) {
		count = FrameDamage( count, blood, armor );
		// Track both channels even after the damage byte saturates.
		bloodHit = bloodHit || blood > 0;
		armorHit = armorHit || armor > 0;
		if ( quiet ) {
			debounce = now + 200;
		}
	}

	constexpr bool Feedback( int now, bool academy, bool godmode ) {
		if ( !count ) {
			return false;
		}
		const bool eligible = now > debounce && !godmode;
		if ( eligible ) {
			// P_DamageFeedback returns before clearing the totals here.
			// Academy keeps small nicks until they warrant a reaction.
			if ( ( academy && count < 10 ) || !twitch.Accept( now ) ) {
				return false;
			}
			debounce = now + 700;
		}
		count = 0;
		bloodHit = false;
		armorHit = false;
		return eligible;
	}
};

inline void ShiftPainMP( damageFeedbackMP_t &feedback, painEventMP_t &voice, int deltaMsec ) {
	// Zero means no quiet deadline, but the first twitch and voice
	// still measure their 500 ms interval from the beginning of play.
	mpMatchShiftOptionalDeadline( feedback.debounce, deltaMsec );
	mpMatchShiftTimeOrigin( feedback.twitch.time, deltaMsec );
	mpMatchShiftTimeOrigin( voice.time, deltaMsec );
}

constexpr int PainBandMP( int health ) {
	return health < 25 ? 25 : health < 50 ? 50 : health < 75 ? 75 : 100;
}

constexpr bool LocalPainMP( bool academy, bool oldPainSounds, bool local ) {
	return local && ( !academy || oldPainSounds );
}
} // namespace jkx
