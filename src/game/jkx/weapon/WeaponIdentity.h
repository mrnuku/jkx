// Copyright (C) 2026 JKX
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
	WP_STUN_BATON,
	WP_BLASTER_PISTOL,
	WP_CONCUSSION,
	WP_MELEE,
	WP_JAWA,
	WP_TUSKEN_RIFLE,
	WP_TUSKEN_STAFF,
	WP_SCEPTER,
	WP_NOGHRI_STICK,
	WP_BOT_LASER
};

// CG_OutOfAmmoChange walks descending weapon ordinals. Unlike manual
// cycling, it tries Academy's concussion rifle before the det pack.
constexpr weapon_t AutoSwitchWeaponMP( bool academy, int ordinal ) {
	if ( ordinal == 1 ) {
		return weapon_t::WP_STUN_BATON;
	}
	if ( academy ) {
		switch ( ordinal ) {
			case 2:
				return weapon_t::WP_MELEE;
			case 4:
				return weapon_t::WP_BLASTER_PISTOL;
			case 15:
				return weapon_t::WP_CONCUSSION;
			case 16:
				return weapon_t::WP_BRYAR_PISTOL;
		}
	}
	const int index = ordinal - ( academy ? 2 : 1 );
	return index > 0 && index <= int( weapon_t::WP_DET_PACK ) ? static_cast<weapon_t>( index ) : weapon_t::WP_NONE;
}

constexpr bool AcademySpecialistWeapon( weapon_t weapon ) {
	return weapon >= weapon_t::WP_JAWA && weapon <= weapon_t::WP_NOGHRI_STICK;
}

// Both Raven releases fire a single Bryar bolt. OpenJK Outcast also honors
// the weapon table override. Academy still takes the pistol constant.
constexpr int BotLaserDamageSP( bool academy, int damage ) {
	return academy ? 14 : damage;
}

// Decode the campaign tables only. MP commands use their existing slot protocol.
constexpr weapon_t WeaponFromRetail( int number, bool academy ) {
	if ( number == ( academy ? 20 : 16 ) ) {
		return weapon_t::WP_BOT_LASER;
	}
	if ( academy ) {
		switch ( number ) {
			case 2:
				return weapon_t::WP_BLASTER_PISTOL;
			case 13:
				return weapon_t::WP_CONCUSSION;
			case 14:
				return weapon_t::WP_MELEE;
			case 17:
				return weapon_t::WP_STUN_BATON;
			case 18:
				return weapon_t::WP_BRYAR_PISTOL;
			case 24:
				return weapon_t::WP_JAWA;
			case 25:
				return weapon_t::WP_TUSKEN_RIFLE;
			case 26:
				return weapon_t::WP_TUSKEN_STAFF;
			case 27:
				return weapon_t::WP_SCEPTER;
			case 28:
				return weapon_t::WP_NOGHRI_STICK;
		}
	}
	return number > 0 && number <= int( weapon_t::WP_STUN_BATON ) ? static_cast<weapon_t>( number ) : weapon_t::WP_NONE;
}

// Native campaign slots are persistent. Species weapons have no player slot.
inline weapon_t CampaignWeapon( int slot, bool academy ) {
	static constexpr weapon_t slots[] = {
		weapon_t::WP_BRYAR_PISTOL,	  weapon_t::WP_BLASTER,		   weapon_t::WP_SABER,		weapon_t::WP_DISRUPTOR,
		weapon_t::WP_BOWCASTER,		  weapon_t::WP_REPEATER,	   weapon_t::WP_DEMP2,		weapon_t::WP_FLECHETTE,
		weapon_t::WP_ROCKET_LAUNCHER, weapon_t::WP_THERMAL,		   weapon_t::WP_TRIP_MINE,	weapon_t::WP_DET_PACK,
		weapon_t::WP_STUN_BATON,	  weapon_t::WP_BLASTER_PISTOL, weapon_t::WP_CONCUSSION, weapon_t::WP_MELEE };
	if ( slot < 0 || slot >= int( sizeof( slots ) / sizeof( slots[ 0 ] ) ) || ( !academy && slot > 12 ) ) {
		return weapon_t::WP_NONE;
	}
	return slots[ slot ];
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
		case weapon_t::WP_BLASTER_PISTOL:
			return "weapon_blaster_pistol";
		case weapon_t::WP_CONCUSSION:
			return "weapon_concussion_rifle";
		case weapon_t::WP_MELEE:
			return "weapon_melee";
		default:
			return nullptr;
	}
}
} // namespace jkx
