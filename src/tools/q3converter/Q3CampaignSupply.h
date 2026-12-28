// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// The nine IT_HOLOCRON tags are contiguous and identical in both SP
// tables. Count is authored on the entity, independent of items.dat.
inline int CampaignHolocron( const char *name ) {
	static const char *const classes[] = {
		"holocron_force_heal", "holocron_force_levitation", "holocron_force_speed",
		"holocron_force_push", "holocron_force_pull",		"holocron_force_telepathy",
		"holocron_force_grip", "holocron_force_lightning",	"holocron_force_saberthrow" };
	for ( int i = 0; i < int( sizeof( classes ) / sizeof( classes[ 0 ] ) ); ++i ) {
		if ( !idStr::Icmp( name, classes[ i ] ) ) {
			return i;
		}
	}
	return -1;
}

// The two SP items.dat tables use these same class and model identities.
// Keep the map usable before BindItemSP applies the actor-independent table.
struct campaignSupply_t {
	const char *classname;
	const char *model;
	const char *grant;
	const char *label;
	int			quantity;
	int			width;
	int			lower;
};

inline const campaignSupply_t *CampaignSupply( const char *name ) {
	static constexpr campaignSupply_t rows[] = {
		{ "item_shield_sm_instant", "models/items/psd_sm.md3", "inv_armor", "#str_981112", 25, 8, 0 },
		{ "item_shield_lrg_instant", "models/items/psd.md3", "inv_armor", "#str_981112", 50, 8, -4 },
		{ "ammo_force", "models/items/forcegem.md3", "inv_ammo_force", "", 100, 8, 0 },
		// Both shipped noweap.md3 files contain tags only, no surfaces.
		{ "ammo_emplaced", "", "inv_ammo_emplaced", "", 100, 8, 0 },
		{ "ammo_blaster", "models/items/energy_cell.md3", "inv_ammo_blaster", "#str_981150", 25, 8, 0 },
		{ "ammo_powercell", "models/items/power_cell.md3", "inv_ammo_powercell", "#str_989881", 100, 8, 0 },
		{ "ammo_metallic_bolts", "models/items/metallic_bolts.md3", "inv_ammo_metal_bolts", "#str_989882", 100, 8, 0 },
		{ "ammo_rockets", "models/items/rockets.md3", "inv_ammo_rocketlauncher", "#str_989880", 3, 8, 0 },
		{ "ammo_thermal", "models/weapons2/thermal/thermal_pu.md3", "inv_ammo_thermal", "#str_981122", 4, 16, 0 },
		{ "ammo_tripmine", "models/weapons2/laser_trap/laser_trap_pu.md3", "inv_ammo_tripmine", "#str_981125", 3, 8,
		  0 },
		{ "ammo_detpack", "models/weapons2/detpack/det_pack_pu.md3", "inv_ammo_detpack", "#str_981126", 3, 8, 0 } };
	for ( const campaignSupply_t &row : rows ) {
		if ( !idStr::Icmp( name, row.classname ) ) {
			return &row;
		}
	}
	return NULL;
}
}
