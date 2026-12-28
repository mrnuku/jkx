// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPCLoadout.h"

class idActor;

namespace jkx {
void ScriptWeaponChangeSP( idActor &actor );
bool SetScriptSaberJK3( idActor &actor, int slot, const char *name );

// Both WPTable lists include these three guns. They share AMMO_EMPLACED
// but have no portable weapon slot. Keep 1-3 and 100+ for existing scripts.
enum class scriptSeatWeapon_t {
	Emplaced = 4,
	Main,
	Side
};

constexpr const char *ScriptSeatTagSP( int order ) {
	switch ( order ) {
		case int( scriptSeatWeapon_t::Emplaced ):
			return "wp_emplaced_gun";
		case int( scriptSeatWeapon_t::Main ):
			return "wp_atst_main";
		case int( scriptSeatWeapon_t::Side ):
			return "wp_atst_side";
		default:
			return nullptr;
	}
}

constexpr bool ScriptWalkerRequestSP( int order, bool driver, bool locked ) {
	return driver && !locked &&
		   ( order == int( scriptSeatWeapon_t::Main ) || order == int( scriptSeatWeapon_t::Side ) );
}

bool GrantSeatWeaponSP( idActor &actor, int order );

enum class scriptSelection_t {
	Locked,
	Seat,
	Rider,
	Switch,
	Equip
};

// Both campaigns grant the item before CG_ChangeWeapon tests the lock.
// RunEmplacedWeapon keeps the gun selected even after an inventory grant.
constexpr scriptSelection_t ScriptSelectionSP( bool locked, bool seat, bool rider, bool armed ) {
	if ( locked ) {
		return scriptSelection_t::Locked;
	}
	if ( rider ) {
		return scriptSelection_t::Rider;
	}
	if ( seat ) {
		return scriptSelection_t::Seat;
	}
	return armed ? scriptSelection_t::Switch : scriptSelection_t::Equip;
}

// Preserve the first four jkxSetActor codes in existing converted scripts.
// The two campaign WPTable ordinals differ, including their pistol slots.
constexpr int ScriptWeaponOrderSP( const char *name, bool academy ) {
	if ( NPCNameMatch( name, "drop" ) ) {
		return -1;
	}
	if ( NPCNameMatch( name, "null" ) || NPCNameMatch( name, "wp_none" ) ) {
		return 0;
	}
	for ( int i = int( scriptSeatWeapon_t::Emplaced ); i <= int( scriptSeatWeapon_t::Side ); ++i ) {
		if ( NPCNameMatch( name, ScriptSeatTagSP( i ) ) ) {
			return i;
		}
	}
	const weapon_t weapon = NPCWeaponForName( academy ? gameVariant_t::JK3SP : gameVariant_t::JK2SP, name );
	switch ( weapon ) {
		case weapon_t::WP_NONE:
			return -2;
		case weapon_t::WP_BLASTER:
			return 1;
		case weapon_t::WP_BLASTER_PISTOL:
			return academy ? 2 : -2;
		case weapon_t::WP_BOT_LASER:
			return 3;
		default:
			return academy || weapon <= weapon_t::WP_STUN_BATON || weapon == weapon_t::WP_MELEE ? 100 + int( weapon )
																								: -2;
	}
}

constexpr weapon_t ScriptWeaponSP( int order ) {
	switch ( order ) {
		case 1:
			return weapon_t::WP_BLASTER;
		case 2:
			return weapon_t::WP_BLASTER_PISTOL;
		case 3:
			return weapon_t::WP_BOT_LASER;
		default:
			return order > 100 && order <= 100 + int( weapon_t::WP_BOT_LASER ) ? weapon_t( order - 100 )
																			   : weapon_t::WP_NONE;
	}
}

// INVTable excludes security keys in both games.
constexpr int ScriptItemOrderSP( const char *name ) {
	constexpr const char *names[] = { "inv_electrobinoculars", "inv_bacta_canister", "inv_seeker",
									  "inv_lightamp_goggles", "inv_sentry" };
	for ( int i = 0; i < 5; ++i ) {
		if ( NPCNameMatch( name, names[ i ] ) ) {
			return i;
		}
	}
	return -1;
}

constexpr int ScriptItemLimitSP( int order ) {
	return order == 0 || order == 3 ? 1 : 5;
}

inline const char *ScriptItemCounterSP( int order ) {
	static const char *const counters[] = { "binoculars_count", "bacta_count", "seeker_count", "goggles_count",
											"sentry_count" };
	return order >= 0 && order < 5 ? counters[ order ] : nullptr;
}
}
