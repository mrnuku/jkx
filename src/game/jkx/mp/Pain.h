#pragma once

namespace jkx {
struct painEventMP_t {
	int	 time	   = 0;
	bool direction = false;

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

	constexpr void Add( int blood, int armor, int now, bool quiet ) {
		const int points = blood + armor;
		count			 = points >= 255 - count ? 255 : count + points;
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
		return eligible;
	}
};

constexpr int PainBandMP( int health ) {
	return health < 25 ? 25 : health < 50 ? 50 : health < 75 ? 75 : 100;
}

constexpr bool LocalPainMP( bool academy, bool oldPainSounds, bool local ) {
	return local && ( !academy || oldPainSounds );
}
} // namespace jkx
