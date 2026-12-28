// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/ai/BeastTiming.h"
#include "../../combat/HitRegion.h"

namespace jkx {

constexpr int beastLimbBytesJK3MP = 1 + 6 * 4;

constexpr bool BeastLimbEventJK3MP( int part, int bits, bool received ) {
	return !received && ( bits == 8 || bits == beastLimbBytesJK3MP * 8 ) &&
		   ( part == HL_HEAD || part == HL_WAIST || part == HL_ARM_LT || part == HL_ARM_RT || part == HL_HAND_RT ||
			 part == HL_LEG_LT || part == HL_LEG_RT );
}

constexpr float BeastLimbLiftJK3MP( hitLoc_t part ) {
	return part == HL_HEAD || part == HL_WAIST ? 10.0f : 0.0f;
}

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

constexpr const char *BeastStrikeClipJK3MP( beastAttack_t attack ) {
	switch ( attack ) {
		case beastAttack_t::Smash:
			return "BOTH_MELEE1";
		case beastAttack_t::Charge:
			return "BOTH_MELEE2";
		case beastAttack_t::Slash:
		case beastAttack_t::Bite:
			return "BOTH_ATTACK1";
		case beastAttack_t::Leap:
		case beastAttack_t::Swing:
			return "BOTH_ATTACK2";
		case beastAttack_t::Backhand:
		case beastAttack_t::Devour:
			return "BOTH_ATTACK3";
	}
	return "";
}

struct beastStrike_t {
	beastAttack_t attack;
	const char	 *clip;
	int			  delay;

	constexpr beastStrike_t( beastAttack_t kind = beastAttack_t::Smash, int time = 0 )
		: attack( kind ), clip( BeastStrikeClipJK3MP( kind ) ), delay( time ) {
	}
};

constexpr beastStrike_t RancorStrikeJK3MP( bool held, bool bite, bool charge, bool smash ) {
	if ( held ) {
		return bite ? beastStrike_t{ beastAttack_t::Bite, 450 } : beastStrike_t{ beastAttack_t::Devour, 900 };
	}
	if ( charge ) {
		return { beastAttack_t::Charge, 1250 };
	}
	return smash ? beastStrike_t{ beastAttack_t::Smash, 1000 } : beastStrike_t{ beastAttack_t::Swing, 1000 };
}

constexpr beastStrike_t WampaStrikeJK3MP( bool slash, bool charge, bool leap ) {
	if ( slash && !charge ) {
		return { beastAttack_t::Slash, 750 };
	}
	return charge || leap ? beastStrike_t{ beastAttack_t::Leap, 500 } : beastStrike_t{ beastAttack_t::Backhand, 250 };
}

constexpr bool BeastChargeJK3MP( bool rancor, float distance, float yaw, float pitch ) {
	const float fov = rancor ? 30 : 20;
	return BeastChargeRangeJK3( !rancor, distance, 1 ) && yaw >= -fov && yaw <= fov && pitch >= -fov && pitch <= fov;
}

// Rancor_Combat bypasses Rancor_Move when sight is lost. Only
// that direct route may advance while the monster is recovering.
constexpr bool BeastPursueJK3MP( bool rancor, bool visible, bool waiting ) {
	return !waiting || ( rancor && !visible );
}

constexpr bool BeastCutJK3MP( bool rancor, bool bite, bool backhand, int health ) {
	return health <= 0 && ( rancor ? bite : !backhand );
}

} // namespace jkx
