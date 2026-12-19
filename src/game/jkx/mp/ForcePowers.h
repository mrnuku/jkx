#pragma once

namespace jkx {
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
	ForceGetup	   = 5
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
