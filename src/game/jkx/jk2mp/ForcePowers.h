#pragma once

namespace jkx {
// JK2MP ForceThrow and TossClientWeapon. The draw is inclusive, 1..10.
constexpr bool CanPullWeapon( int rank, int counter, float distance, int draw ) {
	return rank >= 1 && rank <= 3 && counter < rank && distance <= 256.0f && draw >= 1 &&
		   draw <= ( rank == 1	 ? 3
					 : rank == 2 ? 7
								 : 10 );
}

// These are JKX inventory slots, independent of the retail weapon enum.
constexpr int TossQuantity( int slot ) {
	return slot == 1 || ( slot >= 3 && slot <= 7 ) ? 100
		   : slot == 9							   ? 4
		   : slot == 8 || slot == 10 || slot == 11 ? 3
												   : 0;
}

// BG_CanItemBeGrabbed accepts a dropped weapon even at full ammo.
// G_RunItem clears the previous owner's restriction after its deadline.
constexpr bool CanGrabToss( int owner, int player, int until, int now ) {
	return owner != player || now > until;
}

constexpr bool RemoveOnToss( int slot, int remaining ) {
	return TossQuantity( slot ) && slot != 11 && ( ( slot != 9 && slot != 10 ) || remaining == 0 );
}

// Raven ForceHeal and bg_pmove forcePowerNeeded. Only authority applies
// the result to health. Both sides pay for the same accepted request.
inline int ForceHeal( int rank, int health, int maximum, int &energy ) {
	if ( rank < 1 || rank > 3 || health <= 0 || health >= maximum || energy < 25 ) {
		return 0;
	}
	const int amount[] = { 0, 10, 25, 50 };
	energy -= 25;
	return amount[ rank ] < maximum - health ? amount[ rank ] : maximum - health;
}

// WP_ForcePowersUpdate stops timed powers strictly after their deadline.
constexpr bool SpeedActive( int now, int until ) {
	return until != 0 && now <= until;
}

// ForceSpeed and WP_ForcePowerStart. Cancellation is strictly after the
// deactivation deadline, even when the owner cannot afford a new cast.
inline bool ForceSpeed( int rank, int now, int &energy, int &until, int &cancelTime, float &scale ) {
	if ( SpeedActive( now, until ) ) {
		if ( now <= cancelTime ) {
			return false;
		}
		until = 0;
		return true;
	}
	if ( rank < 1 || rank > 3 || energy < 50 ) {
		return false;
	}
	energy -= 50;
	cancelTime = now + 1500;
	until	   = now + 5000 * ( rank + 1 );
	scale	   = 2.0f;
	return true;
}

// ForceLightningDamage only refreshes the victim when less than 400 ms remain.
constexpr int ElectrifyTime( int now, int until ) {
	return until < now + 400 ? now + 800 : until;
}

// ForceShootLightning excludes the caster's projectiles except thermals in the area pass.
constexpr bool LightningProjectileTarget( bool owned, bool thermal ) {
	return !owned || thermal;
}

constexpr bool LightningTarget( float distance, float dot ) {
	return distance < 300 && dot >= 0.5f;
}

// WP_ForcePowerStart charges the activation tick before ForcePowerRun.
inline bool RunLightning( int rank, bool held, bool busy, int now, int &energy, int &until, int &ready ) {
	if ( !until ) {
		if ( !held || busy || rank < 1 || rank > 3 || now < ready || energy < 25 ) {
			return false;
		}
		until = now + 500;
		--energy;
	} else if ( held && rank > 1 ) {
		until = now + 500;
	}
	// WP_ForcePowersUpdate cancels a released button before WP_ForcePowerRun.
	if ( !held || now > until || energy < 25 ) {
		until = 0;
		ready = now + ( rank < 2 ? 3000 : 1500 );
		return false;
	}
	--energy;
	return true;
}

enum class handExtend_t {
	None,
	Push,
	Pull,
	// Preserve the JKX snapshot's high bit for incoming gestures.
	CounterPush	   = 9,
	CounterPull	   = 10,
	Knockdown	   = 11,
	Choke		   = 12,
	QuickKnockdown = 13,
	Getup		   = 14,
	QuickGetup	   = 15,
	ForceGetup	   = 5
};

constexpr bool KnockedDown( handExtend_t hand ) {
	return hand == handExtend_t::Knockdown || hand == handExtend_t::QuickKnockdown || hand == handExtend_t::Getup ||
		   hand == handExtend_t::QuickGetup || hand == handExtend_t::ForceGetup;
}

// WP_ForcePowersUpdate keeps the recovery in HANDEXTEND_KNOCKDOWN through its deadline.
inline int UpdateKnockdown( handExtend_t &hand, int &until, int now, int upmove, int rank ) {
	if ( !KnockedDown( hand ) || now <= until ) {
		return 0;
	}
	if ( hand == handExtend_t::Knockdown || hand == handExtend_t::QuickKnockdown ) {
		if ( upmove && rank > 1 ) {
			hand  = handExtend_t::ForceGetup;
			until = now + 800;
			return 300;
		}
		if ( hand == handExtend_t::QuickKnockdown ) {
			hand  = handExtend_t::QuickGetup;
			until = now + 600;
			return 200;
		}
		hand  = handExtend_t::Getup;
		until = now + 1000;
	} else {
		hand  = handExtend_t::None;
		until = 0;
	}
	return 0;
}

constexpr int GripDuration( int rank ) {
	return rank == 1 ? 5000 : 4000;
}

constexpr int GripTransportSpeed( float distance ) {
	return distance < 16 ? 8 : distance < 64 ? 128 : distance < 128 ? 256 : distance < 200 ? 512 : 700;
}

constexpr bool KeepGrip( int rank, float distance, float dot, bool clear ) {
	return distance <= 256 && ( rank == 3 || ( dot > 0.9f && clear ) );
}

constexpr int GripSqueeze( int rank, int elapsed, bool applied ) {
	return applied || elapsed <= 3000 || rank < 2 ? 0 : rank == 2 ? 20 : 40;
}

// Raven JK2MP ForceThrow. Moving costs a rank even if the remaining
// defense is unusable. Knockdown compares ranks before the counter check.
constexpr int ThrowDefense( int rank, bool moving ) {
	return moving && rank > 0 ? rank - 1 : rank;
}

constexpr int ThrowSpeed( int rank, int counter, float distance ) {
	const int power	   = 256 * rank;
	const int resisted = !counter ? power : counter >= rank ? 0 : rank - counter == 1 ? power / 5 : power * 3 / 5;
	const int speed	   = static_cast<int>( resisted - distance * 0.7 );
	return speed < 16 ? 16 : speed;
}

constexpr bool ThrowKnockdown( int rank, int defense, float distance ) {
	return rank == 3 && defense < rank && distance <= 128;
}

constexpr int ThrowDuration( bool pull ) {
	return pull ? 400 : 1000;
}

// Raven JK2MP ForceTelepathy and WP_ForcePowerStart.
constexpr int mindTrickDistance = 512;

constexpr unsigned int MindTrickBit( int slot ) {
	return slot >= 0 && slot < 32 ? 1u << slot : 0u;
}

constexpr int MindTrickDuration( int rank ) {
	return rank >= 1 && rank <= 3 ? 15000 + rank * 5000 : 0;
}

constexpr bool MindTrickTarget( int rank, bool aimed, bool inBox, bool inPVS ) {
	return ( rank == 1 && aimed ) || ( rank == 2 && inBox ) || ( rank == 3 && inPVS );
}
}
