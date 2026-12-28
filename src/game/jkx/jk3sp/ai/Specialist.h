// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPCLoadout.h"

namespace jkx {

// NPC_RunBehavior handles these classes before SCF_FORCED_MARCH. The
// stormtrooper profile named rockettrooper is not CLASS_ROCKETTROOPER.
constexpr bool FlightSpecialistJK3( const char *kind ) {
	return NPCNameMatch( kind, "bobafett" ) || NPCNameMatch( kind, "rockettrooper" );
}

constexpr bool PreMarchClassJK3( const char *kind, weapon_t weapon ) {
	return FlightSpecialistJK3( kind ) || NPCNameMatch( kind, "howler" ) || NPCNameMatch( kind, "saber_droid" ) ||
		   NPCNameMatch( kind, "rancor" ) || NPCNameMatch( kind, "sand_creature" ) || NPCNameMatch( kind, "wampa" ) ||
		   ( weapon == weapon_t::WP_MELEE && NPCNameMatch( kind, "reborn" ) );
}

// Academy dispatches these weapons before the team switch, but after forced march.
constexpr bool PreTeamWeaponJK3( weapon_t weapon ) {
	return weapon == weapon_t::WP_TUSKEN_RIFLE || weapon == weapon_t::WP_TUSKEN_STAFF ||
		   weapon == weapon_t::WP_NOGHRI_STICK;
}

// A mounted gun advertises its operator's side as noDamageTeam.
// NPC_Pain credits the operator even for friendly fire.
constexpr bool ControlledTurretJK3( bool validate, int gunHealth, bool notarget, bool sameSide ) {
	return !validate || ( gunHealth > 0 && !notarget && !sameSide );
}

constexpr bool CivilianRestartJK3( bool fleeing, bool goal, bool reached, float distanceSquared ) {
	return !fleeing || !goal || ( reached && distanceSquared < 128 * 128 );
}

constexpr bool KothosBlockedJK3( int now, int blockedSince ) {
	return now - blockedSince > 1000;
}

enum class twinDefense_t {
	Push,
	Drain,
	Grip,
	Lightning
};

// AI_Jedi.cpp Jedi_InSpecialMove: the inclusive upper bound is 7 + skill,
// so the twins never select lightning on easy.
constexpr twinDefense_t TwinDefenseJK3( int roll ) {
	return roll < 4	  ? twinDefense_t::Push
		   : roll < 6 ? twinDefense_t::Drain
		   : roll < 8 ? twinDefense_t::Grip
					  : twinDefense_t::Lightning;
}

constexpr int TwinWeaponTimeJK3( bool push, int skill, int roll ) {
	return ( push ? 1000 : 3000 ) + roll + ( 2 - skill ) * ( push ? 1000 : 2000 );
}

} // namespace jkx
