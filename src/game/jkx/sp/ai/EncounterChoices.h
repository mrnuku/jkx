// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Address each draw independently. Rejecting an earlier slot or changing
// equipment settings must not advance any other roll or the ICARUS RNG.
constexpr unsigned EncounterMix( unsigned value ) {
	value ^= value >> 16;
	value *= 0x7feb352du;
	value ^= value >> 15;
	value *= 0x846ca68bu;
	return value ^ ( value >> 16 );
}

constexpr unsigned EncounterDraw( unsigned seed, const char *map, int source, int slot, unsigned channel ) {
	unsigned key = seed;
	while ( *map ) {
		const char c = *map++;
		key			 = ( key ^ unsigned( c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? c + 32 : c ) ) * 16777619u;
	}
	// Only single-use waves are eligible. Their BSP entity identifies the activation.
	return EncounterMix( EncounterMix( key ^ unsigned( source ) ) ^ ( unsigned( slot ) * 4u + channel ) );
}

constexpr int EncounterArmor( int level, unsigned roll, int current ) {
	const int bonus = level == 2 ? ( roll < 30 ? 50 : roll < 75 ? 25 : 0 ) : level == 1 && roll < 35 ? 15 : 0;
	return current >= 50 - bonus ? ( current > 50 ? current : 50 ) : current + bonus;
}

constexpr int EncounterWeapon( int level, unsigned roll ) {
	// Primary-fire rifles only. Keep the profile weapon on every other roll.
	const unsigned weight = level == 2 ? 20 : level == 1 ? 8 : 0;
	return roll < weight ? 1 : roll < 2 * weight ? 2 : 0;
}
}
