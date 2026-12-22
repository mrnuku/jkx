#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

enum class specialistMP_t {
	Default,
	Jedi,
	Rancor,
	Wampa,
	Fett,
	Creature,
	Droid,
	Disabled
};

// NPC_RunBehavior tests the current weapon before class. Forced march
// precedes the team switch, but comes after the large monsters and Fett.
constexpr specialistMP_t SpecialistJK3MP( specialistMP_t role, weapon_t weapon, bool forcedMarch, bool enemyTeam,
										  bool neutral ) {
	if ( weapon == weapon_t::WP_SABER ) {
		return specialistMP_t::Jedi;
	}
	if ( role == specialistMP_t::Rancor || role == specialistMP_t::Wampa || role == specialistMP_t::Fett ) {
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
