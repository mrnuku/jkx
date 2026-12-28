// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/JK2CombatPolicy.h"
#include "../../weapon/WeaponIdentity.h"
#include "NPCSpawn.h"

namespace jkx {

enum class specialistMP_t {
	Default,
	Jedi,
	Rancor,
	Wampa,
	Fett,
	Creature,
	Droid,
	Mark,
	Remote,
	Probe,
	Seeker,
	Sentry,
	Interrogator,
	Walker,
	Disabled
};

enum class walkerOrderMP_t {
	Idle,
	Patrol,
	Face,
	Hunt
};

// ATST_Attack hunts immediately on sight loss. With sight, ATST_Ranged
// still hunts after the attack request, irrespective of the range test.
constexpr walkerOrderMP_t WalkerOrderJK3MP( bool enemy, bool look, bool chase ) {
	if ( !enemy ) {
		return look ? walkerOrderMP_t::Patrol : walkerOrderMP_t::Idle;
	}
	return chase ? walkerOrderMP_t::Hunt : walkerOrderMP_t::Face;
}

// NPC_Think halves the behavior interval on hard for higher-ranking
// saber users. Grounded Fett shares tactics but keeps normal timing.
constexpr int BehaviorIntervalJK3MP( specialistMP_t role, int skill, int rank ) {
	return role == specialistMP_t::Jedi && skill >= 2 && rank > jk2::RANK_LT_JG ? NPC_BEGIN_MS / 2 : NPC_BEGIN_MS;
}

// NPC_RunBehavior tests the current weapon before class. Forced march
// precedes the team switch, but comes after the large monsters and Fett.
constexpr bool PreMarchClassJK3MP( specialistMP_t role ) {
	return role == specialistMP_t::Rancor || role == specialistMP_t::Wampa || role == specialistMP_t::Fett ||
		   role == specialistMP_t::Remote || role == specialistMP_t::Seeker;
}

constexpr specialistMP_t SpecialistJK3MP( specialistMP_t role, weapon_t weapon, bool forcedMarch, bool enemyTeam,
										  bool neutral ) {
	if ( weapon == weapon_t::WP_SABER ) {
		return specialistMP_t::Jedi;
	}
	if ( PreMarchClassJK3MP( role ) ) {
		return role;
	}
	if ( forcedMarch ) {
		return specialistMP_t::Default;
	}
	if ( role == specialistMP_t::Droid ) {
		return neutral ? role : specialistMP_t::Default;
	}
	return enemyTeam ? role : specialistMP_t::Default;
}

} // namespace jkx
