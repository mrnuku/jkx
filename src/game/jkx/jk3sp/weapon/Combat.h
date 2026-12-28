// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// Academy g_weapon.cpp FireWeapon. Staff and Noghri melee are animation contacts.
enum class npcAttack_t {
	Primary,
	Secondary,
	Melee,
	Animation
};

constexpr npcAttack_t NpcAttackJK3( weapon_t weapon, bool alternate ) {
	switch ( weapon ) {
		case weapon_t::WP_JAWA:
		case weapon_t::WP_SCEPTER:
			return npcAttack_t::Primary;
		case weapon_t::WP_TUSKEN_RIFLE:
			return alternate ? npcAttack_t::Secondary : npcAttack_t::Melee;
		case weapon_t::WP_TUSKEN_STAFF:
			return npcAttack_t::Animation;
		case weapon_t::WP_NOGHRI_STICK:
			return alternate ? npcAttack_t::Animation : npcAttack_t::Primary;
		default:
			return alternate ? npcAttack_t::Secondary : npcAttack_t::Primary;
	}
}

// G_TuskenAttackAnimDamage uses strict limits, including for the Noghri stick.
constexpr bool TuskenAttackAnimDamage( int attack, int elapsed, int duration ) {
	if ( duration <= 0 || elapsed < 0 || elapsed >= duration || attack < 1 || attack > 4 ) {
		return false;
	}
	return elapsed * 10 > duration * ( attack == 3 ? 1 : 3 ) && elapsed * 10 < duration * ( attack >= 3 ? 5 : 7 );
}

constexpr int StaffDamage( bool noghri, int skill, int roll ) {
	return noghri ? 12 + roll : ( 5 + roll ) * ( skill + 1 );
}

// Academy AI_Tusken and AI_Stormtrooper test the roll, before armor or team scaling.
constexpr bool StaffKnockdown( bool noghri, int damage, bool jawaChance ) {
	return noghri ? damage > 17 : jawaChance || damage > 19;
}

constexpr int StaffFall( bool crouched, float forwardDot ) {
	return crouched ? 4 : forwardDot > 0.2f ? 3 : 2;
}

constexpr int StaffGetUpLead( int levitation ) {
	return levitation >= 3 ? 400 : levitation == 2 ? 200 : levitation == 1 ? 100 : 0;
}

constexpr bool PistolAim( weapon_t weapon ) {
	return weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_BLASTER_PISTOL ||
		   weapon == weapon_t::WP_JAWA || weapon == weapon_t::WP_TUSKEN_RIFLE;
}
}
