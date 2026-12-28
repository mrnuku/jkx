// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"
#include "../weapon/WeaponIdentity.h"

namespace jkx {
// Native tables imported from ext_data/weapons.dat. The model or current map
// cannot identify a mixed-title actor's weapon rules.
inline const idDict *ArsenalDataSP( gameVariant_t variant, const char *entry ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return gameLocal.FindEntityDefDict( va( "jk2_data_%s", entry ), false );
		case gameVariant_t::JK3SP:
			return gameLocal.FindEntityDefDict( va( "jk3_data_%s", entry ), false );
		default:
			return NULL;
	}
}

inline const idDict *WeaponDataSP( gameVariant_t variant, weapon_t weapon ) {
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return NULL;
	}
	if ( variant == gameVariant_t::JK2SP &&
		 ( weapon == weapon_t::WP_CONCUSSION || AcademySpecialistWeapon( weapon ) ) ) {
		return NULL;
	}
	const char *name;
	switch ( weapon ) {
		case weapon_t::WP_BOT_LASER:
			name = "wp_bot_laser";
			break;
		case weapon_t::WP_SABER:
			name = "wp_saber";
			break;
		case weapon_t::WP_BRYAR_PISTOL:
			name = "wp_bryar_pistol";
			break;
		case weapon_t::WP_BLASTER:
			name = "wp_blaster";
			break;
		case weapon_t::WP_DISRUPTOR:
			name = "wp_disruptor";
			break;
		case weapon_t::WP_BOWCASTER:
			name = "wp_bowcaster";
			break;
		case weapon_t::WP_REPEATER:
			name = "wp_repeater";
			break;
		case weapon_t::WP_DEMP2:
			name = "wp_demp2";
			break;
		case weapon_t::WP_FLECHETTE:
			name = "wp_flechette";
			break;
		case weapon_t::WP_ROCKET_LAUNCHER:
			name = "wp_rocket_launcher";
			break;
		case weapon_t::WP_THERMAL:
			name = "wp_thermal";
			break;
		case weapon_t::WP_TRIP_MINE:
			name = "wp_trip_mine";
			break;
		case weapon_t::WP_DET_PACK:
			name = "wp_det_pack";
			break;
		case weapon_t::WP_STUN_BATON:
			name = "wp_stun_baton";
			break;
		case weapon_t::WP_BLASTER_PISTOL:
			name = "wp_blaster_pistol";
			break;
		case weapon_t::WP_CONCUSSION:
			name = "wp_concussion";
			break;
		case weapon_t::WP_MELEE:
			name = "wp_melee";
			break;
		case weapon_t::WP_JAWA:
			name = "wp_jawa";
			break;
		case weapon_t::WP_TUSKEN_RIFLE:
			name = "wp_tusken_rifle";
			break;
		case weapon_t::WP_TUSKEN_STAFF:
			name = "wp_tusken_staff";
			break;
		case weapon_t::WP_SCEPTER:
			name = "wp_scepter";
			break;
		case weapon_t::WP_NOGHRI_STICK:
			name = "wp_noghri_stick";
			break;
		default:
			return NULL;
	}
	return ArsenalDataSP( variant, name );
}
}
