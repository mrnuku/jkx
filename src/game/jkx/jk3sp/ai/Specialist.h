#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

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
