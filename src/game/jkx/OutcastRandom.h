#pragma once

#include "../../idlib/math/RandomInteger.h"

namespace jk2 {
// Advance the saved game RNG with Raven's irand distribution.
inline int RandomInteger( idRandom &random, int bound ) {
	unsigned int seed	  = static_cast<unsigned int>( random.GetSeed( ) );
	const int	 result	  = RavenRandomInteger( seed, bound );
	const int	 nextSeed = ( seed & 0x80000000u ) ? -1 - static_cast<int>( ~seed ) : static_cast<int>( seed );
	random.SetSeed( nextSeed );
	return result;
}
}
