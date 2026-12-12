#pragma once

namespace jkx {
enum class handExtend_t {
	None,
	Push,
	Pull,
	Knockdown
};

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
