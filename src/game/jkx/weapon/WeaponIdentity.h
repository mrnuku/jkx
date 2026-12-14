#pragma once

namespace jkx {
// Internal identities retain the original Outcast order. Never cast Academy weapon numbers to this type.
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

// Only the common subset of the two SP weapons.h tables has a JKX implementation.
inline weapon_t WeaponFromRetail( int number, bool academy ) {
	if ( academy ) {
		switch ( number ) {
			case 2:	 // Academy blaster pistol is not the Bryar.
			case 13: // Concussion rifle, not the Outcast baton.
				return weapon_t::WP_NONE;
			case 17:
				return weapon_t::WP_STUN_BATON;
			case 18:
				return weapon_t::WP_BRYAR_PISTOL;
		}
	}
	return number > 0 && number <= int( weapon_t::WP_STUN_BATON ) ? static_cast<weapon_t>( number ) : weapon_t::WP_NONE;
}

inline const char *GiveWeaponName( int number ) {
	switch ( static_cast<weapon_t>( number ) ) {
		case weapon_t::WP_SABER:
			return "weapon_saber";
		case weapon_t::WP_BRYAR_PISTOL:
			return "weapon_bryar";
		case weapon_t::WP_BLASTER:
			return "weapon_e11";
		case weapon_t::WP_DISRUPTOR:
			return "weapon_disruptor";
		case weapon_t::WP_BOWCASTER:
			return "weapon_bowcaster";
		case weapon_t::WP_REPEATER:
			return "weapon_repeater";
		case weapon_t::WP_DEMP2:
			return "weapon_demp2";
		case weapon_t::WP_FLECHETTE:
			return "weapon_flechette";
		case weapon_t::WP_ROCKET_LAUNCHER:
			return "weapon_rocket";
		case weapon_t::WP_THERMAL:
			return "weapon_thermal";
		case weapon_t::WP_TRIP_MINE:
			return "weapon_tripmine";
		case weapon_t::WP_DET_PACK:
			return "weapon_detpack";
		case weapon_t::WP_STUN_BATON:
			return "weapon_baton";
		default:
			return nullptr;
	}
}
} // namespace jkx
