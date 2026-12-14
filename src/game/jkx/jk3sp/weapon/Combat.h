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

constexpr bool PistolAim( weapon_t weapon ) {
	return weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_BLASTER_PISTOL ||
		   weapon == weapon_t::WP_JAWA || weapon == weapon_t::WP_TUSKEN_RIFLE;
}
}
