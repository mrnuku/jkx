#ifndef __GAME_JK2_COMBAT_POLICY_H__
#define __GAME_JK2_COMBAT_POLICY_H__

namespace jk2 {

// Raven's SP weapons.h IDs. These are independent of SDK weapon slots and states.
enum class weapon_t {
	WP_NONE = 0,
	WP_SABER,
	WP_BRYAR_PISTOL,
	WP_BLASTER,
	WP_DISRUPTOR,
	WP_BOWCASTER,
	WP_REPEATER,
	WP_DEMP2,
	WP_FLECHETTE,
	WP_ROCKET_LAUNCHER,
	WP_THERMAL,
	WP_TRIP_MINE,
	WP_DET_PACK,
	WP_STUN_BATON
};

inline const char *GiveWeaponName( int number ) {
	switch ( static_cast<weapon_t>( number ) ) {
		case weapon_t::WP_SABER:
			return "weapon_jkx_saber";
		case weapon_t::WP_BRYAR_PISTOL:
			return "weapon_jkx_bryar";
		case weapon_t::WP_BLASTER:
			return "weapon_jkx_e11";
		case weapon_t::WP_DISRUPTOR:
			return "weapon_jkx_disruptor";
		case weapon_t::WP_BOWCASTER:
			return "weapon_jkx_bowcaster";
		case weapon_t::WP_REPEATER:
			return "weapon_jkx_repeater";
		case weapon_t::WP_DEMP2:
			return "weapon_jkx_demp2";
		case weapon_t::WP_FLECHETTE:
			return "weapon_jkx_flechette";
		case weapon_t::WP_ROCKET_LAUNCHER:
			return "weapon_jkx_rocket";
		case weapon_t::WP_THERMAL:
			return "weapon_jkx_thermal";
		case weapon_t::WP_TRIP_MINE:
			return "weapon_jkx_tripmine";
		case weapon_t::WP_DET_PACK:
			return "weapon_jkx_detpack";
		case weapon_t::WP_STUN_BATON:
			return "weapon_jkx_baton";
		default:
			return nullptr;
	}
}

struct shieldDamage_t {
	int healthDamage;
	int shieldSpent;
};

// Ordinary player shield behavior from Raven's g_combat.cpp CheckArmor.
inline shieldDamage_t SplitShieldDamage( int damage, int shield, int maxHealth ) {
	if ( damage <= 0 || shield <= 0 ) {
		return { damage, 0 };
	}
	if ( damage == 1 ) {
		return { 1, 1 };
	}

	// ARMOR_PROTECTION is 40 percent. Round up without overflowing an int.
	const int absorbed = shield > maxHealth / 2 ? damage : damage / 5 * 2 + ( damage % 5 * 2 + 4 ) / 5;
	const int spent	   = absorbed < shield ? absorbed : shield;
	return { damage - spent, spent };
}

} // namespace jk2

#endif
