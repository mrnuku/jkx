#pragma once

#include "../../weapon/JK2CombatPolicy.h"

namespace jkx {

enum class jediStepMP_t {
	Hold,
	Advance,
	Retreat
};

// Jedi_CombatDistance receives integer reach after subtracting the first
// blade and body allowance. These are the ordinary movement choices after
// the special saber and Force opportunities have declined.
constexpr jediStepMP_t JediDistanceJK3MP( int reach, int aggression, bool grounded, bool parryDone, int rank,
										  bool dontFire, bool gripped ) {
	if ( reach <= -16 || ( reach <= 64 && dontFire ) || ( reach <= 50 && aggression < 4 ) ) {
		return jediStepMP_t::Retreat;
	}
	if ( reach > 256 ) {
		return aggression > 0 ? jediStepMP_t::Advance : jediStepMP_t::Hold;
	}
	if ( reach > 0 && ( aggression > 5 || ( reach > 50 && gripped ) ) && grounded &&
		 ( parryDone || rank > jk2::RANK_LT ) && ( reach > 200 || !dontFire ) ) {
		return jediStepMP_t::Advance;
	}
	return jediStepMP_t::Hold;
}

constexpr bool JediFlipJumpJK3MP( int rank, bool fett ) {
	return !fett && ( rank == jk2::RANK_CREWMAN || rank > jk2::RANK_LT_JG );
}

constexpr bool JediPatrolAttackJK3MP( float distanceSq, int investigations, bool lit ) {
	return distanceSq < 220 * 220 || ( investigations >= 3 && lit );
}

} // namespace jkx
