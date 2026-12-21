#pragma once

namespace jkx {
// CanCounterThrow uses weaponTime for both the fire and switch timers.
// Academy also lets a charging player be caught off guard. In Siege only
// a pull needs to come from the front, so runners cannot parry it blindly.
constexpr bool CanCounterThrowMP( bool academy, bool grounded, bool charging, bool siege, bool pull, float yaw ) {
	return grounded && ( !academy || ( !charging && ( !siege || !pull || ( yaw >= -60 && yaw <= 60 ) ) ) );
}

// Siege saber users recover early after casting a pull. A counter-pull
// still plays for the full 400 ms even when the defender holds a saber.
constexpr int ThrowDuration( bool pull, bool siegeSaber = false ) {
	return pull ? ( siegeSaber ? 200 : 400 ) : 1000;
}

// Moving costs one defense rank. Knockdown compares this rank even when
// the defender cannot actually counter the incoming push or pull.
constexpr int ThrowDefense( int rank, bool moving ) {
	return moving && rank > 0 ? rank - 1 : rank;
}

// ForceThrow uses an inclusive draw from 1 through 10 in both titles.
constexpr bool CanPullWeapon( int rank, int counter, float distance, int draw ) {
	return rank >= 1 && rank <= 3 && counter < rank && distance <= 256.0f && draw >= 1 &&
		   draw <= ( rank == 1	 ? 3
					 : rank == 2 ? 7
								 : 10 );
}

// Raven DoGripAction drops the facing test at rank three. Only Outcast
// also lets the caster keep a victim after cover breaks line of sight.
constexpr bool KeepGrip( bool academy, int rank, float distance, float dot, bool clear ) {
	return distance <= 256 && ( rank == 3 ? !academy || clear : dot > 0.9f && clear );
}

constexpr int ForceHealCost( bool academy, int rank ) {
	constexpr int costJK3[] = { 0, 65, 60, 50 };
	return rank >= 1 && rank <= 3 ? ( academy ? costJK3[ rank ] : 25 ) : 0;
}

// Raven reduced Academy's top-rank award from 50 to 25 for balance.
// Both simulations pay the full rank cost even for a single missing point.
// Only the server applies the returned health gain.
inline int ForceHeal( bool academy, int rank, int health, int maximum, int &energy ) {
	if ( rank < 1 || rank > 3 || health <= 0 || health >= maximum ) {
		return 0;
	}
	constexpr int healJK3[] = { 0, 5, 10, 25 };
	constexpr int healJK2[] = { 0, 10, 25, 50 };
	const int	  cost		= ForceHealCost( academy, rank );
	if ( energy < cost ) {
		return 0;
	}
	energy -= cost;
	const int amount = academy ? healJK3[ rank ] : healJK2[ rank ];
	return amount < maximum - health ? amount : maximum - health;
}

// WP_ForcePowersUpdate stops timed powers strictly after their deadline.
constexpr bool SpeedActive( int now, int until ) {
	return until != 0 && now <= until;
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
	ForceGetup	   = 5,
	// Fill the remaining four-bit hand values. Existing snapshots retain
	// separate low three-bit and high one-bit deltas.
	Taunt	 = 3,
	Bow		 = 4,
	Meditate = 6,
	Flourish = 7,
	Gloat	 = 8
};

constexpr bool KnockedDown( handExtend_t hand ) {
	return hand == handExtend_t::Knockdown || hand == handExtend_t::QuickKnockdown || hand == handExtend_t::Getup ||
		   hand == handExtend_t::QuickGetup || hand == handExtend_t::ForceGetup;
}

constexpr int GripDuration( int rank ) {
	return rank == 1 ? 5000 : 4000;
}

// DoGripAction slows the victim near the intended hold point. Both games
// throttle the velocity update to once per 300 ms to limit network traffic.
constexpr int GripTransportSpeed( float distance ) {
	return distance < 16 ? 8 : distance < 64 ? 128 : distance < 128 ? 256 : distance < 200 ? 512 : 700;
}

constexpr int GripSqueeze( int rank, int elapsed, bool applied ) {
	return applied || elapsed <= 3000 || rank < 2 ? 0 : rank == 2 ? 20 : 40;
}

// Both MP titles use the same durations. Their area targeting differs.
// ForceTelepathy and WP_ForcePowerStart.
constexpr int mindTrickDistance = 512;

constexpr unsigned int MindTrickBit( int slot ) {
	return slot >= 0 && slot < 32 ? 1u << slot : 0u;
}

constexpr int MindTrickDuration( int rank ) {
	return rank >= 1 && rank <= 3 ? 15000 + rank * 5000 : 0;
}
}
