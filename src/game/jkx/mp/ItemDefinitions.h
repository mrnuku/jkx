// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class arenaItemType_t {
	ARMOR,
	HEALTH,
	HOLDABLE,
	POWERUP,
	WEAPON,
	AMMO,
	TEAM
};

struct arenaItemDef_t {
	const char	   *classname;
	arenaItemType_t type;
	int				quantity;
	int				index[ 2 ];
	int				tag[ 2 ];
	int				slot[ 2 ];
};

// bg_itemlist ordinals are external identities. In each pair Outcast comes
// first. Zero index means absent. A valid item need not occupy a weapon slot.
inline constexpr arenaItemDef_t arenaItems[] = {
	{ "item_shield_sm_instant", arenaItemType_t::ARMOR, 25, { 1, 1 }, { 1, 1 }, { -1, -1 } },
	{ "item_shield_lrg_instant", arenaItemType_t::ARMOR, 100, { 2, 2 }, { 2, 2 }, { -1, -1 } },
	{ "item_medpak_instant", arenaItemType_t::HEALTH, 25, { 3, 3 }, { 0, 0 }, { -1, -1 } },
	{ "item_seeker", arenaItemType_t::HOLDABLE, 120, { 4, 4 }, { 1, 1 }, { -1, -1 } },
	{ "item_shield", arenaItemType_t::HOLDABLE, 120, { 5, 5 }, { 2, 2 }, { -1, -1 } },
	{ "item_medpac", arenaItemType_t::HOLDABLE, 25, { 6, 6 }, { 3, 3 }, { -1, -1 } },
	{ "item_datapad", arenaItemType_t::HOLDABLE, 1, { 7, 0 }, { 4, 4 }, { -1, -1 } },
	{ "item_medpac_big", arenaItemType_t::HOLDABLE, 25, { 0, 7 }, { 4, 4 }, { -1, -1 } },
	{ "item_binoculars", arenaItemType_t::HOLDABLE, 60, { 8, 8 }, { 5, 5 }, { -1, -1 } },
	{ "item_sentry_gun", arenaItemType_t::HOLDABLE, 120, { 9, 9 }, { 6, 6 }, { -1, -1 } },
	{ "item_jetpack", arenaItemType_t::HOLDABLE, 120, { 0, 10 }, { 7, 7 }, { -1, -1 } },
	{ "item_healthdisp", arenaItemType_t::HOLDABLE, 120, { 0, 11 }, { 8, 8 }, { -1, -1 } },
	{ "item_ammodisp", arenaItemType_t::HOLDABLE, 120, { 0, 12 }, { 9, 9 }, { -1, -1 } },
	{ "item_eweb_holdable", arenaItemType_t::HOLDABLE, 120, { 0, 13 }, { 10, 10 }, { -1, -1 } },
	{ "item_cloak", arenaItemType_t::HOLDABLE, 120, { 0, 14 }, { 11, 11 }, { -1, -1 } },
	{ "item_force_enlighten_light", arenaItemType_t::POWERUP, 25, { 10, 15 }, { 12, 12 }, { -1, -1 } },
	{ "item_force_enlighten_dark", arenaItemType_t::POWERUP, 25, { 11, 16 }, { 13, 13 }, { -1, -1 } },
	{ "item_force_boon", arenaItemType_t::POWERUP, 25, { 12, 17 }, { 14, 14 }, { -1, -1 } },
	{ "item_ysalimari", arenaItemType_t::POWERUP, 25, { 13, 18 }, { 15, 15 }, { -1, -1 } },
	{ "weapon_stun_baton", arenaItemType_t::WEAPON, 100, { 14, 19 }, { 1, 1 }, { 12, 15 } },
	{ "weapon_melee", arenaItemType_t::WEAPON, 100, { 0, 20 }, { 2, 2 }, { -1, 12 } },
	{ "weapon_saber", arenaItemType_t::WEAPON, 100, { 15, 21 }, { 2, 3 }, { 2, 2 } },
	{ "weapon_blaster_pistol", arenaItemType_t::WEAPON, 100, { 0, 22 }, { 4, 4 }, { -1, 0 } },
	{ "weapon_concussion_rifle", arenaItemType_t::WEAPON, 50, { 0, 23 }, { 15, 15 }, { -1, 14 } },
	{ "weapon_bryar_pistol", arenaItemType_t::WEAPON, 100, { 16, 24 }, { 3, 16 }, { 0, 13 } },
	{ "weapon_blaster", arenaItemType_t::WEAPON, 100, { 17, 25 }, { 4, 5 }, { 1, 1 } },
	{ "weapon_disruptor", arenaItemType_t::WEAPON, 100, { 18, 26 }, { 5, 6 }, { 3, 3 } },
	{ "weapon_bowcaster", arenaItemType_t::WEAPON, 100, { 19, 27 }, { 6, 7 }, { 4, 4 } },
	{ "weapon_repeater", arenaItemType_t::WEAPON, 100, { 20, 28 }, { 7, 8 }, { 5, 5 } },
	{ "weapon_demp2", arenaItemType_t::WEAPON, 100, { 21, 29 }, { 8, 9 }, { 6, 6 } },
	{ "weapon_flechette", arenaItemType_t::WEAPON, 100, { 22, 30 }, { 9, 10 }, { 7, 7 } },
	{ "weapon_rocket_launcher", arenaItemType_t::WEAPON, 3, { 23, 31 }, { 10, 11 }, { 8, 8 } },
	{ "ammo_thermal", arenaItemType_t::AMMO, 4, { 24, 32 }, { 7, 7 }, { 9, 9 } },
	{ "ammo_tripmine", arenaItemType_t::AMMO, 3, { 25, 33 }, { 8, 8 }, { 10, 10 } },
	{ "ammo_detpack", arenaItemType_t::AMMO, 3, { 26, 34 }, { 9, 9 }, { 11, 11 } },
	{ "weapon_thermal", arenaItemType_t::WEAPON, 4, { 27, 35 }, { 11, 12 }, { 9, 9 } },
	{ "weapon_trip_mine", arenaItemType_t::WEAPON, 3, { 28, 36 }, { 12, 13 }, { 10, 10 } },
	{ "weapon_det_pack", arenaItemType_t::WEAPON, 3, { 29, 37 }, { 13, 14 }, { 11, 11 } },
	{ "weapon_emplaced", arenaItemType_t::WEAPON, 50, { 30, 38 }, { 14, 17 }, { -1, -1 } },
	{ "weapon_turretwp", arenaItemType_t::WEAPON, 50, { 31, 39 }, { 15, 18 }, { -1, -1 } },
	{ "ammo_force", arenaItemType_t::AMMO, 100, { 32, 40 }, { 1, 1 }, { -1, -1 } },
	{ "ammo_blaster", arenaItemType_t::AMMO, 100, { 33, 41 }, { 2, 2 }, { 1, 1 } },
	{ "ammo_powercell", arenaItemType_t::AMMO, 100, { 34, 42 }, { 3, 3 }, { 4, 4 } },
	{ "ammo_metallic_bolts", arenaItemType_t::AMMO, 100, { 35, 43 }, { 4, 4 }, { 5, 5 } },
	{ "ammo_rockets", arenaItemType_t::AMMO, 3, { 36, 44 }, { 5, 5 }, { 8, 8 } },
	{ "ammo_all", arenaItemType_t::AMMO, 0, { 0, 45 }, { -1, -1 }, { -1, -1 } },
	{ "team_CTF_redflag", arenaItemType_t::TEAM, 0, { 37, 46 }, { 4, 4 }, { -1, -1 } },
	{ "team_CTF_blueflag", arenaItemType_t::TEAM, 0, { 38, 47 }, { 5, 5 }, { -1, -1 } },
	{ "team_CTF_neutralflag", arenaItemType_t::TEAM, 0, { 39, 48 }, { 6, 6 }, { -1, -1 } },
	{ "item_redcube", arenaItemType_t::TEAM, 0, { 40, 49 }, { 0, 0 }, { -1, -1 } },
	{ "item_bluecube", arenaItemType_t::TEAM, 0, { 41, 50 }, { 0, 0 }, { -1, -1 } },
};

// CG_RegisterItemSounds follows the bg_itemlist pickup cue, including
// the weapon sound on explosive ammunition and the Academy E-Web exception.
constexpr const char *ArenaPickupCue( const arenaItemDef_t &item, bool academy ) {
	if ( !item.index[ academy ] ) {
		return nullptr;
	}
	const int tag = item.tag[ academy ];
	switch ( item.type ) {
		case arenaItemType_t::ARMOR:
			return "player/pickupshield";
		case arenaItemType_t::HEALTH:
			return "player/pickuphealth";
		case arenaItemType_t::POWERUP:
			return tag == 14 ? "player/boon" : tag == 15 ? "player/ysalimari" : "player/enlightenment";
		case arenaItemType_t::AMMO:
			return tag >= 7 && tag <= 9 ? "weapons/w_pkup" : "player/pickupenergy";
		case arenaItemType_t::HOLDABLE:
			return academy && tag == 10 ? "interface/shieldcon_empty" : "weapons/w_pkup";
		case arenaItemType_t::WEAPON:
			return "weapons/w_pkup";
		default:
			return nullptr;
	}
}

constexpr const arenaItemDef_t *FindItemByTagMP( arenaItemType_t type, int tag, bool academy ) {
	// Both cube placeholders have tag zero. Keep the first match.
	for ( const arenaItemDef_t &item : arenaItems ) {
		if ( item.type == type && item.index[ academy ] && item.tag[ academy ] == tag ) {
			return &item;
		}
	}
	return nullptr;
}

constexpr const arenaItemDef_t *FindItemForPowerupMP( int tag, bool academy ) {
	const arenaItemDef_t *item = FindItemByTagMP( arenaItemType_t::POWERUP, tag, academy );
	return item ? item : FindItemByTagMP( arenaItemType_t::TEAM, tag, academy );
}

constexpr int ItemIndexByTagMP( arenaItemType_t type, int tag, bool academy ) {
	const arenaItemDef_t *item = FindItemByTagMP( type, tag, academy );
	return item ? item->index[ academy ] : 0;
}

constexpr const arenaItemDef_t *FindWeaponForSlotMP( int slot, bool academy ) {
	if ( slot >= 0 ) {
		for ( const arenaItemDef_t &item : arenaItems ) {
			if ( item.type == arenaItemType_t::WEAPON && item.index[ academy ] && item.slot[ academy ] == slot ) {
				return &item;
			}
		}
	}
	return nullptr;
}
}
