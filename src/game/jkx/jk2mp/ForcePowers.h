#pragma once

namespace jkx {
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
