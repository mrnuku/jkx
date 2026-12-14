#pragma once
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// Native tables imported from ext_data/weapons.dat. The model or current map
// cannot identify a mixed-title actor's weapon rules.
inline const idDict *WeaponDataJK3( weapon_t weapon ) {
	const char *name;
	switch ( weapon ) {
		case weapon_t::WP_SABER:
			name = "jk3_data_wp_saber";
			break;
		case weapon_t::WP_BRYAR_PISTOL:
			name = "jk3_data_wp_bryar_pistol";
			break;
		case weapon_t::WP_BLASTER:
			name = "jk3_data_wp_blaster";
			break;
		case weapon_t::WP_DISRUPTOR:
			name = "jk3_data_wp_disruptor";
			break;
		case weapon_t::WP_BOWCASTER:
			name = "jk3_data_wp_bowcaster";
			break;
		case weapon_t::WP_REPEATER:
			name = "jk3_data_wp_repeater";
			break;
		case weapon_t::WP_DEMP2:
			name = "jk3_data_wp_demp2";
			break;
		case weapon_t::WP_FLECHETTE:
			name = "jk3_data_wp_flechette";
			break;
		case weapon_t::WP_ROCKET_LAUNCHER:
			name = "jk3_data_wp_rocket_launcher";
			break;
		case weapon_t::WP_THERMAL:
			name = "jk3_data_wp_thermal";
			break;
		case weapon_t::WP_TRIP_MINE:
			name = "jk3_data_wp_trip_mine";
			break;
		case weapon_t::WP_DET_PACK:
			name = "jk3_data_wp_det_pack";
			break;
		case weapon_t::WP_STUN_BATON:
			name = "jk3_data_wp_stun_baton";
			break;
		case weapon_t::WP_BLASTER_PISTOL:
			name = "jk3_data_wp_blaster_pistol";
			break;
		case weapon_t::WP_CONCUSSION:
			name = "jk3_data_wp_concussion";
			break;
		case weapon_t::WP_MELEE:
			name = "jk3_data_wp_melee";
			break;
		case weapon_t::WP_JAWA:
			name = "jk3_data_wp_jawa";
			break;
		case weapon_t::WP_TUSKEN_RIFLE:
			name = "jk3_data_wp_tusken_rifle";
			break;
		case weapon_t::WP_TUSKEN_STAFF:
			name = "jk3_data_wp_tusken_staff";
			break;
		case weapon_t::WP_SCEPTER:
			name = "jk3_data_wp_scepter";
			break;
		case weapon_t::WP_NOGHRI_STICK:
			name = "jk3_data_wp_noghri_stick";
			break;
		default:
			return NULL;
	}
	return gameLocal.FindEntityDefDict( name, false );
}
}
