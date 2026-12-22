#pragma once

#include "../../ai/BeastTiming.h"

namespace jkx {

enum class beastAttack_t {
	Smash,
	Charge,
	Swing,
	Bite,
	Devour,
	Slash,
	Leap,
	Backhand
};

struct beastStrike_t {
	beastAttack_t attack;
	const char	 *clip;
	int			  delay;
};

constexpr beastStrike_t RancorStrikeJK3MP( bool held, bool bite, bool charge, bool smash ) {
	if ( held ) {
		return bite ? beastStrike_t{ beastAttack_t::Bite, "BOTH_ATTACK1", 450 }
					: beastStrike_t{ beastAttack_t::Devour, "BOTH_ATTACK3", 900 };
	}
	if ( charge ) {
		return { beastAttack_t::Charge, "BOTH_MELEE2", 1250 };
	}
	return smash ? beastStrike_t{ beastAttack_t::Smash, "BOTH_MELEE1", 1000 }
				 : beastStrike_t{ beastAttack_t::Swing, "BOTH_ATTACK2", 1000 };
}

constexpr beastStrike_t WampaStrikeJK3MP( bool slash, bool charge, bool leap ) {
	if ( slash && !charge ) {
		return { beastAttack_t::Slash, "BOTH_ATTACK1", 750 };
	}
	return charge || leap ? beastStrike_t{ beastAttack_t::Leap, "BOTH_ATTACK2", 500 }
						  : beastStrike_t{ beastAttack_t::Backhand, "BOTH_ATTACK3", 250 };
}

constexpr bool BeastChargeJK3MP( bool rancor, float distance, float yaw, float pitch ) {
	const float fov = rancor ? 30 : 20;
	return BeastChargeRangeJK3( !rancor, distance, 1 ) && yaw >= -fov && yaw <= fov && pitch >= -fov && pitch <= fov;
}

constexpr bool BeastRoarReadyJK3MP( bool rancor, int wait, int now ) {
	return rancor ? wait == 0 : wait < now;
}

} // namespace jkx
