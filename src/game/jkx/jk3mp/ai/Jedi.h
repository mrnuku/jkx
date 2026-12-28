// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/JK2CombatPolicy.h"

namespace jkx {

// Jedi_TryJump tests the goal's ground contact, not the jumper's.
// The temporary blocked destination has no player state.
constexpr bool JediJumpGoalJK3MP( bool actor, bool grounded, bool knocked, bool rolling, int legsRemaining ) {
	return ( !actor || grounded ) && !knocked && !( rolling && legsRemaining > 0 );
}

enum class jediFollowStep_t {
	Hold,
	Back,
	Walk,
	Run
};

// NPC_BSFollowLeader never closes the gap just because the guide is
// overhead. Backing up, unlike the exclusion radius, uses full distance.
constexpr jediFollowStep_t JediFollowStepJK3MP( float follow, float horizontal, float distance, bool visible ) {
	if ( horizontal > follow * 0.5f && ( !visible || distance > follow * 0.83f ) ) {
		return visible && distance < follow * 1.33f ? jediFollowStep_t::Walk : jediFollowStep_t::Run;
	}
	return distance < follow * 0.5f ? jediFollowStep_t::Back : jediFollowStep_t::Hold;
}

// Removing a blocked axis leaves the other at full command strength.
constexpr int JediRemainingAxisJK3MP( int command ) {
	return command > 0 ? 127 : ( command < 0 ? -127 : 0 );
}

constexpr int JediUnsafeAxisJK3MP( int command, bool drop ) {
	return drop ? -command : 0;
}

// ClientThink in codemp limits each walking byte before restoring run speed.
constexpr int JediWalkAxisJK3MP( int command, int walk ) {
	const int limit = walk < 64 ? walk : 64;
	return command > 64 ? limit : ( command < -64 ? -limit : command );
}

enum class jediStepMP_t {
	Hold,
	Advance,
	Retreat
};

// Boba closes for a flame burst and otherwise keeps a ranged weapon standoff.
constexpr jediStepMP_t BobaDistanceJK3MP( int reach, bool flaming ) {
	if ( flaming ) {
		return reach > 50 ? jediStepMP_t::Advance : reach <= 0 ? jediStepMP_t::Retreat : jediStepMP_t::Hold;
	}
	return reach > 1024 ? jediStepMP_t::Advance : reach < 200 ? jediStepMP_t::Retreat : jediStepMP_t::Hold;
}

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
